#include <stdio.h>
#include "board.h"
#include "esp_mac.h"
#include "esp_log.h"
#include "uart_comms.h"
#include "hub.h"

static const char *TAG = "board";

void board_init(void) {
    ESP_LOGI(TAG, "Initializing board: %s", BOARD_NAME);

    // Initialize the UART line between the two ESPs in 
    // the seat node
    // ESP_ERROR_CHECK(local_node_comms_init());

    /**
     * Task creation
     * 
     * Local UART TX Task - Master to slave ESP UART communications
     * 
    */
    // xTaskCreate(local_uart_rx_task, "local_uart_rx_task", 1024*2, NULL, LOCAL_UART_TASK_PRIO, NULL);

#if defined(CONFIG_BOARD_TYPE_MASTER)
    // Master
    ESP_ERROR_CHECK(hub_comms_init());
    xTaskCreate(hub_rx_task, "hub_rs485_rx_task", 1024*2, NULL, HUB_UART_TASK_PRIO, NULL);
    
#elif defined(CONFIG_BOARD_TYPE_SLAVE)
    // Slave
#endif
}

const char* board_get_name(void) {
    return BOARD_NAME;
}
