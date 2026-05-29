/*
 * input_output.h
 *
 *  Created on: May 26, 2026
 *      Author: GauravTale
 */

#ifndef INC_INPUT_OUTPUT_H_
#define INC_INPUT_OUTPUT_H_

#include "stdint.h"
#include "stdbool.h"
#include "gpio.h"
#include "string.h"


#define No_OF_PINS 2   // Number of input pins
#define DEBOUNCE_COUNT 2  ///< Number of stable readings required before confirming a pin state
#define DEBOUNCE_TIME_MS 4
#define NUM_BYTES ((No_OF_PINS + 7) / 8) // Number of bytes required to store pin states in a bit-packed format

/*******INPUT PINS****/
#define IN1_Pin SENSE_1_Pin
#define IN2_Pin GPIO_PIN_6


#define IN1_GPIO_Port SENSE_1_GPIO_Port
#define IN2_GPIO_Port GPIOD


/**
 * @brief Sensor operation modes for photoelectric sensor
 *
 * Defines the detection logic based on sensor output:
 * - dark_mode: Object detected when sensor output is HIGH
 * - light_mode: Object detected when sensor output is LOW
 */
typedef enum
{
	SENSOR_DARK_MODE = 0,  /**< Dark mode: HIGH signal indicates object presence */
	SENSOR_LIGHT_MODE      /**< Light mode: LOW signal indicates object presence */
} sensor_mode_t;


/**
 * @brief Reads the state of all input pins and checks if there is any change.
 *
 * This function reads the state of 40 digital input pins, stores their values in a bit-packed format,
 * and detects any changes compared to the last recorded state.
 *
 * @param[out] input_pin_data Pointer to a byte array where the input pin states will be stored.
 *                            Each bit represents the state of an input pin (0 = LOW, 1 = HIGH).
 *
 * @return true  - If any of the input pin states have changed since the last call.
 * @return false - If no change is detected.
 *
 * @note
 * - The function assumes that `No_OF_PINS` is 40.
 * - The input pin states are stored in a bit-packed format:
 *   - Bit 0 of `input_pin_data[0]` corresponds to IN1.
 *   - Bit 1 of `input_pin_data[0]` corresponds to IN2, and so on.
 * - The function avoids unnecessary memory operations if no change is detected.
 *
 */

bool read_all_input_pins(uint8_t *input_pin_data, bool live_read);

#endif /* INC_INPUT_OUTPUT_H_ */
