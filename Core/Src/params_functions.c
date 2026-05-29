/**
 * @file params_functions.c
 * @brief Parameter configuration functions implementation for sensor gateway
 */

#include "params.h"
#include "log.h"

/** @brief Active parameters stored in variables */
static uint8_t unique_id = 1;
static sensor_mode_t sensor_mode = SENSOR_DARK_MODE;

/** @brief External debug mode variable from log.c */
extern bool debugModeEnable;

/** @brief External variable from params.c */
extern uint32_t card_config_params[TOTAL_APP_CONFIGURATION_PARAMETERS];

/**
 * @brief Set unique ID address from config parameter
 */
void set_config_unique_id_addr(void)
{
	unique_id = (uint8_t)card_config_params[INDEX_UNIQUE_ID];
}

/**
 * @brief Get unique ID address
 */
uint8_t get_config_unique_id(void)
{
    return unique_id;
}

/**
 * @brief Set sensor mode from config parameter
 */
void set_config_sensor_mode(void)
{
    sensor_mode = (sensor_mode_t)card_config_params[INDEX_SENSOR_MODE];
}

/**
 * @brief Get sensor mode
 */
sensor_mode_t get_config_sensor_mode(void)
{
    return sensor_mode;
}

/**
 * @brief Set debug mode (logging enable/disable)
 */
void set_config_debug_mode(bool mode)
{
    debugModeEnable = mode;
}

/**
 * @brief Get debug mode state
 */
bool get_config_debug_mode(void)
{
    return debugModeEnable;
}
