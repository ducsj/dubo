# Dubo - ESP32-C3 SuperMini Stepper Motor Controller

A complete Arduino IDE project for controlling a 28BYJ-48 stepper motor with ULN2003 driver using the ESP32-C3 SuperMini board. Features a web dashboard and REST API for motor control.

![ESP32-C3 SuperMini](https://img.shields.io/badge/Board-ESP32--C3%20SuperMini-blue)
![Arduino](https://img.shields.io/badge/Framework-Arduino-green)
![License](https://img.shields.io/badge/License-MIT-yellow)

## Features

- 🌐 **Web Dashboard** - Modern, responsive control interface
- 📊 **System Status** - Uptime, heap memory, WiFi signal monitoring
- 🔌 **REST API** - Programmatic control via HTTP endpoints
- ⚡ **Non-blocking** - Motor runs in background without blocking web server
- 💾 **Persistent Config** - WiFi credentials stored in flash memory
- 🔧 **Easy Setup** - Configurable SSID/password via code or web

## Hardware Requirements

| Component | Quantity | Notes |
|-----------|----------|-------|
| ESP32-C3 SuperMini | 1 | Main controller board |
| 28BYJ-48 Stepper Motor | 1 | 5V unipolar stepper |
| ULN2003 Driver Board | 1 | Motor driver module |
| Jumper Wires | 4+ | For connections |
| USB-C Cable | 1 | For programming and power |
| Power Supply (optional) | 1 | 5V 1A if not using USB |

## Wiring Diagram

```
ESP32-C3 SuperMini                    ULN2003 Driver Board
+------------------+                  +------------------+
|                  |                  |                  |
|    GND    -------+------------------+  GND (-)         |
|    GPIO 0  ------+------------------+  IN1 (Blue)      |
|    GPIO 1  ------+------------------+  IN2 (Pink)      |
|    GPIO 2  ------+------------------+  IN3 (Yellow)    |
|    GPIO 3  ------+------------------+  IN4 (Orange)    |
|    5V     -------+------------------+  VCC (+)         |
|                  |                  |                  |
+------------------+                  +------------------+

28BYJ-48 Motor Connector (to motor):
  Blue   -> IN1
  Pink   -> IN2  
  Yellow -> IN3
  Orange -> IN4
  Red    -> Not connected (common ground)
```

### Pin Mapping

| ESP32-C3 Pin | ULN2003 Pin | Motor Wire Color |
|--------------|-------------|------------------|
| GPIO 0       | IN1         | Blue             |
| GPIO 1       | IN2         | Pink             |
| GPIO 3       | IN3         | Yellow           |
| GPIO 4       | IN4         | Orange           |
| GND          | GND         | -                |
| 5V           | VCC         | -                |

> **Note**: The 28BYJ-48 motor's red wire (center tap) should be left unconnected.

## Software Requirements

### Arduino IDE Setup

1. **Download and install Arduino IDE** (version 1.8.x or 2.x)
   - https://www.arduino.cc/en/software

2. **Add ESP32-C3 board support**:
   - Open Arduino IDE
   - Go to **File → Preferences**
   - In "Additional Boards Manager URLs", add:
     ```
     https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
     ```
   - Click **OK**
   - Go to **Tools → Board → Boards Manager**
   - Search for "esp32"
   - Install **ESP32 by Espressif Systems** (version 2.0.x or newer)

3. **Select the correct board**:
   - Go to **Tools → Board → ESP32 Arduino**
   - Select **XIAO_ESP32C3**

### Required Libraries

No external libraries are required! This project uses only:

- **ESP32 Core for Arduino** (built-in)
  - `WiFi.h` - WiFi connectivity
  - `WebServer.h` - HTTP server
  - `Preferences.h` - Non-volatile storage
  - `FreeRTOS.h` - Real-time operating system (built into ESP32 Arduino)

These libraries are included with the ESP32 board package.

## Project Structure

```
Dubo/
├── Dubo.ino           # Main sketch file (Arduino entry point)
├── config.h           # Configuration constants and definitions
├── config.cpp         # Preferences storage implementation
├── stepper.h          # StepperMotor class declaration
├── stepper.cpp        # StepperMotor class implementation
├── webserver.h        # DuboWebServer class declaration
├── webserver.cpp      # DuboWebServer class implementation
└── README.md          # This documentation
```

## Configuration

### WiFi Credentials

**Option 1: Edit config.h (for initial setup)**

Open `config.h` and modify these lines:

```cpp
#ifndef WIFI_SSID
#define WIFI_SSID       "YourNetworkSSID"      // Change this
#endif

#ifndef WIFI_PASSWORD
#define WIFI_PASSWORD   "YourNetworkPassword"  // Change this
#endif
```

**Option 2: Store in flash memory (persistent)**

After first upload, you can store WiFi credentials permanently:

1. Open the Arduino Serial Monitor at 115200 baud
2. The credentials from config.h will be saved automatically
3. Future uploads will use the stored credentials

### Motor Speed

Edit `config.h` to adjust motor speed:

```cpp
#define DEFAULT_STEP_SPEED      1200    // Microseconds between steps
```

- Lower value = faster motor
- Recommended range: 800-2000
- Default (1200) gives smooth, quiet operation

## How to Compile and Upload

### Step 1: Open the Project

1. Copy all files to a folder named `Dubo` (important!)
2. In Arduino IDE: **File → Open**
3. Navigate to `Dubo.ino` and open it
4. The IDE will recognize all .h and .cpp files in the folder

### Step 2: Configure Board Settings

Go to **Tools** menu and set:

| Setting | Value |
|---------|-------|
| Board | XIAO_ESP32C3 |
| Upload Speed | 921600 |
| CPU Frequency | 160 MHz |
| Flash Size | 4MB (2MB APP/2MB FATFS) |
| Partition Scheme | Default 4MB with spiffs |
| Core Debug Level | None |
| USB CDC On Boot | Enabled |

### Step 3: Connect the ESP32-C3

1. Connect the ESP32-C3 SuperMini to your computer via USB-C
2. The board should appear as a COM port (Windows) or /dev/ttyACM0 (Linux)

### Step 4: Select the Port

Go to **Tools → Port** and select the appropriate port:
- **Windows**: COM3, COM4, etc.
- **Linux**: /dev/ttyACM0, /dev/ttyUSB0, etc.
- **macOS**: /dev/cu.usbmodemXXXX

### Step 5: Compile and Upload

Click the **Upload** button (right arrow →) or press `Ctrl+U` (Cmd+U on Mac)

The IDE will:
1. Compile all source files
2. Upload to the ESP32-C3
3. Show "Done uploading" when complete

### Step 6: View the Output

1. Open **Tools → Serial Monitor**
2. Set baud rate to **115200**
3. Press the **RESET** button on the ESP32-C3
4. You should see startup messages and the IP address

## Using the Dashboard

### Access the Web Interface

1. Open a web browser
2. Enter the IP address shown in Serial Monitor
3. Example: `http://192.168.1.100`

### Dashboard Features

- **System Status Card**: Shows uptime, free memory, WiFi signal, IP address
- **Motor Control Card**: Buttons for Forward, Reverse, Stop, Move 100 steps
- **REST API Reference**: Lists available API endpoints

### Control Buttons

| Button | Action |
|--------|--------|
| Forward | Start continuous forward rotation |
| Reverse | Start continuous reverse rotation |
| Stop | Immediately stop the motor |
| Move 100 | Move exactly 100 steps forward |

## REST API

The web server provides REST API endpoints for programmatic control.

### Endpoints

#### GET /status
Returns system status as JSON.

**Response:**
```json
{
  "success": true,
  "uptime": "0 days, 00:05:23",
  "uptimeSeconds": 323,
  "freeHeap": 123456,
  "rssi": -45,
  "signalQuality": 82,
  "ip": "192.168.1.100",
  "motorMoving": false,
  "motorSpeed": 1200,
  "chipModel": "ESP32-C3",
  "chipCores": 1,
  "chipFreqMHz": 160
}
```

#### GET /forward
Start forward rotation.

**Response:**
```json
{"success": true, "message": "Motor started forward"}
```

With steps: `GET /forward?steps=200`

#### GET /reverse
Start reverse rotation.

**Response:**
```json
{"success": true, "message": "Motor started reverse"}
```

#### GET /stop
Stop the motor.

**Response:**
```json
{"success": true, "message": "Motor stopped"}
```

### Example Usage

**Using curl:**
```bash
# Get status
curl http://192.168.1.100/status

# Start forward
curl http://192.168.1.100/forward

# Move 500 steps forward
curl http://192.168.1.100/forward?steps=500

# Stop motor
curl http://192.168.1.100/stop
```

**Using Python:**
```python
import requests

# Get status
status = requests.get('http://192.168.1.100/status').json()
print(f"Motor moving: {status['motorMoving']}")

# Move motor
requests.get('http://192.168.1.100/forward?steps=200')
```

## Troubleshooting

### "Board not selected" or compilation errors

1. Go to **Tools → Board → Boards Manager**
2. Search for "esp32"
3. Install **ESP32 by Espressif Systems**

### "Failed to connect" during upload

1. Hold the **BOOT** button while pressing **RESET**
2. Release **BOOT**, the board should be in download mode
3. Try uploading again

### WiFi won't connect

1. Verify SSID and password in `config.h`
2. Ensure WiFi network is 2.4GHz (ESP32-C3 doesn't support 5GHz)
3. Check if network has MAC filtering enabled
4. Move ESP32 closer to the router

### Motor not moving

1. Check all wire connections
2. Verify motor is getting 5V power
3. Try different step speed (lower value = faster)
4. Check Serial Monitor for error messages

### Web page not loading

1. Verify ESP32 is connected to WiFi (check Serial Monitor)
2. Ensure you're using the correct IP address
3. Try accessing from a different browser
4. Ping the ESP32 IP address from your computer

### Serial Monitor shows garbled text

Change the baud rate to **115200** in the Serial Monitor.

## Technical Details

### 28BYJ-48 Motor Specifications

| Parameter | Value |
|-----------|-------|
| Operating Voltage | 5V DC |
| Current (single coil) | ~100mA |
| Current (all coils) | ~320mA |
| Steps per Revolution | 4096 (half-step mode) |
| Gear Reduction Ratio | 64:1 |
| Operating Frequency | 100 Hz |
| Pull-in Torque | > 34.3 mN·m |

### Memory Usage

- **Flash**: ~500KB (for web page HTML/CSS/JS)
- **SRAM**: ~60KB (web server, motor control, WiFi buffer)

### Timing

- **WiFi connection**: ~3-10 seconds
- **Web request latency**: < 10ms
- **Motor step rate**: Configurable (default: 1200µs/step)

## License

This project is open source and available under the MIT License.

## Contributing

Contributions welcome! Please feel free to submit issues or pull requests.

---

**Made with ❤️ for the ESP32-C3 community**