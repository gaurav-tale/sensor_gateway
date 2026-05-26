/*
 * uart_driver.h
 *
 *  Created on: Mar 17, 2025
 *      Author: GauravTale
 */

#ifndef INC_UART_DRIVER_H_
#define INC_UART_DRIVER_H_

#include <main.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <usart.h>


#define RX_BUFFER_SIZE 256  // Buffer size for received data

// Initialize UART reception
void uart_init_receive(void);

// Check if new data has been received
bool uart_receive(uint8_t *uart_rx_data, uint16_t *length);

// Transmit data using interrupt mode
bool uart_transmit(uint8_t *uart_tx_data, uint16_t length);


#endif /* INC_UART_DRIVER_H_ */
