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