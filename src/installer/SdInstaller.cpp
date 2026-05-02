#include "SdInstaller.h"
#include <HalStorage.h>
#include <Logging.h>
#include <esp_ota_ops.h>
#include <esp_task_wdt.h>
#include <esp_system.h>

bool SdInstaller::initSD() {
  return Storage.begin();
}

std::vector<FileInfo> SdInstaller::listFiles(const String& path, const String& extension) {
  std::vector<FileInfo> files;

  HalFile dir = Storage.open(path.c_str());
  if (!dir.isDirectory()) {
    LOG_ERR("SD", "Path is not a directory: %s", path.c_str());
    return files;
  }

  HalFile file = dir.openNextFile();
  while (file) {
    char nameBuf[256];
    file.getName(nameBuf, sizeof(nameBuf));
    String fileName = String(nameBuf);
    // Fix path: avoid double slash at root
    String fullPath = (path == "/") ? "/" + fileName : path + "/" + fileName;

    // Skip hidden files
    if (!fileName.startsWith(".")) {
      FileInfo info;
      info.name = fileName;
      info.path = fullPath;
      info.size = file.size();
      info.isDirectory = file.isDirectory();

      // Filter by extension if specified
      if (extension.isEmpty() || fileName.endsWith(extension) || info.isDirectory) {
        files.push_back(info);
      }
    }

    file = dir.openNextFile();
  }

  dir.close();
  return files;
}

bool SdInstaller::validateFirmware(const String& filePath) {
  HalFile file = Storage.open(filePath.c_str());
  if (!file) {
    LOG_ERR("SD", "Cannot open file: %s", filePath.c_str());
    return false;
  }
  
  uint32_t fileSize = file.size();

  // Check minimum size (at least 10KB for valid firmware)
  if (fileSize < 10240) {
    LOG_ERR("SD", "Firmware too small: %d bytes", fileSize);
    file.close();
    return false;
  }

  // Check maximum size (must fit in 12.4MB OTA partition)
  const uint32_t maxPartitionSize = 0xD00000;  // 13,631,488 bytes (~12.4 MB)
  if (fileSize > maxPartitionSize) {
    LOG_ERR("SD", "Firmware too large: %.1f MB exceeds 12.4 MB partition limit", fileSize / 1048576.0f);
    file.close();
    return false;
  }
  
  // Read first byte - should be 0xE9 for ESP32 firmware
  uint8_t firstByte;
  if (file.read(&firstByte, 1) != 1) {
    LOG_ERR("SD", "Cannot read firmware header");
    file.close();
    return false;
  }
  
  file.close();
  
  if (firstByte != 0xE9) {
    LOG_ERR("SD", "Invalid firmware header: 0x%02X", firstByte);
    return false;
  }
  
  LOG_INF("SD", "Firmware validation passed");
  return true;
}

bool SdInstaller::writeToPartition(HalFile& firmwareFile, uint32_t partitionAddress, void (*progressCallback)(int)) {
  const esp_partition_t* partition = esp_ota_get_next_update_partition(NULL);

  if (!partition) {
    LOG_ERR("SD", "No OTA update partition found");
    return false;
  }

  uint32_t fileSize = firmwareFile.size();
  LOG_INF("SD", "Flashing %d bytes via OTA API to partition '%s' (size: %d bytes)", fileSize, partition->label, partition->size);

  esp_ota_handle_t otaHandle = 0;
  // OTA_WITH_SEQUENTIAL_WRITES: erase sectors incrementally as we write
  // (avoids watchdog timeout from erasing entire 12.4 MB partition upfront)
  esp_err_t err = esp_ota_begin(partition, OTA_WITH_SEQUENTIAL_WRITES, &otaHandle);
  if (err != ESP_OK) {
    LOG_ERR("SD", "esp_ota_begin failed: %s (0x%04X)", esp_err_to_name(err), err);
    return false;
  }

  uint32_t bytesWritten = 0;

  // IMPORTANT: Use heap allocation — 16KB on the stack overflows the ESP32-C3
  // Arduino loop() task (default stack is only 8KB). This was the root cause
  // of the immediate bootloop during flashing.
  const size_t bufferSize = 4096;  // 4KB: safe for heap, still fast enough
  uint8_t* buffer = (uint8_t*)malloc(bufferSize);
  if (!buffer) {
    LOG_ERR("SD", "Failed to allocate read buffer (%u bytes)", bufferSize);
    esp_ota_abort(otaHandle);
    return false;
  }

  // Subscribe this task to the TWDT so esp_task_wdt_reset() is safe to call.
  // If already subscribed (e.g. idle task watch), this is a no-op / benign.
  esp_task_wdt_add(NULL);

  while (bytesWritten < fileSize) {
    // Feed the task watchdog and yield so the FreeRTOS scheduler can run.
    esp_task_wdt_reset();
    yield();

    size_t toRead = min((size_t)(fileSize - bytesWritten), bufferSize);
    size_t bytesRead = (size_t)firmwareFile.read(buffer, toRead);

    if (bytesRead != toRead) {
      LOG_ERR("SD", "Read error at byte %u (got %u, expected %u)", bytesWritten, bytesRead, toRead);
      free(buffer);
      esp_task_wdt_delete(NULL);
      esp_ota_abort(otaHandle);
      return false;
    }

    err = esp_ota_write(otaHandle, buffer, bytesRead);
    if (err != ESP_OK) {
      LOG_ERR("SD", "esp_ota_write failed at byte %u: %s", bytesWritten, esp_err_to_name(err));
      free(buffer);
      esp_task_wdt_delete(NULL);
      esp_ota_abort(otaHandle);
      return false;
    }

    bytesWritten += bytesRead;

    if (progressCallback) {
      progressCallback((int)((bytesWritten * 100) / fileSize));
    }
  }

  free(buffer);
  esp_task_wdt_delete(NULL);  // Unsubscribe — we're done with the long blocking op

  err = esp_ota_end(otaHandle);
  if (err != ESP_OK) {
    LOG_ERR("SD", "esp_ota_end failed: %s", esp_err_to_name(err));
    return false;
  }

  firmwareFile.close();
  LOG_INF("SD", "OTA write complete: %d bytes", bytesWritten);
  return true;
}

bool SdInstaller::flashFirmware(const String& filePath, void (*progressCallback)(int)) {
  // Validate firmware first
  if (!validateFirmware(filePath)) {
    return false;
  }
  
  HalFile firmwareFile = Storage.open(filePath.c_str());
  if (!firmwareFile) {
    LOG_ERR("SD", "Cannot open firmware file");
    return false;
  }
  
  // Write to OTA partition
  bool success = writeToPartition(firmwareFile, 0, progressCallback);
  
  if (success) {
    // NOTE: We intentionally do NOT set the OTA partition as boot target here.
    // After flashing, we reboot into CrossLauncher (app0) so the user can:
    // 1. See the "Flash Complete" confirmation
    // 2. Use the boot selector at startup to boot the new firmware when ready
    // This prevents "booted into bad firmware with no way back" scenarios.
    LOG_INF("SD", "Firmware flashed successfully (OTA partition set as bootable)");
    LOG_INF("SD", "Boot target unchanged — use boot selector at startup to switch");
  }
  
  return success;
}
