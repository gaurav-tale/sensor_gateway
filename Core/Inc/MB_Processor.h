/*
 * MB_Processor.h
 *
 *  Created on: 05-Jun-2023
 *      Author: hp, GauravTale
 */

#ifndef INC_MB_PROCESSOR_H_
#define INC_MB_PROCESSOR_H_

#include <stdint.h>

void MB_Init(void);
void MB_SetSensorState(uint8_t state);
void MB_ProcessRxFrame(const uint8_t *rx_buf, uint16_t length);

#endif /* INC_MB_PROCESSOR_H_ */
