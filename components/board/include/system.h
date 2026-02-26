#pragma once

#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "uart_comms.h"
#include "hub.h"

typedef enum {
    SYSTEM_EVENT_WAKE,
    SYSTEM_EVENT_ANIM,
    SYSTEM_EVENT_PING,
    SYSTEM_EVENT_EMERGENCY,
    SYSTEM_EVENT_GET_SENSORS,
    SYSTEM_EVENT_NONE
} system_event_t;

typedef enum {
    SYSTEM_SRC_HUB,
    SYSTEM_SRC_SUB
} system_msg_src_t;

extern QueueHandle_t local_uart_queue;

typedef struct {
    system_msg_src_t source;

    union {
        Sentinel_Request_t hub_msg;
        upacket_t sub_msg;
    } msg;
} system_msg_t;