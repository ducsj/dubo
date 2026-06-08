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