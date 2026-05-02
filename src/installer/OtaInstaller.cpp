#include "OtaInstaller.h"
#include "SdInstaller.h"
#include <HalStorage.h>
#include <Logging.h>

bool OtaInstaller::connectWiFi(const String& ssid, const String& password) {
  if (ssid.isEmpty()) {
    LOG_ERR("OTA", "SSID is empty");
    return false;
  }
  
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid.c_str(), password.c_str());
  
  LOG_INF("OTA", "Connecting to WiFi: %s", ssid.c_str());
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    LOG_INF("OTA", ".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    LOG_INF("OTA", "Connected! IP: %s", WiFi.localIP().toString().c_str());
    return true;
  }
  
  LOG_ERR("OTA", "WiFi connection failed");
  return false;
}

bool OtaInstaller::downloadFile(const String& url, const String& outputPath,
                                void (*progressCallback)(int)) {
  HTTPClient http;
  http.begin(url);
  
  int httpCode = http.GET();
  if (httpCode != HTTP_CODE_OK) {
    LOG_ERR("OTA", "HTTP GET failed, code: %d", httpCode);
    http.end();
    return false;
  }
  
  int fileSize = http.getSize();
  if (fileSize <= 0) {
    LOG_ERR("OTA", "Invalid file size");
    http.end();
    return false;
  }
  
  LOG_INF("OTA", "Downloading %d bytes from %s", fileSize, url.c_str());
  
  // Open file for writing
  HalFile file = Storage.open(outputPath.c_str(), O_WRONLY | O_CREAT | O_TRUNC);
  if (!file) {
    LOG_ERR("OTA", "Cannot create file: %s", outputPath.c_str());
    http.end();
    return false;
  }
  
  // Get stream
  WiFiClient* stream = http.getStreamPtr();
  
  // Download in chunks
  int downloaded = 0;
  const int bufferSize = 4096;
  uint8_t buffer[bufferSize];
  
  while (http.connected() && (downloaded < fileSize)) {
    size_t availableSize = stream->available();
    if (availableSize) {
      int toRead = min((int)availableSize, bufferSize);
      int bytesRead = stream->readBytes(buffer, toRead);
      
      if (bytesRead > 0) {
        file.write(buffer, (size_t)bytesRead);
        downloaded += bytesRead;
        
        // Report progress
        if (progressCallback) {
          int progress = (downloaded * 100) / fileSize;
          progressCallback(progress);
        }
      }
    } else {
      delay(10);
    }
  }
  
  file.close();
  http.end();
  
  if (downloaded == fileSize) {
    LOG_INF("OTA", "Download complete: %d bytes", downloaded);
    return true;
  }
  
  LOG_ERR("OTA", "Download incomplete: %d/%d bytes", downloaded, fileSize);
  return false;
}

bool OtaInstaller::downloadFirmware(const String& url, const String& outputPath,
                                    void (*progressCallback)(int)) {
  return downloadFile(url, outputPath, progressCallback);
}

bool OtaInstaller::flashDownloadedFirmware(const String& filePath,
                                          void (*progressCallback)(int)) {
  // Use SdInstaller to flash the downloaded file
  return SdInstaller::flashFirmware(filePath, progressCallback);
}
