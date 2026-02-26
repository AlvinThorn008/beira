#pragma once

#include "driver/gpio.h"
#include "driver/uart.h"

#define CONFIG_BOARD_TYPE_MASTER

#ifdef __cplusplus
extern "C" {
#endif

// Board selection
#if defined(CONFIG_BOARD_TYPE_MASTER)
    #include "board_master.h"
#elif defined(CONFIG_BOARD_TYPE_SLAVE)
    #include "board_slave.h"
#else
    #error "No board type defined. Set CONFIG_BOARD_TYPE_MASTER or CONFIG_BOARD_TYPE_SLAVE in menuconfig"
#endif

/**
 * Initialize board-specific hardware
 * 
 * Call this early in app_main() before using any peripherals.
 */
void board_init(void);

/**
 * Get human-readable board name
 */
const char* board_get_name(void);

#ifdef __cplusplus
}
#endif