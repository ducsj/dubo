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