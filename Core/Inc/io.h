/*
 * io.h
 *
 *  Simple IO driver matching the GPIOs configured in the .ioc:
 *   - Input  : SENSE_1  -> PC5
 *   - Output : MODE_DE  -> PA4
 */

#ifndef INC_IO_H_
#define INC_IO_H_

#include "main.h"

typedef enum {
    INPUT_PIN_1 = 0,   // SENSE_1 -> PC5
    INPUT_PIN_COUNT
} input_pin_t;

typedef enum {
    OUTPUT_PIN_1 = 0,  // MODE_DE -> PA4
    OUTPUT_PIN_COUNT
} output_pin_t;

uint8_t read_input_pin(input_pin_t pin);
void    set_output_pin(output_pin_t pin, uint8_t state);

#endif /* INC_IO_H_ */
