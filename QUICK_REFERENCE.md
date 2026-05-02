# CrossLauncher Quick Reference

## Display Rendering (GfxRenderer)

```cpp
// Clear entire screen
renderer.clearScreen();

// Draw text
renderer.drawString(x, y, "Hello World", fontSize, fontStyle);
// fontSize: 8, 10, 12, 14, 16, 18, 24
// fontStyle: EpdFontFamily::REGULAR, EpdFontFamily::BOLD, EpdFontFamily::ITALIC

// Draw filled rectangle
renderer.fillRect(x, y, width, height, color);
// color: 0x00 = black, 0xFF = white

// Draw line
renderer.drawLine(x1, y1, x2, y2, color);

// Refresh display
renderer.displayBuffer(refreshMode);
// refreshMode: HalDisplay::FAST_REFRESH (for updates)
//              HalDisplay::HALF_REFRESH (balanced)
//              HalDisplay::FULL_REFRESH (for complete screen changes)

// Get screen dimensions
uint16_t width = renderer.getScreenWidth();
uint16_t height = renderer.getScreenHeight();
```

## Button Input (MappedInputManager)

```cpp
// Check if button was pressed (edge-triggered)
if (mappedInput.wasPressed(MappedInputManager::Button::Confirm)) {
    // Button just pressed
}

// Check if button was released
if (mappedInput.wasReleased(MappedInputManager::Button::Up)) {
    // Button just released
}

// Check if button is currently held
if (mappedInput.isPressed(MappedInputManager::Button::Power)) {
    // Button is being held
}

// Available buttons:
// MappedInputManager::Button::Back
// MappedInputManager::Button::Confirm
// MappedInputManager::Button::Left
// MappedInputManager::Button::Right
// MappedInputManager::Button::Up
// MappedInputManager::Button::Down
// MappedInputManager::Button::Power
```

## SD Card Operations (Storage/HalStorage)

```cpp
// Initialize SD card
bool success = Storage.begin();

// Open file for reading
File file = Storage.open("/path/to/file.bin", FILE_READ);

// Open file for writing
File file = Storage.open("/path/to/file.bin", FILE_WRITE);

// Check if file exists
bool exists = Storage.exists("/path/to/file.bin");

// Check if path is directory
File dir = Storage.open("/path");
bool isDir = dir.isDirectory();

// List files in directory
File file = dir.openNextFile();
while (file) {
    String name = String(file.name());
    uint32_t size = file.size();
    bool isDirectory = file.isDirectory();
    file = dir.openNextFile();
}

// Get file size
uint32_t size = file.size();

// Read from file
size_t bytesRead = file.read(buffer, bufferSize);

// Write to file
size_t bytesWritten = file.write(buffer, bytesToWrite);

// Close file
file.close();
```

## OTA Partition Flashing

```cpp
#include <esp_ota_ops.h>

// Find OTA partition
const esp_partition_t* partition = esp_partition_find_first(
    ESP_PARTITION_TYPE_APP, 
    ESP_PARTITION_SUBTYPE_APP_OTA_0, 
    NULL
);

// Erase partition
esp_partition_erase_range(partition, 0, partition->size);

// Write to partition
esp_partition_write(partition, offset, data, size);

// Set as boot partition
esp_ota_set_boot_partition(partition);
```

## WiFi Connection

```cpp
#include <WiFi.h>

// Connect to WiFi
WiFi.mode(WIFI_STA);
WiFi.begin("SSID", "password");

// Wait for connection
int attempts = 0;
while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    attempts++;
}

// Check connection
if (WiFi.status() == WL_CONNECTED) {
    IPAddress ip = WiFi.localIP();
    // Connected!
}

// Get WiFi status
wl_status_t status = WiFi.status();
// WL_CONNECTED, WL_DISCONNECTED, WL_NO_SSID_AVAIL, etc.
```

## HTTP Download

```cpp
#include <HTTPClient.h>

HTTPClient http;
http.begin("http://example.com/firmware.bin");

int httpCode = http.GET();
if (httpCode == HTTP_CODE_OK) {
    int fileSize = http.getSize();
    WiFiClient* stream = http.getStreamPtr();
    
    // Download in chunks
    uint8_t buffer[4096];
    while (http.connected()) {
        size_t available = stream->available();
        if (available) {
            int bytesRead = stream->readBytes(buffer, min(available, 4096));
            // Process bytes...
        }
    }
}

http.end();
```

## Power Management

```cpp
// Enter deep sleep
display.deepSleep();
powerManager.startDeepSleep(gpio);

// Check wakeup reason
HalGPIO::WakeupReason reason = gpio.getWakeupReason();
switch (reason) {
    case HalGPIO::WakeupReason::PowerButton:
        // Woken by power button
        break;
    case HalGPIO::WakeupReason::AfterFlash:
        // Just after firmware flash
        break;
    case HalGPIO::WakeupReason::AfterUSBPower:
        // USB connected
        break;
    default:
        break;
}

// Check USB connection
bool usbConnected = gpio.isUsbConnected();

// Check battery (if available)
// TODO: Implement battery reading
```

## Activity System

```cpp
// Create new activity
class MyActivity : public Activity {
public:
    MyActivity(GfxRenderer& renderer, MappedInputManager& input)
        : Activity("MyActivity", renderer, input) {}
    
    void onEnter() override {
        // Called when activity starts
        requestUpdate();
    }
    
    void onExit() override {
        // Called when activity ends
    }
    
    void loop() override {
        // Called every frame - handle input
        if (mappedInput.wasPressed(MappedInputManager::Button::Confirm)) {
            // Handle confirm
        }
    }
    
    void render() override {
        // Called when update requested
        renderer.clearScreen();
        renderer.drawString(100, 100, "Hello", 18, EpdFontFamily::BOLD);
        renderer.displayBuffer(HalDisplay::FAST_REFRESH);
    }
};

// Start activity
activityManager.pushActivity(std::make_unique<MyActivity>(renderer, mappedInput));

// Or replace current activity
activityManager.replaceActivity(std::make_unique<MyActivity>(renderer, mappedInput));

// Finish current activity (return to previous)
finish(); // from within activity

// Request screen update
requestUpdate(); // from within activity
```

## Logging

```cpp
#include <Logging.h>

// Different log levels
LOG_DBG("TAG", "Debug message: %d", value);
LOG_INF("TAG", "Info message: %s", text);
LOG_WRN("TAG", "Warning message");
LOG_ERR("TAG", "Error message: %d", error);

// Log levels can be controlled in platformio.ini
// -DLOG_LEVEL=0 (none) to 5 (verbose)
```

## Common Patterns

### Progress Bar Rendering

```cpp
void drawProgressBar(int x, int y, int width, int height, int progress) {
    // Draw border
    renderer.drawRect(x, y, width, height, 0x00);
    
    // Draw filled portion
    int filledWidth = (width * progress) / 100;
    renderer.fillRect(x + 1, y + 1, filledWidth - 2, height - 2, 0x00);
    
    // Draw percentage text
    String text = String(progress) + "%";
    renderer.drawString(x + width + 10, y, text.c_str(), 12, EpdFontFamily::BOLD);
}
```

### Menu List

```cpp
int selectedIndex = 0;
const char* items[] = {"Item 1", "Item 2", "Item 3"};
int itemCount = 3;

void render() {
    int y = 50;
    for (int i = 0; i < itemCount; i++) {
        if (i == selectedIndex) {
            // Selected - inverted
            renderer.fillRect(10, y, 300, 30, 0x00);
            renderer.drawString(20, y + 5, items[i], 16, EpdFontFamily::BOLD);
        } else {
            // Not selected
            renderer.drawString(20, y + 5, items[i], 16, EpdFontFamily::REGULAR);
        }
        y += 35;
    }
}
```

### Confirmation Dialog

```cpp
void showConfirmation(const char* message) {
    renderer.clearScreen();
    
    // Draw dialog box
    int x = 100, y = 150, w = 400, h = 150;
    renderer.drawRect(x, y, w, h, 0x00);
    renderer.fillRect(x, y, w, 40, 0x00);
    
    // Title bar
    renderer.drawString(x + 10, y + 10, "Confirm", 16, EpdFontFamily::BOLD);
    
    // Message
    renderer.drawString(x + 10, y + 60, message, 14, EpdFontFamily::REGULAR);
    
    // Options
    renderer.drawString(x + 30, y + 100, "Confirm: Yes", 12, EpdFontFamily::REGULAR);
    renderer.drawString(x + 200, y + 100, "Back: No", 12, EpdFontFamily::REGULAR);
    
    renderer.displayBuffer(HalDisplay::FULL_REFRESH);
}
```
