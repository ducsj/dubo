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