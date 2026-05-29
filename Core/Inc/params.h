/**
 * @file params.h
 * @brief Parameter management system for sensor gateway
 */

#ifndef INC_PARAMS_H_
#define INC_PARAMS_H_

#include "stdint.h"
#include "stdbool.h"
#include "flash_interface.h"
#include "input_output.h"  // For sensor_mode_t

/** @brief Enable state for boolean parameters */
#define ENABLE	1U
/** @brief Disable state for boolean parameters */
#define DISABLE	0U

/** @brief Flash page address for PID data */
#define BOOT_DATA_CONFIGURATIONS_PAGE_ADDR 	ADDR_FLASH_PAGE_125
/** @brief Flash page address for application data configuration */
#define APP_DATA_CONFIGURATIONS_PAGE_ADDR	ADDR_FLASH_PAGE_126
/** @brief Value indicating user-configured data */
#define USER_CONFIGURED_DATA				0xAAU
/** @brief Value indicating user-configured data is out of range*/
#define DATA_OUT_OF_RANGE					0xFFFEU

/**
 * @brief Parameter metadata structure
 */
typedef struct {
    uint32_t min;          /**< Minimum allowed value */
    uint32_t max;          /**< Maximum allowed value */
    uint32_t def;          /**< Default value */
} parameter_meta_t;

/**
 * @brief Application Parameter Command Indices
 */
typedef enum
{
	INDEX_CARD_CONFIG = 0,               	/**< Card configuration magic value */
	INDEX_UNIQUE_ID,                       	/**< Unique device identifier */
	INDEX_SENSOR_MODE,						/**< Sensor operating mode */
	INDEX_PADDING_PARAM,					/**< Padding parameter to keep array size even for 64-bit flash writes */
	TOTAL_APP_CONFIGURATION_PARAMETERS,        	/**< Total number of configuration parameters */

	SP_CMD_DEBUG_MODE = 10U,				/**< Debug mode enable/disable */
	SP_CMD_WRITE_PERMANENTALY,				/**< Write parameters permanently */
	TOTAL_SP_PARAMETERS_CMDS,        		/**< Total special command value */
} parameter_cmd_index_t;

/**
 * @brief Boot parameters index
 */
typedef enum
{
	INDEX_BOOT_MODE_INDICATION = 0U,         	/**< Boot mode indication flag */
	INDEX_HOST_ID,                      	/**< Host ID for communication */
	INDEX_FIRMWARE_SIZE,                	/**< Firmware size in bytes */
	INDEX_FIRMWARE_CRC,                 	/**< Firmware CRC checksum */
	TOTAL_BOOT_CONFIGURATION_PARAMETERS     /**< Total number of configuration parameters */
} boot_parameter_index_t;

/**
 * @brief Flash configuration page identifiers
 */
typedef enum
{
	INDEX_FLASH_BOOT_CONFIGURATION_PAGE = 125U, /**< Flash page index for PID configuration */
	INDEX_FLASH_APP_CONFIGURATION_PAGE,        	/**< Flash page index for application configuration */
	INDEX_LOG_STORE_PAGE,						/**< Flash page index for logs */
} config_flash_page_handler;

// Public APIs
bool write_app_data_configuration(config_flash_page_handler flash_page_number);
bool read_app_data_configuration(config_flash_page_handler flash_page_number);
bool set_app_configuration(void);
bool params_set(config_flash_page_handler flash_page_number, parameter_cmd_index_t idx, uint32_t value);
void params_apply_all(void);
void params_apply_default(void);

// Set / Get Functions for Modbus registers
uint16_t params_get_holding_reg(uint16_t reg_addr);
bool params_set_holding_reg(uint16_t reg_addr, uint16_t value);

// Unpacked Getters/Setters for parameters
void set_config_unique_id_addr(void);
uint8_t get_config_unique_id(void);
void set_config_sensor_mode(void);
sensor_mode_t get_config_sensor_mode(void);
void set_config_debug_mode(bool mode);
bool get_config_debug_mode(void);

#endif /* INC_PARAMS_H_ */
