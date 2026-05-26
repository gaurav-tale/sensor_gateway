/*
 * log.c
 *
 *  Created on: Mar 6, 2025
 *      Author: ImranAftab
 */
#include "log.h"
CircularLog logBuffer;



bool debugModeEnable = false;


/**
 * @brief Initializes the circular log buffer.
 * @param log Pointer to the CircularLog structure.
 * @retval None
 */

void init_log(CircularLog *log) {
    log->head = 0;
    log->tail = 0;
    log->count = 0;
}



void add_log_entry(CircularLog *log, const LogEntry *new_entry) {
    log->entries[log->head] = *new_entry;  // Struct copy (efficient)

    log->head = (log->head + 1) % NUM_OF_LOGS;

    if (log->count < NUM_OF_LOGS) {
        log->count++;
    } else {
        log->tail = (log->tail + 1) % NUM_OF_LOGS; // Overwrite oldest entry
    }
}

// Safe string copy function to prevent buffer overflows
void safe_str_copy(char *dest, const char *src, size_t dest_size) {
    if (strlen(src) >= dest_size) {
        printf("Warning: Truncating string \"%s\" to fit buffer\n", src);
    }
    strncpy(dest, src, dest_size - 1);
    dest[dest_size - 1] = '\0';  // Ensure null-termination
}

// Function to add a log entry safely

/**
 * @brief Adds a new log entry with file name and data safely.
 *
 * @param log Pointer to the CircularLog structure.
 * @param line_num Line number of the log entry.
 * @param file_name File name where the log is generated.
 * @param data Log message or data.
 * @retval None
 */


void add_log_entry_safe(CircularLog *log, uint16_t line_num,
                        const char *file_name, const char *data) {
	char log_buffer[256];
    LogEntry *entry = &log->entries[log->head];  // Get the current head entry
    static uint8_t instance_num=0;
    char temp_file_name_t[FILE_NAME_SIZE] = {'\0'};
    // Assign values
    entry->instance_num = instance_num++;
    entry->tick = HAL_GetTick();
    entry->line_num = line_num;
//uint16_t test_size = sizeof(logBuffer);
    const char* last_separator = strrchr(file_name, '/');  // On Linux/Mac

	// If a separator is found, extract the file name
	if (last_separator) {
		snprintf(temp_file_name_t, sizeof(temp_file_name_t), "%s", last_separator + 1);
	} else {
		// No separator found, use the full file name (for cases when it's not in a path)
		snprintf(temp_file_name_t, sizeof(temp_file_name_t), "%s", file_name);
	}
    // Copy strings safely
    safe_str_copy(entry->temp_file_name, temp_file_name_t, sizeof(entry->temp_file_name));
    safe_str_copy(entry->temp_data_buff, data, sizeof(entry->temp_data_buff));

    // Update circular buffer indices
    log->head = (log->head + 1) % NUM_OF_LOGS;
    if (log->count < NUM_OF_LOGS) {
        log->count++;
    } else {
        log->tail = (log->tail + 1) % NUM_OF_LOGS;  // Overwrite oldest entry
    }

    if(debugModeEnable)
    {
    snprintf(log_buffer, sizeof(log_buffer),
			 "%d, Time_ms: %lu, Line: %d, File: %s, : %s\n",
			 entry->instance_num, (unsigned long)entry->tick,
			 entry->line_num, entry->temp_file_name, entry->temp_data_buff);
	// Send the log data over Ethernet
	//ethernetSendData(log_buffer);

    // Send the log data over Uart Ethernet gateway
    HAL_GPIO_WritePin(MODE_DE_GPIO_Port, MODE_DE_Pin, GPIO_PIN_SET);
    uart_transmit((uint8_t *)log_buffer, strlen(log_buffer));
    HAL_GPIO_WritePin(MODE_DE_GPIO_Port, MODE_DE_Pin, GPIO_PIN_RESET);
    }
}



/**
 * @brief Prints all log entries stored in the circular log buffer.
 *
 * @param log Pointer to the CircularLog structure.
 * @retval None
 */

void print_log(const CircularLog *log) {
    char log_buffer[256];  // Adjust buffer size as needed
    int index = log->tail;

    for (int i = 0; i < log->count; i++) {
        const LogEntry *entry = &log->entries[index];

        // Format log entry into the buffer
        snprintf(log_buffer, sizeof(log_buffer),
                 "%d, Time_ms: %lu, Line: %d, File: %s, : %s\n",
                 entry->instance_num, (unsigned long)entry->tick,
                 entry->line_num, entry->temp_file_name, entry->temp_data_buff);

        // Send the log data over Ethernet
        //ethernetSendData(log_buffer);

        // Send the log data over Uart Ethernet gateway
        HAL_GPIO_WritePin(MODE_DE_GPIO_Port, MODE_DE_Pin, GPIO_PIN_SET);
        uart_transmit((uint8_t *)log_buffer, strlen(log_buffer));
        HAL_GPIO_WritePin(MODE_DE_GPIO_Port, MODE_DE_Pin, GPIO_PIN_RESET);

        HAL_Delay(10);
        // Move to the next entry in the circular log
        index = (index + 1) % NUM_OF_LOGS;
    }
}



