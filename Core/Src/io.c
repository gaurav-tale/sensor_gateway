/*
 * io.c
 *
 *  GPIO mapping (per modbus_sensor.ioc):
 *   - INPUT_PIN_1  : SENSE_1  -> PC5 (configured as EXTI, still readable)
 *   - OUTPUT_PIN_1 : MODE_DE  -> PA4
 */
#include "io.h"

static GPIO_TypeDef * const input_ports[] = {
    SENSE_1_GPIO_Port,   // PC5
};

static const uint16_t input_pins[] = {
    SENSE_1_Pin,         // PC5
};

static GPIO_TypeDef * const output_ports[] = {
    MODE_DE_GPIO_Port,   // PA4
};

static const uint16_t output_pins[] = {
    MODE_DE_Pin,         // PA4
};

/**
 * @brief  Read a logical input pin.
 * @param  pin  Index into the input pin table.
 * @retval 0 (low) or 1 (high); 0 if pin index is out of range.
 */
uint8_t read_input_pin(input_pin_t pin) {
    if (pin >= (sizeof(input_pins) / sizeof(input_pins[0]))) {
        return 0;
    }
    return (uint8_t)HAL_GPIO_ReadPin(input_ports[pin], input_pins[pin]);
}

/**
 * @brief  Drive a logical output pin.
 * @param  pin    Index into the output pin table.
 * @param  state  Non-zero -> high, zero -> low.
 */
void set_output_pin(output_pin_t pin, uint8_t state) {
    if (pin >= (sizeof(output_pins) / sizeof(output_pins[0]))) {
        return;
    }
    HAL_GPIO_WritePin(output_ports[pin], output_pins[pin],
                      state ? GPIO_PIN_SET : GPIO_PIN_RESET);
}
