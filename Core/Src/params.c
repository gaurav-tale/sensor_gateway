/**
 * @file params.c
 * @brief Parameter management implementation for sensor gateway
 */

#include "params.h"
#include "flash_interface.h"
#include "log.h"

/** @brief Configuration parameter storage array */
uint32_t card_config_params[TOTAL_APP_CONFIGURATION_PARAMETERS];

/** @brief Boot configuration parameter storage array */
uint32_t boot_config_params[TOTAL_BOOT_CONFIGURATION_PARAMETERS];

/**
 * @brief Parameter metadata array
 *
 * Contains validation limits and default values for active configuration parameters.
 */
static const parameter_meta_t parameter_meta[TOTAL_APP_CONFIGURATION_PARAMETERS] =
{
    [INDEX_CARD_CONFIG]	= { .min = 0, 	.max = 0xFFFFFFFF, .def = 0xAA},
    [INDEX_UNIQUE_ID]   = { .min = 1,   .max = 247,  	.def = 1},
    [INDEX_SENSOR_MODE]	= { .min = SENSOR_DARK_MODE, .max = SENSOR_LIGHT_MODE,  .def = SENSOR_DARK_MODE},
    [INDEX_PADDING_PARAM] = { .min = 0, .max = 0xFFFFFFFF, .def = 0},
};

/**
 * @brief Read application and boot-loader data configuration from flash memory
 */
bool read_app_data_configuration(config_flash_page_handler flash_page_number)
{
	if(flash_page_number == INDEX_FLASH_BOOT_CONFIGURATION_PAGE)
	{
		for (uint8_t current_param_index = INDEX_BOOT_MODE_INDICATION; current_param_index < TOTAL_BOOT_CONFIGURATION_PARAMETERS; current_param_index++)
		{
			if (ReadVariable(BOOT_DATA_CONFIGURATIONS_PAGE_ADDR + (current_param_index * 4), &boot_config_params[current_param_index]) == EE_READ_OVER_LIMIT_ERROR)
			{
				return false;
			}
		}
	}

	if(flash_page_number == INDEX_FLASH_APP_CONFIGURATION_PAGE)
	{
		for (uint8_t current_param_index = INDEX_CARD_CONFIG; current_param_index < TOTAL_APP_CONFIGURATION_PARAMETERS; current_param_index++)
		{
			if (ReadVariable(APP_DATA_CONFIGURATIONS_PAGE_ADDR + (current_param_index * 4), &card_config_params[current_param_index]) == EE_READ_OVER_LIMIT_ERROR)
			{
				return false;
			}
		}
	}
	return true;
}

/**
 * @brief Write application data configuration to flash memory
 */
bool write_app_data_configuration(config_flash_page_handler flash_page_number)
{
	bool status = true;

	HAL_FLASH_Unlock();

	if(flash_page_number == INDEX_FLASH_BOOT_CONFIGURATION_PAGE)
	{
		if (FI_PageErase(BOOT_DATA_CONFIGURATIONS_PAGE_ADDR, 1) == EE_OK)
		{
			for (uint8_t current_param_index = INDEX_BOOT_MODE_INDICATION; current_param_index < TOTAL_BOOT_CONFIGURATION_PARAMETERS; current_param_index += 2)
			{
				if (status)
				{
					uint64_t d_word_data = (uint64_t)boot_config_params[current_param_index + 1];
					d_word_data = (d_word_data << 32) | boot_config_params[current_param_index];

					if (FI_WriteDoubleWord(BOOT_DATA_CONFIGURATIONS_PAGE_ADDR + (current_param_index * 4), d_word_data) != HAL_OK)
					{
						add_log_entry_safe(&logBuffer, __LINE__, __FILE__, "fail - flash pid page write");
						status = false;
					}
				}
			}
		}
		else
		{
			add_log_entry_safe(&logBuffer, __LINE__, __FILE__, "fail - flash pid page erase");
			status = false;
		}
	}
	else if(flash_page_number == INDEX_FLASH_APP_CONFIGURATION_PAGE)
	{
		if (FI_PageErase(APP_DATA_CONFIGURATIONS_PAGE_ADDR, 1) == EE_OK)
		{
			for (uint8_t current_param_index = INDEX_CARD_CONFIG; current_param_index < TOTAL_APP_CONFIGURATION_PARAMETERS ; current_param_index += 2)
			{
				if (status)
				{
					uint64_t d_word_data = (uint64_t)card_config_params[current_param_index + 1];
					d_word_data = (d_word_data << 32) | card_config_params[current_param_index];

					if (FI_WriteDoubleWord(APP_DATA_CONFIGURATIONS_PAGE_ADDR + (current_param_index * 4), d_word_data) != HAL_OK)
					{
						add_log_entry_safe(&logBuffer, __LINE__, __FILE__, "fail - flash app page write");
						status = false;
					}
				}
			}
		}
		else
		{
			add_log_entry_safe(&logBuffer, __LINE__, __FILE__, "fail - flash app page erase");
			status = false;
		}
	}

	HAL_FLASH_Lock();

	return status;
}

/**
 * @brief Initialize and set application configuration
 */
bool set_app_configuration(void)
{
	// Load boot configuration parameters
	read_app_data_configuration(INDEX_FLASH_BOOT_CONFIGURATION_PAGE);

	// Load application configuration parameters
	if (read_app_data_configuration(INDEX_FLASH_APP_CONFIGURATION_PAGE))
	{
		if (card_config_params[INDEX_CARD_CONFIG] != USER_CONFIGURED_DATA)
		{
			params_apply_default();
		}
		else
		{
			params_apply_all();
		}
	}
	else
	{
		add_log_entry_safe(&logBuffer, __LINE__, __FILE__, "failed to read app data configuration");
		return false;
	}

	return true;
}

/**
 * @brief Apply a single configuration parameter
 */
void params_apply(parameter_cmd_index_t index)
{
    switch (index)
    {
		case INDEX_UNIQUE_ID:
		{
			set_config_unique_id_addr();
		}
		break;

		case INDEX_SENSOR_MODE:
		{
			set_config_sensor_mode();
		}
		break;

        default:
		break;
    }
}

/**
 * @brief Apply all configuration parameters
 */
void params_apply_all(void)
{
	for (uint8_t temp_param_index = INDEX_UNIQUE_ID; temp_param_index < TOTAL_APP_CONFIGURATION_PARAMETERS; temp_param_index++)
	{
		params_apply((parameter_cmd_index_t)temp_param_index);
	}
}

/**
 * @brief Apply all default configuration parameters
 */
void params_apply_default(void)
{
	for (parameter_cmd_index_t temp_param_index = INDEX_CARD_CONFIG; temp_param_index < TOTAL_APP_CONFIGURATION_PARAMETERS; temp_param_index++)
	{
		params_set(INDEX_FLASH_APP_CONFIGURATION_PAGE, temp_param_index, parameter_meta[temp_param_index].def);
	}

	if (write_app_data_configuration(INDEX_FLASH_APP_CONFIGURATION_PAGE) == false)
	{
		add_log_entry_safe(&logBuffer, __LINE__, __FILE__, "failed to write default app configuration");
	}
}

/**
 * @brief Set a parameter value with validation
 */
bool params_set(config_flash_page_handler flash_page_number, parameter_cmd_index_t idx, uint32_t value)
{
    if (flash_page_number == INDEX_FLASH_BOOT_CONFIGURATION_PAGE)
	{
		if ((uint32_t)idx < TOTAL_BOOT_CONFIGURATION_PARAMETERS)
		{
			boot_config_params[(boot_parameter_index_t)idx] = value;
		}
		else
		{
			return false;
		}
	}
    else if (flash_page_number == INDEX_FLASH_APP_CONFIGURATION_PAGE)
    {
		if ((uint32_t)idx >= TOTAL_APP_CONFIGURATION_PARAMETERS)
		{
			add_log_entry_safe(&logBuffer, __LINE__, __FILE__, "params_set: invalid parameter index");
			return false;
		}

		if (value < parameter_meta[idx].min)
		{
			add_log_entry_safe(&logBuffer, __LINE__, __FILE__, "params_set: value below minimum");
			return false;
		}

		if (value > parameter_meta[idx].max)
		{
			add_log_entry_safe(&logBuffer, __LINE__, __FILE__, "params_set: value above maximum");
			return false;
		}

		card_config_params[idx] = value;
		params_apply(idx);
    }

    return true;
}

/**
 * @brief Set a parameter by Modbus holding register address
 */
bool params_set_holding_reg(uint16_t reg_addr, uint16_t value)
{
    switch (reg_addr)
    {
        case 0:
            return false; // Read-only card config magic value (used internally by system)
        case 1:
            return params_set(INDEX_FLASH_APP_CONFIGURATION_PAGE, INDEX_UNIQUE_ID, value);
        case 2:
            return params_set(INDEX_FLASH_APP_CONFIGURATION_PAGE, INDEX_SENSOR_MODE, value);
        case 3:
            set_config_debug_mode(value != 0);
            return true;
        case 4:
            if (value != 0) {
                // Trigger permanent write to flash and return status
                bool success_app = write_app_data_configuration(INDEX_FLASH_APP_CONFIGURATION_PAGE);
                bool success_boot = write_app_data_configuration(INDEX_FLASH_BOOT_CONFIGURATION_PAGE);
                if (success_app && success_boot) {
                    add_log_entry_safe(&logBuffer, __LINE__, __FILE__, "Parameters saved permanently to flash");
                    return true;
                } else {
                    add_log_entry_safe(&logBuffer, __LINE__, __FILE__, "Flash write failed");
                    return false;
                }
            }
            return true;
        case 5:
            return params_set(INDEX_FLASH_BOOT_CONFIGURATION_PAGE, INDEX_BOOT_MODE_INDICATION, value);
        case 6:
            return params_set(INDEX_FLASH_BOOT_CONFIGURATION_PAGE, INDEX_HOST_ID, value);
        case 7:
            return params_set(INDEX_FLASH_BOOT_CONFIGURATION_PAGE, INDEX_FIRMWARE_SIZE, value);
        case 8:
            return params_set(INDEX_FLASH_BOOT_CONFIGURATION_PAGE, INDEX_FIRMWARE_CRC, value);
        default:
            return false; // Reserved registers 9 to 19 cannot be written
    }
}

/**
 * @brief Get a parameter by Modbus holding register address
 */
uint16_t params_get_holding_reg(uint16_t reg_addr)
{
    switch (reg_addr)
    {
        case 0:
            return (uint16_t)card_config_params[INDEX_CARD_CONFIG];
        case 1:
            return (uint16_t)card_config_params[INDEX_UNIQUE_ID];
        case 2:
            return (uint16_t)card_config_params[INDEX_SENSOR_MODE];
        case 3:
            return (uint16_t)get_config_debug_mode();
        case 4:
            return 0; // Trigger write permanently command register reads as 0
        case 5:
            return (uint16_t)boot_config_params[INDEX_BOOT_MODE_INDICATION];
        case 6:
            return (uint16_t)boot_config_params[INDEX_HOST_ID];
        case 7:
            return (uint16_t)boot_config_params[INDEX_FIRMWARE_SIZE];
        case 8:
            return (uint16_t)boot_config_params[INDEX_FIRMWARE_CRC];
        default:
            return 0; // Reserved registers 9 to 19 return 0
    }
}
