#include <stdio.h>
#include "esp_system.h"
#include "packet.h"
#include "driver/uart.h"
#include "system.h"

QueueHandle_t system_queue;

TaskHandle_t system_task_handle;

esp_err_t system_init() {
    system_queue = xQueueCreate(10, sizeof(system_msg_t));

    return ESP_OK;
}

void system_task(void *arg) {
    system_msg_t sys_msg;
    
    while(1) {
        system_event_t sys_event = SYSTEM_EVENT_NONE;
        if (xQueueReceive(system_queue, &sys_msg, portMAX_DELAY) == pdTRUE) {
            if (sys_msg.source == SYSTEM_SRC_HUB) {
                switch (sys_msg.msg.hub_msg.cmd_id) {
                case CMD_PING:
                    sys_event = SYSTEM_EVENT_PING;
                    break;
                case CMD_ANIM_START:
                    sys_event = SYSTEM_EVENT_ANIM;
                    break;
                case CMD_EMERGENCY:
                    sys_event = SYSTEM_EVENT_EMERGENCY;
                    break;
                case CMD_GET_SENSORS:
                    sys_event = SYSTEM_EVENT_GET_SENSORS;
                    break;
                default:
                    break;
                }
            } else if (sys_msg.source == SYSTEM_SRC_SUB) {

            }

            switch (sys_event) {
            case SYSTEM_EVENT_PING:
                // Send pong back to hub
                break;
            case SYSTEM_EVENT_ANIM:
                // Forward event to Sub-ESP
                break;
            case SYSTEM_EVENT_EMERGENCY:
                // Emergency logic
                break;
            case SYSTEM_EVENT_GET_SENSORS:
                break;
            }
        }
    }
    vTaskDelete(NULL);
}