#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>

class OtaInstaller {
public:
  static bool connectWiFi(const String& ssid, const String& password);
  static bool downloadFirmware(const String& url, const String& outputPath, 
                               void (*progressCallback)(int));
  static bool flashDownloadedFirmware(const String& filePath, 
                                      void (*progressCallback)(int));
  
private:
  static bool downloadFile(const String& url, const String& outputPath,
                          void (*progressCallback)(int));
};
