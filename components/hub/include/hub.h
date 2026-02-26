#pragma once

#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hub_packet.h"
#include "driver/gpio.h"

extern QueueHandle_t hub_queue;
extern hub_parser_t hub_parser;

esp_err_t hub_comms_init(void);
void hub_rx_task(void *arg);
void hub_packet_encode(
    Sentinel_Sensor_Response_t* pkt, 
    uint16_t cup_weight, 
    uint8_t temperature,
    uint8_t noise_level,
    uint8_t status_flags,
    uint8_t vote_data);
