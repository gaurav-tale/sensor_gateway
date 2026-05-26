/*
 * input_output.c
 *
 *  Created on: May 26, 2026
 *      Author: GauravTale
 */

#include "input_output.h"


uint16_t input_pins[No_OF_PINS] = { IN1_Pin, IN2_Pin};

GPIO_TypeDef *input_ports[No_OF_PINS] = {IN1_GPIO_Port, IN2_GPIO_Port};


static uint8_t debounce_counter[No_OF_PINS] = {0, 0}; ///< Stores stable count for each pin

/**
 * @brief Retrieves state of pin in 1 byte buffer that is
 * 	if IN2_Pin is high data will be [00000010] , if all 3 pins are high [00000111] , for all low pin [00000000]
 * @param input_pin_data Pointer to buffer where input pin data will be copied.
 * @param live_read enable or disable debounce functionality
 * @return true if there is a change in any input pis's state.
 */

bool read_all_input_pins(uint8_t *input_pin_data, bool live_read)
{
	static uint8_t last_input_data[NUM_BYTES] = {0};
	uint8_t input_pin_data_L[NUM_BYTES]={0};
	bool changed = false;

	static uint32_t last_debounce_time = 0;
	if (!live_read && (HAL_GetTick() - last_debounce_time < DEBOUNCE_TIME_MS))
	{
		return false;
	}
	last_debounce_time = HAL_GetTick();  // Reset timer

	for (int i = 0; i < No_OF_PINS; i++)
	{
		uint8_t pin_state = (input_ports[i]->IDR & input_pins[i]) ? 1 : 0;

		if (pin_state) // If pin is LOW
		{
		if (debounce_counter[i] < DEBOUNCE_COUNT)
			debounce_counter[i]++;
		}
		else // If pin is HIGH
		{
			if (debounce_counter[i] > 0)
			debounce_counter[i]--;
		}

		// Only update input_pin_data_L if debounce counter reaches threshold
		if (debounce_counter[i] >= DEBOUNCE_COUNT)
		{
			input_pin_data_L[i / 8] |= (1 << (i % 8)); // Set bit to 1 (stable LOW)
		}
		else
		{
			input_pin_data_L[i / 8] &= ~(1 << (i % 8)); // Set bit to 0 (stable HIGH)
		}
	}

	// If live_read is enabled, return current state without change detection
	if (live_read)
	{
		memcpy(input_pin_data, input_pin_data_L, NUM_BYTES);
		return true;
	}
 // Check for change
	for (int i = 0; i < NUM_BYTES; i++)
	{
		if (input_pin_data_L[i] ^ last_input_data[i]) // XOR detects bit changes
		{
			changed = true;
			break;
		}
	}
	if (changed)
	{
		memcpy(last_input_data, input_pin_data_L, NUM_BYTES);
		memcpy(input_pin_data, input_pin_data_L, NUM_BYTES);
	}

	return changed;
}


