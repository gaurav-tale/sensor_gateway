/*
 * uart_driver.c
 *
 *  Simple UART driver bound to USART2 (PA2 = TX, PA3 = RX), the only
 *  UART configured in modbus_sensor.ioc.
 *
 *  - RX uses HAL_UARTEx_ReceiveToIdle_IT (idle-line detection in IT mode).
 *  - TX uses HAL_UART_Transmit (blocking).
 */

#include "uart_driver.h"

static uint8_t  rx_uart_buffer[RX_BUFFER_SIZE];
static uint16_t rx_length     = 0;
static bool     data_received = false;

/**
 * @brief Arm UART RX (idle-line, interrupt mode).
 */
void uart_init_receive(void) {
    rx_length     = 0;
    data_received = false;
    HAL_UARTEx_ReceiveToIdle_IT(&huart2, rx_uart_buffer, RX_BUFFER_SIZE);
}

/**
 * @brief HAL callback invoked when an idle line / full buffer event fires.
 */
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size) {
    if (huart->Instance == USART2) {
        rx_length     = Size;
        data_received = true;
        // Re-arm reception for the next chunk.
        HAL_UARTEx_ReceiveToIdle_IT(&huart2, rx_uart_buffer, RX_BUFFER_SIZE);
    }
}

/**
 * @brief Pop the latest received frame, if any.
 * @param uart_rx_data  Destination buffer (must be >= RX_BUFFER_SIZE).
 * @param length        Out: number of bytes copied.
 * @return true if a frame was returned, false otherwise.
 */
bool uart_receive(uint8_t *uart_rx_data, uint16_t *length) {
    if (!data_received) {
        return false;
    }
    data_received = false;
    memcpy(uart_rx_data, rx_uart_buffer, rx_length);
    *length = rx_length;
    return true;
}

/**
 * @brief Blocking UART transmit on USART2.
 */
bool uart_transmit(uint8_t *uart_tx_data, uint16_t length) {
    return (HAL_UART_Transmit(&huart2, uart_tx_data, length, 300) == HAL_OK);
}
