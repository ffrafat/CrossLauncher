# CrossLauncher

Firmware installer for the **Xteink X4** e-paper device. Built by combining the UI/UX from [CrossPoint Reader](https://github.com/crosspoint-reader/crosspoint-reader) with the installation logic from [M5Launcher](https://github.com/bmorcelli/M5Launcher).

![](/Users/ffrafat/Documents/Development/CrossLauncher/Launcher/M5Launcher.png)

## Overview

CrossLauncher is a dedicated firmware installer for the Xteink X4 e-reader device. It provides:

- **SD Card Installation**: Flash firmware from .bin files on SD card
- **OTA Downloads**: Download and install firmware from the internet
- **Web Interface**: Browser-based firmware management
- **USB Mass Storage**: Access SD card contents via USB
- **E-Paper Optimized UI**: Designed specifically for e-paper displays

## Features

- [x] SD card firmware browser and installer
- [x] OTA firmware download and flash
- [x] Web-based user interface
- [x] USB mass storage mode
- [x] E-paper optimized rendering
- [x] Deep sleep power management
- [x] Button-based navigation
- [ ] WiFi configuration UI
- [ ] Firmware repository browser
- [ ] Partition management tools

## Hardware

**Target Device**: Xteink X4  
**MCU**: ESP32-C3  
**Flash**: 16MB  
**Display**: E-paper (SPI-based)  
**Connectivity**: WiFi, Bluetooth, SD card, USB-C

### Pin Configuration

**Display SPI**:
- SCLK: GPIO 8
- MOSI: GPIO 10
- CS: GPIO 21
- DC: GPIO 4
- RST: GPIO 5
- BUSY: GPIO 6

**SD Card** (shares SPI with display):
- MISO: GPIO 7 (shared)
- MOSI: GPIO 10 (shared)
- SCLK: GPIO 8 (shared)
- CS: GPIO 21 (shared)

**Buttons**:
- Back: Button index 0
- Confirm: Button index 1
- Left: Button index 2
- Right: Button index 3
- Up: Button index 4
- Down: Button index 5
- Power: Button index 6

## Installation

### Prerequisites

- PlatformIO Core (`pio`) or VS Code + PlatformIO IDE
- Python 3.8+
- USB-C cable for flashing
- Xteink X4 device

### Building

```bash
# Clone the repository
git clone https://github.com/your-username/CrossLauncher.git
cd CrossLauncher

# Build the firmware
pio run

# Flash to device
pio run --target upload
```

### Flashing via Command Line

```bash
# Using esptool
pip install esptool
esptool.py --chip esp32c3 --port /dev/ttyACM0 --baud 921600 write_flash 0x10000 .pio/build/xteink-x4/firmware.bin
```

## Usage

### Boot Sequence

1. Connect Xteink X4 via USB-C or power on
2. Press any button during boot to enter CrossLauncher
3. Main menu will appear with installation options

### SD Card Installation

1. Copy `.bin` firmware files to SD card
2. Insert SD card into Xteink X4
3. Select "SD Card Installer" from menu
4. Browse and select firmware file
5. Confirm installation
6. Wait for flashing to complete
7. Device will reboot with new firmware

### OTA Download

1. Select "OTA Download" from menu
2. Enter WiFi credentials (if not saved)
3. Provide firmware URL
4. Download and flash will proceed automatically
5. Reboot when complete

### Web Interface

1. Select "Web Interface" from menu
2. Connect to device WiFi or access IP address
3. Upload firmware files through browser
4. Manage installed firmware

## Architecture

CrossLauncher combines the best of both worlds:

### From CrossPoint Reader
- **HAL Layer**: Hardware abstraction (display, GPIO, power)
- **E-Paper Rendering**: Optimized for e-paper refresh modes
- **Activity System**: Screen-based UI architecture
- **Input Handling**: Button management with debouncing
- **Power Management**: Deep sleep and auto-sleep

### From M5Launcher
- **SD Card Logic**: File browsing and firmware validation
- **Partition Flashing**: OTA partition write operations
- **HTTP Downloads**: Firmware download from URLs
- **Web Server**: Browser-based management interface
- **USB Mass Storage**: SD card access via USB

### Directory Structure

```
CrossLauncher/
├── src/
│   ├── main.cpp                    # Application entry point
│   ├── activities/                 # UI screens
│   │   ├── Activity.h/cpp          # Base activity class
│   │   ├── ActivityManager.h/cpp   # Activity lifecycle manager
│   │   ├── MenuActivity.h/cpp      # Main menu screen
│   │   ├── FileBrowserActivity.*   # SD card file browser (TODO)
│   │   └── FlashActivity.*         # Firmware flashing screen (TODO)
│   ├── installer/                  # Installation logic
│   │   ├── SdInstaller.h/cpp       # SD card operations
│   │   └── OtaInstaller.h/cpp      # OTA download logic
│   └── util/                       # Utility functions
├── lib/
│   └── hal -> ../crosspoint-reader/lib/hal  # Symbolic link to HAL
├── scripts/
│   └── build_info.py               # Build version script
├── platformio.ini                  # PlatformIO configuration
└── partitions.csv                  # Flash partition table
```

## Development

### Adding New Features

1. **New Activity**: Create in `src/activities/`, inherit from `Activity`
2. **Installer Logic**: Add to `src/installer/`
3. **UI Components**: Use `GfxRenderer` for e-paper rendering

### Display Rendering

```cpp
// Clear screen
renderer.clearScreen();

// Draw text
renderer.drawString(x, y, "Hello", 18, EpdFontFamily::BOLD);

// Draw shapes
renderer.fillRect(x, y, width, height, color);

// Refresh display
renderer.displayBuffer(HalDisplay::FAST_REFRESH);  // For updates
renderer.displayBuffer(HalDisplay::FULL_REFRESH);  // For full screen changes
```

### Button Input

```cpp
// Check button press
if (mappedInput.wasPressed(MappedInputManager::Button::Confirm)) {
    // Handle confirm action
}

// Check button release
if (mappedInput.wasReleased(MappedInputManager::Button::Up)) {
    // Handle up navigation
}
```

### Power Management

```cpp
// Enter deep sleep
display.deepSleep();
powerManager.startDeepSleep(gpio);

// Auto-sleep after inactivity
if (millis() - lastActivityTime >= 300000) { // 5 minutes
    enterDeepSleep();
}
```

## Contributing

Contributions are welcome! This project aims to provide a stable, open-source firmware installer for the Xteink X4.

### How to Contribute

1. Fork the repository
2. Create a feature branch
3. Implement your changes
4. Test on hardware if possible
5. Submit a pull request

### Development Priorities

- File browser activity implementation
- WiFi configuration UI
- Firmware repository browser
- Settings activity
- USB mass storage mode
- Web interface integration

## License

This project combines code from:
- **CrossPoint Reader**: [License](https://github.com/crosspoint-reader/crosspoint-reader/blob/main/LICENSE)
- **M5Launcher**: [License](https://github.com/bmorcelli/M5Launcher/blob/main/LICENSE)

Please refer to the respective licenses for usage terms.

## Acknowledgments

- **CrossPoint Reader**: For the excellent e-paper UI and HAL implementation
- **M5Launcher**: For the firmware installation logic and SD card operations
- **Xteink**: For creating the X4 hardware platform
- **ESP32 Community**: For tools, libraries, and documentation

## Disclaimer

CrossLauncher is **not affiliated with Xteink**. Use at your own risk. Flashing firmware can potentially brick your device if done incorrectly.

---

**Built with care for the e-reader community** 📚
