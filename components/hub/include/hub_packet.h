#pragma once

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "esp_err.h"
#include "sentinel_protocol.h"

typedef enum {
    HUB_PARSE_SOF,
    HUB_PARSE_TID,
    HUB_PARSE_CID,
    HUB_PARSE_LEN,
    HUB_PARSE_DATA,
    HUB_PARSE_CRC,
    HUB_PARSE_EOF
} hub_parser_state_t;

typedef struct {
    hub_parser_state_t state;
    Sentinel_Request_t pkt;
    uint8_t bytes_received;
    uint16_t crc;
} hub_parser_t;


void hub_parser_init(hub_parser_t *hub_parser);
bool hub_parser_take(hub_parser_t *hub_parser, uint8_t byte, Sentinel_Request_t *out_pkt);

uint8_t crc_feed(uint8_t crc_current, uint8_t byte);
