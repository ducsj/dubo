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