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