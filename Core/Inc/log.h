/*
 * log.h
 *
 *  Created on: Mar 6, 2025
 *      Author: ImranAftab
 */

#ifndef INC_LOG_H_
#define INC_LOG_H_

#include "stdint.h"
#include "stdio.h"
#include "string.h"
#include "stdbool.h"
#include "uart_driver.h"


#define NUM_OF_LOGS 100  // Adjust as needed
#define FILE_NAME_SIZE 8 // Adjust as needed
#define LOG_DATA_SIZE 60 // Adjust as needed


extern bool debugModeEnable;



// Structure to store log entry data
typedef struct {
    uint8_t instance_num;
    uint32_t tick;
    uint16_t line_num;
    char temp_file_name[FILE_NAME_SIZE];  // Adjust as needed
    char temp_data_buff[LOG_DATA_SIZE];  // Fixed-size storage
} LogEntry;

// Circular log buffer
typedef struct {
    LogEntry entries[NUM_OF_LOGS];
    int head;
    int tail;
    int count;
} CircularLog;

extern CircularLog logBuffer;

// Function declarations
void init_log(CircularLog *log);
void add_log_entry_safe(CircularLog *log, uint16_t line_num,
                        const char *file_name, const char *data);
void print_log(const CircularLog *log);


#endif /* INC_LOG_H_ */
