#pragma once

#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "packet.h"

extern QueueHandle_t local_uart_queue;
extern uparser_t local_parser;

esp_err_t local_node_comms_init(void);

void local_uart_rx_task(void *arg);

esp_err_t uart_send_packet(uint8_t type, uint8_t *payload, size_t len);