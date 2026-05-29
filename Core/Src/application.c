/*
 * application.c
 *
 *  Created on: Mar 12, 2025
 *      Author: GauravTale
 */

#include "application.h"
#include "MB_Processor.h"
#include "params.h"
#include <stdio.h>


/**
 * @brief Static variables for UART reception.
 *
 * - `static uint8_t received_data[RX_BUFFER_SIZE]`:
 *   This buffer is used to store received UART data. Since DMA or interrupt-driven UART
 *   requires a persistent buffer, we declare it as `static` to ensure it remains allocated
 *   in the `.bss` or `.data` section instead of the stack.
 *
 * - `static uint16_t received_length`:
 *   Stores the length of received data. Declaring it `static` ensures that it retains
 *   its value between function calls, preventing data corruption in interrupt-driven
 *   operations.
 */
static uint8_t received_data[RX_BUFFER_SIZE];  // Persistent buffer for received data
static uint16_t received_length = 0;  // Stores length of received data
static uint8_t input_pin_status_buffer[NUM_BYTES];


#define UART_BUFFER_SIZE 50

/**
 * @brief Initialization function.
 *
 * This function is called once during startup to initialize necessary peripherals.
 */
void setup()
{
	add_log_entry_safe(&logBuffer, __LINE__, __FILE__, "Application started ");


//    print_log(&logBuffer); // To send the log on uart uncomment it

//    debugModeEnable = false;

/*	write your one time executable code below*/

	// Load parameters from flash
	set_app_configuration();

	// Initialize Modbus server wrapper
	MB_Init();

	// Read initial sensor state (live read)
	read_all_input_pins(input_pin_status_buffer, true);
	MB_SetSensorState(input_pin_status_buffer[0]);

	uart_init_receive();

}

/**
 * @brief Main execution loop.
 *
 * This function runs continuously, checking if new data is received via UART.
 * If new data is available, it is echoed back using `uart_transmit()`.
 */
void loop()
{
    /*This condition will get true when new packet will get receive*/
    if (uart_receive(received_data, &received_length))
    {
        add_log_entry_safe(&logBuffer,__LINE__,__FILE__, "Modbus RTU packet received");
        // Process Modbus request through nanoMODBUS
        MB_ProcessRxFrame(received_data, received_length);
    }

    /*This conditon get true when there is change in input pin state*/
    if (read_all_input_pins(input_pin_status_buffer, false))
    {
        MB_SetSensorState(input_pin_status_buffer[0]);
        uint8_t s1 = (input_pin_status_buffer[0] & 0x01) ? 1 : 0;
        uint8_t s2 = (input_pin_status_buffer[0] & 0x02) ? 1 : 0;
        char msg[64];
        snprintf(msg, sizeof(msg), "Sensors changed: S1=%d, S2=%d", s1, s2);
        add_log_entry_safe(&logBuffer,__LINE__,__FILE__, msg);
    };

    /* To set output pin state */
//    set_output_pin(OUTPUT_PIN_1, GPIO_PIN_SET);
//    set_output_pin(OUTPUT_PIN_2, GPIO_PIN_SET);
//    set_output_pin(OUTPUT_PIN_3, GPIO_PIN_SET);

}





