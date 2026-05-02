#pragma once
#include <Arduino.h>
#include <HalStorage.h>
#include <vector>
#include <string>

struct FileInfo {
  String name;
  String path;
  uint32_t size;
  bool isDirectory;
};

class SdInstaller {
public:
  static bool initSD();
  static std::vector<FileInfo> listFiles(const String& path, const String& extension = ".bin");
  static bool flashFirmware(const String& filePath, void (*progressCallback)(int));
  static bool validateFirmware(const String& filePath);

private:
  static bool writeToPartition(HalFile& firmwareFile, uint32_t partitionAddress, void (*progressCallback)(int));
};
