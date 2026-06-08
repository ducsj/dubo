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