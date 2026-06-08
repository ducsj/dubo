# Dubo Project - Copy & Paste Instructions

This document provides step-by-step instructions for creating the Dubo project in Arduino IDE using copy and paste.

---

## Step 1: Create the Project Folder

1. Create a new folder on your computer named `Dubo`
2. Remember the location (e.g., `Documents/Arduino/Dubo`)

---

## Step 2: Create All Project Files

For each file below, follow these steps in Arduino IDE:

1. Open Arduino IDE
2. Click **File → New** (or press `Ctrl+N`)
3. Delete any existing content
4. Copy the entire code block for that file
5. Paste it into the editor
6. Click **File → Save As**
7. Name it exactly as shown and save in your `Dubo` folder

---

### File 1: Dubo.ino (Main Sketch)

```cpp
/**
 * @file Dubo.ino
 * @brief Dubo - ESP32-C3 SuperMini Stepper Motor Controller
 * 
 * This is the main Arduino sketch for the Dubo project.
 * It controls a 28BYJ-48 stepper motor via ULN2003 driver
 * with a web-based dashboard and REST API.
 * 
 * Hardware Requirements:
 * - ESP32-C3 SuperMini board
 * - 28BYJ-48 stepper motor
 * - ULN2003 motor driver board
 * 
 * Features:
 * - WiFi connectivity with configurable credentials
 * - Web dashboard for status monitoring and motor control
 * - REST API for programmatic control
 * - Non-blocking motor operations
 * - Persistent configuration storage
 * 
 * @author Dubo Project
 * @version 1.0.0
 */

//===========================================================================
// INCLUDES
//===========================================================================
// Include project header files

#include "config.h"        // Configuration constants
#include "stepper.h"       // Stepper motor control
#include "webserver.h"     // Web server and dashboard

//===========================================================================
// GLOBAL OBJECTS
//===========================================================================
// These objects are defined in their respective .cpp files
// and provide the main functionality of the project

// StepperMotor g_stepperMotor - defined in stepper.cpp
// DuboWebServer g_webServer - defined in webserver.cpp

//===========================================================================
// GLOBAL VARIABLES
//===========================================================================

// WiFi connection status tracking
bool g_wifi_connected = false;

// Connection attempt counter (for display purposes)
uint8_t g_connection_attempts = 0;

//===========================================================================
// MAIN ARDUINO FUNCTIONS
//===========================================================================

/**
 * @brief Arduino setup function
 * 
 * This function runs once when the ESP32 starts up.
 * Use it to initialize all subsystems and connect to WiFi.
 */
void setup() {
    //-------------------------------------------------------------------------
    // INITIALIZE SERIAL COMMUNICATION
    //-------------------------------------------------------------------------
    // Start serial at 115200 baud for debugging output
    Serial.begin(DEBUG_BAUD);
    
    // Wait for serial connection (helps with debugging)
    // Remove this in production if you don't need serial monitor
    while (!Serial && millis() < 3000) {
        delay(10);
    }
    
    Serial.println();
    Serial.println("===========================================");
    Serial.println("  Dubo - ESP32-C3 Stepper Motor Controller");
    Serial.println("===========================================");
    Serial.println();

    //-------------------------------------------------------------------------
    // INITIALIZE PREFERENCES (Non-volatile storage)
    //-------------------------------------------------------------------------
    Serial.println("[SETUP] Initializing configuration...");
    config_init();

    //-------------------------------------------------------------------------
    // INITIALIZE STEPPER MOTOR
    //-------------------------------------------------------------------------
    Serial.println("[SETUP] Initializing stepper motor...");
    getStepperMotor()->begin();

    //-------------------------------------------------------------------------
    // CONNECT TO WIFI
    //-------------------------------------------------------------------------
    Serial.println("[SETUP] Connecting to WiFi...");
    connectToWiFi();

    //-------------------------------------------------------------------------
    // START WEB SERVER
    //-------------------------------------------------------------------------
    if (g_wifi_connected) {
        Serial.println("[SETUP] Starting web server...");
        getWebServer()->begin();
        Serial.println();
        Serial.println("===========================================");
        Serial.println("  SETUP COMPLETE!");
        Serial.println("===========================================");
        Serial.print("  Access dashboard at: http://");
        Serial.println(WiFi.localIP());
        Serial.println("===========================================");
    } else {
        Serial.println();
        Serial.println("===========================================");
        Serial.println("  WARNING: WiFi not connected!");
        Serial.println("  Web server not started.");
        Serial.println("  Check your WiFi credentials.");
        Serial.println("===========================================");
    }
}

/**
 * @brief Arduino main loop
 * 
 * This function runs continuously after setup().
 * It handles web server requests and other background tasks.
 */
void loop() {
    //---------------------------------------------------------------------
    // HANDLE WEB SERVER CLIENTS
    //---------------------------------------------------------------------
    // Process any incoming HTTP requests
    if (g_wifi_connected) {
        getWebServer()->handleClient();
    }

    //---------------------------------------------------------------------
    // PERIODIC STATUS OUTPUT (optional debugging)
    //---------------------------------------------------------------------
    // Uncomment the following block to print status every 10 seconds
    /*
    static uint32_t lastStatusPrint = 0;
    if (millis() - lastStatusPrint > 10000) {
        lastStatusPrint = millis();
        Serial.println("--- Status ---");
        Serial.print("  Motor moving: ");
        Serial.println(getStepperMotor()->isMoving() ? "Yes" : "No");
        Serial.print("  Free heap: ");
        Serial.print(ESP.getFreeHeap());
        Serial.println(" bytes");
        Serial.print("  WiFi RSSI: ");
        Serial.print(WiFi.RSSI());
        Serial.println(" dBm");
    }
    */

    //---------------------------------------------------------------------
    // YIELD TO FreeRTOS
    //---------------------------------------------------------------------
    // Allow other tasks to run (important for WiFi and motor tasks)
    delay(1);
}

//===========================================================================
// WIFI CONNECTION FUNCTIONS
//===========================================================================

/**
 * @brief Connect to WiFi network
 * 
 * This function attempts to connect to the WiFi network
 * using credentials from Preferences or defaults from config.h.
 */
void connectToWiFi() {
    // Get WiFi credentials from stored configuration
    const char* ssid = config_get_wifi_ssid();
    const char* password = config_get_wifi_password();

    Serial.print("[WIFI] SSID: ");
    Serial.println(ssid);

    // Disconnect if already connected
    if (WiFi.status() == WL_CONNECTED) {
        WiFi.disconnect();
        delay(100);
    }

    // Set WiFi mode to station (client)
    WiFi.mode(WIFI_STA);

    // Start connection attempt
    WiFi.begin(ssid, password);

    // Wait for connection with timeout
    Serial.print("[WIFI] Connecting");
    g_connection_attempts = 0;
    uint32_t startTime = millis();

    while (WiFi.status() != WL_CONNECTED) {
        // Print dot every 500ms to show progress
        delay(500);
        Serial.print(".");
        g_connection_attempts++;

        // Show dots and check timeout
        if (g_connection_attempts % 10 == 0) {
            Serial.println();
            Serial.print("[WIFI] Attempt ");
            Serial.print(g_connection_attempts / 2);
            Serial.print(" - still trying...");
        }

        // Check for timeout
        if (millis() - startTime > WIFI_CONNECT_TIMEOUT) {
            Serial.println();
            Serial.println("[WIFI] Connection timeout!");
            Serial.println("[WIFI] Please check:");
            Serial.println("  1. WiFi SSID and password are correct");
            Serial.println("  2. WiFi network is accessible");
            Serial.println("  3. ESP32-C3 is within WiFi range");
            
            // In production, you might want to:
            // - Start an AP mode for configuration
            // - Use smart config
            // - Try again later
            
            g_wifi_connected = false;
            return;
        }
    }

    // Connection successful!
    g_wifi_connected = true;

    Serial.println();
    Serial.println("[WIFI] Connected successfully!");
    Serial.print("[WIFI] IP Address: ");
    Serial.println(WiFi.localIP());
    Serial.print("[WIFI] Signal strength (RSSI): ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
    Serial.print("[WIFI] Connection took: ");
    Serial.print((millis() - startTime) / 1000.0, 1);
    Serial.println(" seconds");
}

//===========================================================================
// END OF SKETCH
//===========================================================================
```

---

### File 2: config.h (Header)

Save as: `config.h`

```cpp
/**
 * @file config.h
 * @brief Configuration settings for Dubo ESP32-C3 project
 * 
 * This file contains all configurable settings for the Dubo project.
 * WiFi credentials and motor settings can be configured here or
 * stored in non-volatile memory (ESP32 Preferences).
 */

#ifndef CONFIG_H
#define CONFIG_H

//===========================================================================
// WIFI CONFIGURATION
//===========================================================================
// Default WiFi credentials (used if not stored in Preferences)
// Change these to match your network settings

#ifndef WIFI_SSID
#define WIFI_SSID       "YourNetworkSSID"      // Your WiFi network name
#endif

#ifndef WIFI_PASSWORD
#define WIFI_PASSWORD   "YourNetworkPassword"  // Your WiFi password
#endif

//===========================================================================
// WEB SERVER CONFIGURATION
//===========================================================================
#define WEB_SERVER_PORT     80                  // HTTP server port
#define DNS_PORT            53                  // DNS server port (for captive portal, optional)

//===========================================================================
// STEPPER MOTOR CONFIGURATION (28BYJ-48 with ULN2003)
//===========================================================================
// GPIO pins connected to ULN2003 driver board
// These pins control the 4 coils of the stepper motor

#define MOTOR_IN1   0   // GPIO 0 - Blue wire
#define MOTOR_IN2   1   // GPIO 1 - Pink wire
#define MOTOR_IN3   2   // GPIO 2 - Yellow wire
#define MOTOR_IN4   3   // GPIO 3 - Orange wire

// Note: ESP32-C3 SuperMini has limited GPIO pins
// The above pins are chosen to avoid conflicts with USB and boot pins

// 28BYJ-48 Motor specifications (half-step mode)
// Full rotation = 4096 steps (512 * 8 half-steps)
// Default speed is slow for the 28BYJ-48 motor

#define DEFAULT_STEP_SPEED      1200    // Microseconds between steps (motor speed)
                                      // Lower = faster, typical range: 800-2000
#define DEFAULT_STEPS_100       100     // Default steps for "Move 100 steps" command

// Stepper motor sequence for 28BYJ-48 (half-step mode - 8 steps)
// Each array element represents which coils are energized
// Format: {IN1, IN2, IN3, IN4} - 1 = ON, 0 = OFF

const uint8_t STEP_SEQUENCE[8] = {
    // Half-step sequence for smooth operation
    0b0001,  // Step 1: Coil 1 active
    0b0011,  // Step 2: Coils 1 & 2 active
    0b0010,  // Step 3: Coil 2 active
    0b0110,  // Step 4: Coils 2 & 3 active
    0b0100,  // Step 5: Coil 3 active
    0b1100,  // Step 6: Coils 3 & 4 active
    0b1000,  // Step 7: Coil 4 active
    0b1001   // Step 8: Coils 4 & 1 active
};

//===========================================================================
// PREFERENCES NAMESPACE
//===========================================================================
#define PREFS_NAMESPACE    "DUBO_CONFIG"  // Namespace for storing settings in flash

// Preference keys
#define PREFS_KEY_WIFI_SSID     "wifi_ssid"
#define PREFS_KEY_WIFI_PASS     "wifi_pass"
#define PREFS_KEY_MOTOR_SPEED   "motor_speed"
#define PREFS_KEY_STEPS_100     "steps_100"

//===========================================================================
// DEBUG SETTINGS
//===========================================================================
#define DEBUG_ENABLED    true             // Enable serial debug output
#define DEBUG_BAUD       115200           // Serial monitor baud rate

//===========================================================================
// TIMING CONSTANTS
//===========================================================================
#define WIFI_CONNECT_TIMEOUT   30000       // WiFi connection timeout (ms)
#define MOTOR_TASK_STACK_SIZE  4096        // Stack size for motor control task
#define MOTOR_TASK_PRIORITY    1           // FreeRTOS task priority

#endif // CONFIG_H
```

---

### File 3: config.cpp (Preferences)

Save as: `config.cpp`

```cpp
/**
 * @file config.cpp
 * @brief Configuration storage using ESP32 Preferences library
 * 
 * This file handles storing and retrieving configuration settings
 * from non-volatile flash memory on the ESP32. Settings persist
 * across reboots and don't need to be reprogrammed.
 */

#include <Preferences.h>
#include "config.h"

//===========================================================================
// GLOBAL PREFERENCES OBJECT
//===========================================================================
// Preferences object for reading/writing non-volatile storage

Preferences preferences;

//===========================================================================
// PRIVATE VARIABLES
//===========================================================================

// Buffer to store current configuration values
// These are populated at startup from Preferences or defaults
char g_wifi_ssid[64] = WIFI_SSID;
char g_wifi_password[64] = WIFI_PASSWORD;
uint32_t g_motor_speed = DEFAULT_STEP_SPEED;
uint16_t g_steps_100 = DEFAULT_STEPS_100;

// Flag to track if Preferences have been initialized
bool prefs_initialized = false;

//===========================================================================
// FUNCTION IMPLEMENTATIONS
//===========================================================================

/**
 * @brief Initialize the Preferences library
 * 
 * Call this function once at startup to load stored settings
 * from flash memory. If no settings exist, defaults are used
 * and saved to flash for future boots.
 */
void config_init() {
    // Begin Preferences with read/write access
    // false = not read-only mode
    if (!preferences.begin(PREFS_NAMESPACE, false)) {
        #if DEBUG_ENABLED
        Serial.println("[CONFIG] Failed to initialize Preferences!");
        #endif
        return;
    }

    #if DEBUG_ENABLED
    Serial.println("[CONFIG] Preferences initialized successfully");
    #endif

    // Read WiFi SSID from flash, or use default if not set
    String stored_ssid = preferences.getString(PREFS_KEY_WIFI_SSID, WIFI_SSID);
    stored_ssid.toCharArray(g_wifi_ssid, sizeof(g_wifi_ssid));

    // Read WiFi password from flash, or use default if not set
    String stored_pass = preferences.getString(PREFS_KEY_WIFI_PASS, WIFI_PASSWORD);
    stored_pass.toCharArray(g_wifi_password, sizeof(g_wifi_password));

    // Read motor speed setting (microseconds between steps)
    g_motor_speed = preferences.getUInt(PREFS_KEY_MOTOR_SPEED, DEFAULT_STEP_SPEED);

    // Read 100-step count
    g_steps_100 = preferences.getUShort(PREFS_KEY_STEPS_100, DEFAULT_STEPS_100);

    prefs_initialized = true;

    #if DEBUG_ENABLED
    Serial.println("[CONFIG] Loaded settings:");
    Serial.print("  WiFi SSID: ");
    Serial.println(g_wifi_ssid);
    Serial.print("  Motor Speed: ");
    Serial.println(g_motor_speed);
    Serial.print("  Steps 100: ");
    Serial.println(g_steps_100);
    #endif
}

/**
 * @brief Save WiFi credentials to flash memory
 * @param ssid The WiFi network name
 * @param password The WiFi password
 * @return true if save was successful
 */
bool config_save_wifi(const char* ssid, const char* password) {
    if (!prefs_initialized) {
        #if DEBUG_ENABLED
        Serial.println("[CONFIG] Preferences not initialized!");
        #endif
        return false;
    }

    // Store the new credentials
    preferences.putString(PREFS_KEY_WIFI_SSID, ssid);
    preferences.putString(PREFS_KEY_WIFI_PASS, password);

    // Update global variables
    strncpy(g_wifi_ssid, ssid, sizeof(g_wifi_ssid) - 1);
    g_wifi_ssid[sizeof(g_wifi_ssid) - 1] = '\0';  // Ensure null termination
    strncpy(g_wifi_password, password, sizeof(g_wifi_password) - 1);
    g_wifi_password[sizeof(g_wifi_password) - 1] = '\0';

    #if DEBUG_ENABLED
    Serial.println("[CONFIG] WiFi credentials saved");
    #endif

    return true;
}

/**
 * @brief Save motor speed setting to flash memory
 * @param speed Speed in microseconds between steps
 * @return true if save was successful
 */
bool config_save_motor_speed(uint32_t speed) {
    if (!prefs_initialized) {
        return false;
    }

    preferences.putUInt(PREFS_KEY_MOTOR_SPEED, speed);
    g_motor_speed = speed;

    #if DEBUG_ENABLED
    Serial.print("[CONFIG] Motor speed saved: ");
    Serial.println(speed);
    #endif

    return true;
}

/**
 * @brief Save steps for 100-step command to flash memory
 * @param steps Number of steps
 * @return true if save was successful
 */
bool config_save_steps_100(uint16_t steps) {
    if (!prefs_initialized) {
        return false;
    }

    preferences.putUShort(PREFS_KEY_STEPS_100, steps);
    g_steps_100 = steps;

    #if DEBUG_ENABLED
    Serial.print("[CONFIG] Steps 100 saved: ");
    Serial.println(steps);
    #endif

    return true;
}

/**
 * @brief Reset all configuration to factory defaults
 */
void config_reset() {
    if (!prefs_initialized) {
        return;
    }

    // Clear all stored preferences
    preferences.clear();

    // Reset global variables to defaults
    strncpy(g_wifi_ssid, WIFI_SSID, sizeof(g_wifi_ssid) - 1);
    g_wifi_ssid[sizeof(g_wifi_ssid) - 1] = '\0';
    strncpy(g_wifi_password, WIFI_PASSWORD, sizeof(g_wifi_password) - 1);
    g_wifi_password[sizeof(g_wifi_password) - 1] = '\0';
    g_motor_speed = DEFAULT_STEP_SPEED;
    g_steps_100 = DEFAULT_STEPS_100;

    #if DEBUG_ENABLED
    Serial.println("[CONFIG] Configuration reset to defaults");
    #endif
}

/**
 * @brief Close the Preferences (call at shutdown or when done)
 */
void config_end() {
    if (prefs_initialized) {
        preferences.end();
        prefs_initialized = false;
        #if DEBUG_ENABLED
        Serial.println("[CONFIG] Preferences closed");
        #endif
    }
}

//===========================================================================
// GETTER FUNCTIONS
//===========================================================================
// These functions provide read access to configuration values

const char* config_get_wifi_ssid() {
    return g_wifi_ssid;
}

const char* config_get_wifi_password() {
    return g_wifi_password;
}

uint32_t config_get_motor_speed() {
    return g_motor_speed;
}

uint16_t config_get_steps_100() {
    return g_steps_100;
}
```

---

### File 4: stepper.h (Header)

Save as: `stepper.h`

```cpp
/**
 * @file stepper.h
 * @brief Header file for StepperMotor class
 * 
 * This class provides non-blocking control of a 28BYJ-48 stepper motor
 * using the ULN2003 driver. It uses FreeRTOS tasks for smooth,
 * non-blocking motor operation.
 */

#ifndef STEPPER_H
#define STEPPER_H

//===========================================================================
// INCLUDES
//===========================================================================

#include <Arduino.h>      // Arduino core functions
#include "config.h"       // Motor pin definitions and step sequence

//===========================================================================
// CLASS DECLARATION
//===========================================================================

/**
 * @class StepperMotor
 * @brief Controls a 28BYJ-48 stepper motor with ULN2003 driver
 * 
 * This class provides:
 * - Non-blocking motor control using FreeRTOS
 * - Forward, reverse, and stop operations
 * - Configurable step speed
 * - Position tracking
 * 
 * The 28BYJ-48 motor specifications:
 * - Steps per revolution: 4096 (half-step mode)
 * - Operating voltage: 5V
 * - Gear reduction ratio: ~64:1
 */
class StepperMotor {
public:
    //=======================================================================
    // CONSTRUCTOR / DESTRUCTOR
    //=======================================================================

    /**
     * @brief Construct a new StepperMotor controller
     * 
     * @param in1 GPIO pin for coil 1 (Blue wire)
     * @param in2 GPIO pin for coil 2 (Pink wire)
     * @param in3 GPIO pin for coil 3 (Yellow wire)
     * @param in4 GPIO pin for coil 4 (Orange wire)
     */
    StepperMotor(int in1, int in2, int in3, int in4);

    /**
     * @brief Destroy the StepperMotor object
     */
    ~StepperMotor();

    //=======================================================================
    // MOTOR CONTROL METHODS
    //=======================================================================

    /**
     * @brief Initialize the motor and configure GPIO pins
     */
    void begin();

    /**
     * @brief Start rotating the motor continuously in given direction
     * 
     * This function returns immediately (non-blocking).
     * The motor will continue rotating until stop() is called.
     * 
     * @param clockwise true for clockwise, false for counter-clockwise
     */
    void rotate(bool clockwise);

    /**
     * @brief Move the motor a specific number of steps
     * 
     * This function returns immediately (non-blocking).
     * A FreeRTOS task handles the stepping in the background.
     * 
     * @param steps Number of steps to move (positive = forward/clockwise)
     * @param speed Microseconds delay between each step (lower = faster)
     */
    void moveSteps(int32_t steps, uint32_t speed);

    /**
     * @brief Stop the motor immediately
     * 
     * Releases all coils, allowing the motor to spin freely.
     */
    void stop();

    /**
     * @brief Check if the motor is currently moving
     * @return true if motor is active (rotating or moving steps)
     */
    bool isMoving();

    /**
     * @brief Get the current position counter
     * @return Number of steps from the reference position
     */
    int32_t getPosition();

    /**
     * @brief Reset the position counter to zero
     */
    void resetPosition();

    /**
     * @brief Set the speed for step operations
     * @param speed Microseconds between steps
     */
    void setSpeed(uint32_t speed);

    /**
     * @brief Get the current motor speed
     * @return Speed in microseconds between steps
     */
    uint32_t getSpeed();

    /**
     * @brief Release all motor coils (power saving mode)
     */
    void release();

private:
    //=======================================================================
    // PRIVATE MEMBER VARIABLES
    //=======================================================================

    // GPIO pin numbers for the 4 motor coils
    int m_pin1;
    int m_pin2;
    int m_pin3;
    int m_pin4;

    // Current step in the sequence (0-7)
    uint8_t m_currentStep;

    // Current position in steps (can be negative for reverse)
    volatile int32_t m_position;

    // Current speed setting
    uint32_t m_speed;

    // Flag to control the motor task
    volatile bool m_running;

    // Direction flag (true = clockwise)
    bool m_direction;

    // FreeRTOS task handle for non-blocking motor control
    TaskHandle_t m_motorTask;

    // Mutex for thread-safe access to motor state
    SemaphoreHandle_t m_mutex;

    //=======================================================================
    // PRIVATE METHODS
    //=======================================================================

    /**
     * @brief Write the current step to motor pins
     */
    void writeStep();

    /**
     * @brief FreeRTOS task function for non-blocking motor control
     * @param parameter Pointer to the StepperMotor instance
     */
    static void motorTaskFunction(void* parameter);
};

//===========================================================================
// HELPER FUNCTION DECLARATIONS
//===========================================================================

/**
 * @brief Get the singleton instance of the stepper motor
 * @return Pointer to the global StepperMotor instance
 */
StepperMotor* getStepperMotor();

#endif // STEPPER_H
```

---

### File 5: stepper.cpp (Implementation)

Save as: `stepper.cpp`

```cpp
/**
 * @file stepper.cpp
 * @brief Implementation of StepperMotor class for 28BYJ-48 motor
 * 
 * This file contains the implementation of non-blocking stepper motor
 * control using FreeRTOS tasks. The motor runs in the background while
 * the main loop remains responsive to web requests.
 */

#include "stepper.h"

//===========================================================================
// GLOBAL MOTOR INSTANCE
//===========================================================================
// Create the global stepper motor instance
// Initialized with motor pin definitions from config.h

StepperMotor g_stepperMotor(
    MOTOR_IN1,
    MOTOR_IN2,
    MOTOR_IN3,
    MOTOR_IN4
);

//===========================================================================
// CONSTRUCTOR / DESTRUCTOR
//===========================================================================

/**
 * @brief Construct a new StepperMotor controller
 * 
 * Stores the pin numbers for the 4 motor coils.
 * Motor won't be operational until begin() is called.
 */
StepperMotor::StepperMotor(int in1, int in2, int in3, int in4)
    : m_pin1(in1)
    , m_pin2(in2)
    , m_pin3(in3)
    , m_pin4(in4)
    , m_currentStep(0)
    , m_position(0)
    , m_speed(DEFAULT_STEP_SPEED)
    , m_running(false)
    , m_direction(true)
    , m_motorTask(nullptr)
    , m_mutex(nullptr)
{
}

/**
 * @brief Destroy the StepperMotor object
 * 
 * Stops the motor and cleans up resources.
 */
StepperMotor::~StepperMotor() {
    stop();  // Stop any ongoing operation
    
    // Delete FreeRTOS task if running
    if (m_motorTask != nullptr) {
        vTaskDelete(m_motorTask);
        m_motorTask = nullptr;
    }
    
    // Delete mutex if created
    if (m_mutex != nullptr) {
        vSemaphoreDelete(m_mutex);
        m_mutex = nullptr;
    }
}

//===========================================================================
// PUBLIC METHODS
//===========================================================================

/**
 * @brief Initialize the motor and configure GPIO pins
 * 
 * Call this function once in setup(). It configures the 4 GPIO pins
 * as outputs and initializes the mutex for thread safety.
 */
void StepperMotor::begin() {
    // Configure all 4 motor pins as outputs
    pinMode(m_pin1, OUTPUT);
    pinMode(m_pin2, OUTPUT);
    pinMode(m_pin3, OUTPUT);
    pinMode(m_pin4, OUTPUT);

    // Initialize all pins to LOW (no coil energized)
    digitalWrite(m_pin1, LOW);
    digitalWrite(m_pin2, LOW);
    digitalWrite(m_pin3, LOW);
    digitalWrite(m_pin4, LOW);

    // Create mutex for thread-safe motor control
    // This ensures the motor task and main code don't conflict
    m_mutex = xSemaphoreCreateMutex();

    if (m_mutex == nullptr) {
        #if DEBUG_ENABLED
        Serial.println("[STEPPER] Failed to create mutex!");
        #endif
    }

    #if DEBUG_ENABLED
    Serial.println("[STEPPER] Motor initialized");
    Serial.print("  Pins: ");
    Serial.print(m_pin1);
    Serial.print(", ");
    Serial.print(m_pin2);
    Serial.print(", ");
    Serial.print(m_pin3);
    Serial.print(", ");
    Serial.println(m_pin4);
    #endif
}

/**
 * @brief Start rotating the motor continuously
 * 
 * @param clockwise true for clockwise, false for counter-clockwise
 */
void StepperMotor::rotate(bool clockwise) {
    // Take mutex to safely modify motor state
    if (m_mutex != nullptr) {
        xSemaphoreTake(m_mutex, portMAX_DELAY);
    }

    // Stop any existing operation
    m_running = false;
    
    // Wait a moment for previous task to clean up
    if (m_motorTask != nullptr) {
        vTaskDelay(pdMS_TO_TICKS(10));
        vTaskDelete(m_motorTask);
        m_motorTask = nullptr;
    }

    // Set direction and start continuous rotation
    m_direction = clockwise;
    m_running = true;
    
    // Store number of steps as -1 to indicate continuous mode
    // The task will check for this special value
    m_position = -1;

    // Create the FreeRTOS task for motor control
    // This task runs independently, allowing non-blocking operation
    xTaskCreatePinnedToCore(
        motorTaskFunction,          // Task function
        "MotorTask",                // Task name
        MOTOR_TASK_STACK_SIZE,      // Stack size
        this,                       // Parameter (pointer to this object)
        MOTOR_TASK_PRIORITY,        // Priority
        &m_motorTask,               // Task handle
        0                           // Core ID (0 for ESP32-C3)
    );

    if (m_mutex != nullptr) {
        xSemaphoreGive(m_mutex);
    }

    #if DEBUG_ENABLED
    Serial.print("[STEPPER] Rotation started: ");
    Serial.println(clockwise ? "clockwise" : "counter-clockwise");
    #endif
}

/**
 * @brief Move the motor a specific number of steps
 * 
 * @param steps Number of steps to move
 * @param speed Microseconds delay between steps
 */
void StepperMotor::moveSteps(int32_t steps, uint32_t speed) {
    if (steps == 0) return;

    // Take mutex for thread-safe operation
    if (m_mutex != nullptr) {
        xSemaphoreTake(m_mutex, portMAX_DELAY);
    }

    // Stop any existing operation first
    m_running = false;
    
    // Small delay for cleanup
    if (m_motorTask != nullptr) {
        vTaskDelay(pdMS_TO_TICKS(10));
        vTaskDelete(m_motorTask);
        m_motorTask = nullptr;
    }

    // Set speed
    m_speed = speed;
    
    // Set direction based on step sign
    m_direction = (steps > 0);
    
    // Store absolute number of steps (task will decrement)
    m_position = abs(steps);
    
    // Flag to start operation
    m_running = true;

    // Create FreeRTOS task for non-blocking movement
    xTaskCreatePinnedToCore(
        motorTaskFunction,          // Task function
        "MotorTask",                // Task name
        MOTOR_TASK_STACK_SIZE,      // Stack size
        this,                       // Parameter
        MOTOR_TASK_PRIORITY,        // Priority
        &m_motorTask,               // Task handle
        0                           // Core ID
    );

    if (m_mutex != nullptr) {
        xSemaphoreGive(m_mutex);
    }

    #if DEBUG_ENABLED
    Serial.print("[STEPPER] Moving ");
    Serial.print(steps);
    Serial.println(" steps");
    #endif
}

/**
 * @brief Stop the motor immediately
 */
void StepperMotor::stop() {
    // Take mutex for thread-safe operation
    if (m_mutex != nullptr) {
        xSemaphoreTake(m_mutex, portMAX_DELAY);
    }

    // Clear running flag
    m_running = false;

    // If we were in continuous mode, keep current position
    // Otherwise, we've already counted the steps
    if (m_position == -1) {
        m_position = 0;
    }

    // Release mutex early so task can clean up
    if (m_mutex != nullptr) {
        xSemaphoreGive(m_mutex);
    }

    // Wait for task to stop
    if (m_motorTask != nullptr) {
        vTaskDelay(pdMS_TO_TICKS(20));
        vTaskDelete(m_motorTask);
        m_motorTask = nullptr;
    }

    // Turn off all coils
    release();

    #if DEBUG_ENABLED
    Serial.println("[STEPPER] Motor stopped");
    #endif
}

/**
 * @brief Check if motor is currently moving
 */
bool StepperMotor::isMoving() {
    bool running;
    
    // Take mutex for thread-safe read
    if (m_mutex != nullptr) {
        xSemaphoreTake(m_mutex, portMAX_DELAY);
    }
    
    running = m_running;
    
    if (m_mutex != nullptr) {
        xSemaphoreGive(m_mutex);
    }
    
    return running;
}

/**
 * @brief Get current position counter
 */
int32_t StepperMotor::getPosition() {
    int32_t pos;
    
    if (m_mutex != nullptr) {
        xSemaphoreTake(m_mutex, portMAX_DELAY);
    }
    
    // For continuous mode, return 0 as position isn't tracked
    if (m_position == -1) {
        pos = 0;
    } else {
        pos = m_position;
    }
    
    if (m_mutex != nullptr) {
        xSemaphoreGive(m_mutex);
    }
    
    return pos;
}

/**
 * @brief Reset position counter to zero
 */
void StepperMotor::resetPosition() {
    if (m_mutex != nullptr) {
        xSemaphoreTake(m_mutex, portMAX_DELAY);
    }
    
    m_position = 0;
    
    if (m_mutex != nullptr) {
        xSemaphoreGive(m_mutex);
    }
}

/**
 * @brief Set motor speed
 */
void StepperMotor::setSpeed(uint32_t speed) {
    if (m_mutex != nullptr) {
        xSemaphoreTake(m_mutex, portMAX_DELAY);
    }
    
    m_speed = speed;
    
    if (m_mutex != nullptr) {
        xSemaphoreGive(m_mutex);
    }
}

/**
 * @brief Get current motor speed
 */
uint32_t StepperMotor::getSpeed() {
    uint32_t speed;
    
    if (m_mutex != nullptr) {
        xSemaphoreTake(m_mutex, portMAX_DELAY);
    }
    
    speed = m_speed;
    
    if (m_mutex != nullptr) {
        xSemaphoreGive(m_mutex);
    }
    
    return speed;
}

/**
 * @brief Release all motor coils (power saving)
 */
void StepperMotor::release() {
    digitalWrite(m_pin1, LOW);
    digitalWrite(m_pin2, LOW);
    digitalWrite(m_pin3, LOW);
    digitalWrite(m_pin4, LOW);
}

//===========================================================================
// PRIVATE METHODS
//===========================================================================

/**
 * @brief Write current step to motor pins
 */
void StepperMotor::writeStep() {
    // Get the step pattern from sequence table
    uint8_t pattern = STEP_SEQUENCE[m_currentStep];
    
    // Write each coil state based on pattern bits
    digitalWrite(m_pin1, (pattern & 0x01) ? HIGH : LOW);
    digitalWrite(m_pin2, (pattern & 0x02) ? HIGH : LOW);
    digitalWrite(m_pin3, (pattern & 0x04) ? HIGH : LOW);
    digitalWrite(m_pin4, (pattern & 0x08) ? HIGH : LOW);
}

/**
 * @brief FreeRTOS task function for motor control
 * 
 * This task runs in the background, stepping the motor at the
 * configured speed. It checks the m_running flag and m_position
 * to determine when to stop.
 */
void StepperMotor::motorTaskFunction(void* parameter) {
    // Get pointer to the StepperMotor instance
    StepperMotor* motor = (StepperMotor*)parameter;
    
    #if DEBUG_ENABLED
    Serial.println("[STEPPER] Motor task started");
    #endif

    // Run while motor should be moving
    while (motor->m_running) {
        // Write current step to motor coils
        motor->writeStep();
        
        // Advance to next step in sequence
        if (motor->m_direction) {
            // Clockwise: increment step
            motor->m_currentStep = (motor->m_currentStep + 1) % 8;
        } else {
            // Counter-clockwise: decrement step
            motor->m_currentStep = (motor->m_currentStep + 7) % 8;
        }
        
        // If we're in step-counting mode (not continuous)
        if (motor->m_position > 0) {
            // Decrement remaining steps
            motor->m_position--;
            
            // Check if we've completed all steps
            if (motor->m_position <= 0) {
                motor->m_running = false;
                motor->m_position = 0;
                break;
            }
        }
        
        // Delay for motor speed control
        // This determines how fast the motor steps
        delayMicroseconds(motor->m_speed);
    }

    // Clean up: turn off all coils
    motor->release();
    
    #if DEBUG_ENABLED
    Serial.println("[STEPPER] Motor task ended");
    #endif

    // Delete this task
    vTaskDelete(NULL);
}

//===========================================================================
// HELPER FUNCTION IMPLEMENTATION
//===========================================================================

/**
 * @brief Get the global stepper motor instance
 */
StepperMotor* getStepperMotor() {
    return &g_stepperMotor;
}
```

---

### File 6: webserver.h (Header)

Save as: `webserver.h`

```cpp
/**
 * @file webserver.h
 * @brief Header file for WebServer class
 * 
 * This class handles the HTTP web server for the Dubo project.
 * It provides both a web dashboard (HTML/CSS/JS) and REST API
 * endpoints for controlling the stepper motor.
 */

#ifndef WEBSERVER_H
#define WEBSERVER_H

//===========================================================================
// INCLUDES
//===========================================================================

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>  // ESP32 built-in web server
#include <functional>   // For std::bind
#include "config.h"
#include "stepper.h"

//===========================================================================
// CLASS DECLARATION
//===========================================================================

/**
 * @class DuboWebServer
 * @brief HTTP web server with dashboard and REST API
 * 
 * This class provides:
 * - A simple web dashboard with status display and motor controls
 * - REST API endpoints for programmatic motor control
 * - JSON responses for API calls
 * 
 * Dashboard features:
 * - ESP32 status (uptime, heap memory, WiFi RSSI)
 * - Motor control buttons (Forward, Reverse, Stop, Move 100 steps)
 * - Real-time status updates
 */
class DuboWebServer {
public:
    //=======================================================================
    // CONSTRUCTOR / DESTRUCTOR
    //=======================================================================

    /**
     * @brief Construct a new DuboWebServer
     * 
     * @param port Server port (default: 80)
     */
    DuboWebServer(uint16_t port = WEB_SERVER_PORT);

    /**
     * @brief Destroy the DuboWebServer
     */
    ~DuboWebServer();

    //=======================================================================
    // SERVER METHODS
    //=======================================================================

    /**
     * @brief Initialize and start the web server
     * 
     * Call this function after WiFi is connected.
     */
    void begin();

    /**
     * @brief Handle incoming HTTP requests
     * 
     * Call this function in the main loop() to process requests.
     */
    void handleClient();

    /**
     * @brief Get the server's IP address
     * @return IPAddress of the server
     */
    IPAddress getIPAddress();

    //=======================================================================
    // STATUS METHODS
    //=======================================================================

    /**
     * @brief Get system uptime in seconds
     * @return Uptime in seconds since boot
     */
    uint32_t getUptimeSeconds();

    /**
     * @brief Get formatted uptime string
     * @return String in format "X days, HH:MM:SS"
     */
    String getUptimeString();

    /**
     * @brief Get free heap memory in bytes
     * @return Available heap memory
     */
    uint32_t getFreeHeap();

    /**
     * @brief Get WiFi signal strength
     * @return RSSI value in dBm
     */
    int32_t getRSSI();

    /**
     * @brief Get WiFi signal quality percentage
     * @return Signal quality 0-100%
     */
    uint8_t getSignalQuality();

private:
    //=======================================================================
    // PRIVATE MEMBER VARIABLES
    //=======================================================================

    // WebServer instance
    WebServer* m_server;

    // Server port
    uint16_t m_port;

    // Boot time for uptime calculation
    uint32_t m_bootTime;

    //=======================================================================
    // HTTP REQUEST HANDLERS
    //=======================================================================

    /**
     * @brief Handle root URL "/" - Show dashboard
     */
    void handleRoot();

    /**
     * @brief Handle /status - Return system status as JSON
     */
    void handleStatus();

    /**
     * @brief Handle /forward - Start motor forward rotation
     */
    void handleForward();

    /**
     * @brief Handle /reverse - Start motor reverse rotation
     */
    void handleReverse();

    /**
     * @brief Handle /stop - Stop the motor
     */
    void handleStop();

    /**
     * @brief Handle 404 - Not Found
     */
    void handleNotFound();

    /**
     * @brief Send JSON response
     * @param success Success flag
     * @param message Response message
     * @param data Additional data (optional)
     */
    void sendJsonResponse(bool success, const String& message, const String& data = "");
};

//===========================================================================
// HELPER FUNCTION DECLARATION
//===========================================================================

/**
 * @brief Get the global web server instance
 * @return Pointer to the global DuboWebServer
 */
DuboWebServer* getWebServer();

#endif // WEBSERVER_H
```

---

### File 7: webserver.cpp (Implementation)

Save as: `webserver.cpp`

```cpp
/**
 * @file webserver.cpp
 * @brief Implementation of DuboWebServer class
 * 
 * This file contains the web server implementation with:
 * - HTML dashboard with modern styling
 * - REST API endpoints for motor control
 * - Status monitoring (uptime, heap, WiFi)
 */

#include "webserver.h"

//===========================================================================
// GLOBAL WEB SERVER INSTANCE
//===========================================================================

DuboWebServer g_webServer(WEB_SERVER_PORT);

//===========================================================================
// CONSTRUCTOR / DESTRUCTOR
//===========================================================================

/**
 * @brief Construct a new DuboWebServer
 */
DuboWebServer::DuboWebServer(uint16_t port)
    : m_server(nullptr)
    , m_port(port)
    , m_bootTime(0)
{
}

/**
 * @brief Destroy the DuboWebServer
 */
DuboWebServer::~DuboWebServer() {
    if (m_server != nullptr) {
        m_server->stop();
        delete m_server;
        m_server = nullptr;
    }
}

//===========================================================================
// SERVER METHODS
//===========================================================================

/**
 * @brief Initialize and start the web server
 */
void DuboWebServer::begin() {
    // Record boot time for uptime calculation
    m_bootTime = millis();

    // Create new WebServer instance
    m_server = new WebServer(m_port);

    // Register HTTP request handlers
    m_server->on("/", HTTP_GET, [this]() { handleRoot(); });
    m_server->on("/status", HTTP_GET, [this]() { handleStatus(); });
    m_server->on("/forward", HTTP_GET, [this]() { handleForward(); });
    m_server->on("/reverse", HTTP_GET, [this]() { handleReverse(); });
    m_server->on("/stop", HTTP_GET, [this]() { handleStop(); });
    m_server->onNotFound([this]() { handleNotFound(); });

    // Start the server
    m_server->begin();

    #if DEBUG_ENABLED
    Serial.println("[WEB] Web server started");
    Serial.print("[WEB] Access at: http://");
    Serial.println(WiFi.localIP());
    #endif
}

/**
 * @brief Handle incoming HTTP requests
 */
void DuboWebServer::handleClient() {
    if (m_server != nullptr) {
        m_server->handleClient();
    }
}

/**
 * @brief Get server IP address
 */
IPAddress DuboWebServer::getIPAddress() {
    return WiFi.localIP();
}

//===========================================================================
// STATUS METHODS
//===========================================================================

/**
 * @brief Get system uptime in seconds
 */
uint32_t DuboWebServer::getUptimeSeconds() {
    return (millis() - m_bootTime) / 1000;
}

/**
 * @brief Get formatted uptime string
 */
String DuboWebServer::getUptimeString() {
    uint32_t totalSeconds = getUptimeSeconds();
    
    uint32_t days = totalSeconds / 86400;
    uint32_t hours = (totalSeconds % 86400) / 3600;
    uint32_t minutes = (totalSeconds % 3600) / 60;
    uint32_t seconds = totalSeconds % 60;

    char buffer[32];
    sprintf(buffer, "%lu days, %02lu:%02lu:%02lu", 
            (unsigned long)days, 
            (unsigned long)hours, 
            (unsigned long)minutes, 
            (unsigned long)seconds);
    
    return String(buffer);
}

/**
 * @brief Get free heap memory
 */
uint32_t DuboWebServer::getFreeHeap() {
    return ESP.getFreeHeap();
}

/**
 * @brief Get WiFi signal strength
 */
int32_t DuboWebServer::getRSSI() {
    return WiFi.RSSI();
}

/**
 * @brief Get WiFi signal quality percentage
 */
uint8_t DuboWebServer::getSignalQuality() {
    int32_t rssi = WiFi.RSSI();
    
    // Convert RSSI to percentage
    // RSSI ranges from -100 (worst) to -30 (best)
    if (rssi <= -100) return 0;
    if (rssi >= -30) return 100;
    
    return (uint8_t)(2 * (rssi + 100));
}

//===========================================================================
// HTTP REQUEST HANDLERS
//===========================================================================

/**
 * @brief Handle root URL - Show dashboard
 */
void DuboWebServer::handleRoot() {
    // Get current status
    StepperMotor* motor = getStepperMotor();
    bool motorMoving = motor->isMoving();
    uint32_t speed = motor->getSpeed();

    // Build the HTML page
    String html = R"(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Dubo - ESP32 Motor Control</title>
    <style>
        * {
            margin: 0;
            padding: 0;
            box-sizing: border-box;
        }
        body {
            font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif;
            background: linear-gradient(135deg, #1a1a2e 0%, #16213e 100%);
            min-height: 100vh;
            color: #eee;
            padding: 20px;
        }
        .container {
            max-width: 600px;
            margin: 0 auto;
        }
        h1 {
            text-align: center;
            color: #00d4ff;
            margin-bottom: 30px;
            font-size: 2.5em;
            text-shadow: 0 0 20px rgba(0, 212, 255, 0.5);
        }
        .card {
            background: rgba(255, 255, 255, 0.05);
            border-radius: 15px;
            padding: 20px;
            margin-bottom: 20px;
            backdrop-filter: blur(10px);
            border: 1px solid rgba(255, 255, 255, 0.1);
        }
        .card h2 {
            color: #00d4ff;
            margin-bottom: 15px;
            font-size: 1.2em;
            border-bottom: 1px solid rgba(255, 255, 255, 0.1);
            padding-bottom: 10px;
        }
        .status-grid {
            display: grid;
            grid-template-columns: repeat(2, 1fr);
            gap: 15px;
        }
        .status-item {
            background: rgba(0, 0, 0, 0.3);
            padding: 15px;
            border-radius: 10px;
        }
        .status-item .label {
            color: #888;
            font-size: 0.85em;
            margin-bottom: 5px;
        }
        .status-item .value {
            font-size: 1.3em;
            font-weight: bold;
            color: #fff;
        }
        .motor-status {
            text-align: center;
            padding: 20px;
        }
        .motor-status .indicator {
            width: 20px;
            height: 20px;
            border-radius: 50%;
            display: inline-block;
            margin-right: 10px;
            vertical-align: middle;
        }
        .motor-status .indicator.moving {
            background: #00ff00;
            box-shadow: 0 0 10px #00ff00;
        }
        .motor-status .indicator.stopped {
            background: #ff4444;
            box-shadow: 0 0 10px #ff4444;
        }
        .controls {
            display: flex;
            flex-wrap: wrap;
            gap: 10px;
            justify-content: center;
        }
        .btn {
            padding: 15px 25px;
            border: none;
            border-radius: 10px;
            font-size: 1em;
            font-weight: bold;
            cursor: pointer;
            transition: all 0.3s ease;
            text-transform: uppercase;
            min-width: 120px;
        }
        .btn:hover {
            transform: translateY(-2px);
        }
        .btn:active {
            transform: translateY(0);
        }
        .btn:disabled {
            opacity: 0.5;
            cursor: not-allowed;
            transform: none;
        }
        .btn-forward {
            background: linear-gradient(135deg, #00b894, #00cec9);
            color: #fff;
        }
        .btn-forward:hover { box-shadow: 0 5px 20px rgba(0, 184, 148, 0.4); }
        .btn-reverse {
            background: linear-gradient(135deg, #e17055, #d63031);
            color: #fff;
        }
        .btn-reverse:hover { box-shadow: 0 5px 20px rgba(225, 112, 85, 0.4); }
        .btn-stop {
            background: linear-gradient(135deg, #636e72, #2d3436);
            color: #fff;
        }
        .btn-stop:hover { box-shadow: 0 5px 20px rgba(99, 110, 114, 0.4); }
        .btn-steps {
            background: linear-gradient(135deg, #6c5ce7, #a29bfe);
            color: #fff;
        }
        .btn-steps:hover { box-shadow: 0 5px 20px rgba(108, 92, 231, 0.4); }
        .api-info {
            font-size: 0.9em;
            color: #888;
        }
        .api-info code {
            background: rgba(0, 0, 0, 0.3);
            padding: 2px 6px;
            border-radius: 4px;
            color: #00d4ff;
        }
        footer {
            text-align: center;
            margin-top: 30px;
            color: #666;
            font-size: 0.85em;
        }
    </style>
</head>
<body>
    <div class="container">
        <h1>🤖 Dubo</h1>
        
        <div class="card">
            <h2>📊 System Status</h2>
            <div class="status-grid">
                <div class="status-item">
                    <div class="label">Uptime</div>
                    <div class="value" id="uptime">Loading...</div>
                </div>
                <div class="status-item">
                    <div class="label">Free Heap</div>
                    <div class="value" id="heap">Loading...</div>
                </div>
                <div class="status-item">
                    <div class="label">WiFi Signal</div>
                    <div class="value" id="rssi">Loading...</div>
                </div>
                <div class="status-item">
                    <div class="label">IP Address</div>
                    <div class="value" id="ip">Loading...</div>
                </div>
            </div>
        </div>
        
        <div class="card">
            <h2>⚡ Motor Control</h2>
            <div class="motor-status">
                <span class="indicator stopped" id="motorIndicator"></span>
                <span id="motorStatus">Stopped</span>
            </div>
            <div class="controls">
                <button class="btn btn-forward" onclick="sendCommand('/forward')">Forward</button>
                <button class="btn btn-reverse" onclick="sendCommand('/reverse')">Reverse</button>
                <button class="btn btn-stop" onclick="sendCommand('/stop')">Stop</button>
                <button class="btn btn-steps" onclick="sendCommand('/forward?steps=100')">Move 100</button>
            </div>
        </div>
        
        <div class="card">
            <h2>🔌 REST API</h2>
            <div class="api-info">
                <p><code>/status</code> - Get system status</p>
                <p><code>/forward</code> - Start forward rotation</p>
                <p><code>/reverse</code> - Start reverse rotation</p>
                <p><code>/stop</code> - Stop motor</p>
            </div>
        </div>
        
        <footer>
            Dubo ESP32-C3 Stepper Motor Controller<br>
            <span id="bootTime">Boot time: Loading...</span>
        </footer>
    </div>
    
    <script>
        // Update status every second
        function updateStatus() {
            fetch('/status')
                .then(response => response.json())
                .then(data => {
                    document.getElementById('uptime').textContent = data.uptime;
                    document.getElementById('heap').textContent = data.freeHeap + ' B';
                    document.getElementById('rssi').textContent = data.rssi + ' dBm';
                    document.getElementById('ip').textContent = data.ip;
                    
                    // Update motor status
                    const indicator = document.getElementById('motorIndicator');
                    const status = document.getElementById('motorStatus');
                    
                    if (data.motorMoving) {
                        indicator.className = 'indicator moving';
                        status.textContent = 'Moving (Speed: ' + data.motorSpeed + ' µs)';
                    } else {
                        indicator.className = 'indicator stopped';
                        status.textContent = 'Stopped';
                    }
                })
                .catch(err => console.error('Status update failed:', err));
        }
        
        // Send command to API
        function sendCommand(endpoint) {
            fetch(endpoint)
                .then(response => response.json())
                .then(data => {
                    console.log('Command response:', data);
                    // Brief visual feedback
                    updateStatus();
                })
                .catch(err => console.error('Command failed:', err));
        }
        
        // Start periodic updates
        updateStatus();
        setInterval(updateStatus, 1000);
        
        // Show boot time
        document.getElementById('bootTime').textContent = 
            'Boot time: ' + new Date().toLocaleString();
    </script>
</body>
</html>
)";

    // Send the HTML response
    m_server->send(200, "text/html", html);
}

/**
 * @brief Handle /status endpoint
 */
void DuboWebServer::handleStatus() {
    StepperMotor* motor = getStepperMotor();

    // Build JSON response
    String json = "{";
    json += "\"success\":true,";
    json += "\"uptime\":\"" + getUptimeString() + "\",";
    json += "\"uptimeSeconds\":" + String(getUptimeSeconds()) + ",";
    json += "\"freeHeap\":" + String(getFreeHeap()) + ",";
    json += "\"rssi\":" + String(getRSSI()) + ",";
    json += "\"signalQuality\":" + String(getSignalQuality()) + ",";
    json += "\"ip\":\"" + WiFi.localIP().toString() + "\",";
    json += "\"motorMoving\":" + String(motor->isMoving() ? "true" : "false") + ",";
    json += "\"motorSpeed\":" + String(motor->getSpeed()) + ",";
    json += "\"chipModel\":\"" + String(ESP.getChipModel()) + "\",";
    json += "\"chipCores\":" + String(ESP.getChipCores()) + ",";
    json += "\"chipFreqMHz\":" + String(ESP.getCpuFreqMHz());
    json += "}";

    m_server->send(200, "application/json", json);
}

/**
 * @brief Handle /forward endpoint
 */
void DuboWebServer::handleForward() {
    // Check for optional steps parameter
    int32_t steps = 0;
    
    if (m_server->hasArg("steps")) {
        steps = m_server->arg("steps").toInt();
    }
    
    StepperMotor* motor = getStepperMotor();
    
    if (steps > 0) {
        // Move specified number of steps
        motor->moveSteps(steps, motor->getSpeed());
        sendJsonResponse(true, "Moving forward " + String(steps) + " steps");
    } else {
        // Start continuous rotation
        motor->rotate(true);
        sendJsonResponse(true, "Motor started forward");
    }
}

/**
 * @brief Handle /reverse endpoint
 */
void DuboWebServer::handleReverse() {
    // Check for optional steps parameter
    int32_t steps = 0;
    
    if (m_server->hasArg("steps")) {
        steps = m_server->arg("steps").toInt();
    }
    
    StepperMotor* motor = getStepperMotor();
    
    if (steps > 0) {
        // Move specified number of steps in reverse
        motor->moveSteps(-steps, motor->getSpeed());
        sendJsonResponse(true, "Moving reverse " + String(steps) + " steps");
    } else {
        // Start continuous rotation in reverse
        motor->rotate(false);
        sendJsonResponse(true, "Motor started reverse");
    }
}

/**
 * @brief Handle /stop endpoint
 */
void DuboWebServer::handleStop() {
    StepperMotor* motor = getStepperMotor();
    motor->stop();
    sendJsonResponse(true, "Motor stopped");
}

/**
 * @brief Handle 404 Not Found
 */
void DuboWebServer::handleNotFound() {
    String message = "{";
    message += "\"success\":false,";
    message += "\"error\":\"Not Found\",";
    message += "\"message\":\"The requested page was not found\"";
    message += "}";
    
    m_server->send(404, "application/json", message);
}

/**
 * @brief Send JSON response
 */
void DuboWebServer::sendJsonResponse(bool success, const String& message, const String& data) {
    String json = "{";
    json += "\"success\":" + String(success ? "true" : "false") + ",";
    json += "\"message\":\"" + message + "\"";
    
    if (data.length() > 0) {
        json += ",";
        json += data;
    }
    
    json += "}";
    
    m_server->send(200, "application/json", json);
}

//===========================================================================
// HELPER FUNCTION IMPLEMENTATION
//===========================================================================

/**
 * @brief Get the global web server instance
 */
DuboWebServer* getWebServer() {
    return &g_webServer;
}
```

---

## Step 3: Configure WiFi Credentials

After creating all files, edit `config.h` to set your WiFi credentials:

```cpp
// Find these lines and change them:
#define WIFI_SSID       "YourNetworkSSID"      // Change to your WiFi name
#define WIFI_PASSWORD   "YourNetworkPassword"  // Change to your WiFi password
```

---

## Step 4: Install ESP32 Board Support

1. Open Arduino IDE
2. Go to **File → Preferences**
3. In "Additional Boards Manager URLs", add:
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
4. Click **OK**
5. Go to **Tools → Board → Boards Manager**
6. Search for "esp32"
7. Install **ESP32 by Espressif Systems**

---

## Step 5: Select Board and Port

1. Go to **Tools → Board → ESP32 Arduino**
2. Select **XIAO_ESP32C3**
3. Go to **Tools → Port**
4. Select the COM port for your ESP32-C3

---

## Step 6: Upload the Sketch

1. Click the **Upload** button (right arrow →)
2. Wait for "Done uploading" message
3. Open **Tools → Serial Monitor** at 115200 baud
4. Press the **RESET** button on the ESP32-C3
5. Note the IP address shown

---

## Step 7: Access the Dashboard

1. Open a web browser
2. Enter the IP address shown in Serial Monitor
3. Example: `http://192.168.1.100`

---

## Project Tree (Final Structure)

```
Dubo/
├── Dubo.ino           ← Main sketch file
├── config.h           ← Configuration settings
├── config.cpp         ← Preferences storage
├── stepper.h          ← StepperMotor class header
├── stepper.cpp        ← StepperMotor implementation
├── webserver.h        ← WebServer class header
├── webserver.cpp      ← WebServer implementation
├── README.md          ← Full documentation
└── INSTRUCTIONS.md    ← This file
```

---

## Quick Checklist

- [ ] Created folder named `Dubo`
- [ ] Created 7 source files (Dubo.ino + 3 .h + 3 .cpp)
- [ ] Updated WiFi credentials in config.h
- [ ] Installed ESP32 board support
- [ ] Selected XIAO_ESP32C3 board
- [ ] Selected correct COM port
- [ ] Uploaded sketch
- [ ] Opened Serial Monitor at 115200 baud
- [ ] Noted IP address
- [ ] Opened dashboard in browser

---

## Troubleshooting

| Problem | Solution |
|---------|----------|
| "Board not selected" | Install ESP32 board package |
| "Failed to connect" | Hold BOOT button while pressing RESET |
| WiFi won't connect | Verify SSID and password |
| Serial garbled | Change baud rate to 115200 |
| Motor not moving | Check all wire connections |

---

**Happy Building! 🚀**