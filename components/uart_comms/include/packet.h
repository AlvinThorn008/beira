#pragma once

/**
 * This header file provides important constants and structures for creating/interpreting
 * the data sent between the master and slave ESP over UART. 
 * 
 * The protocol follows a standard framed layout, supports variable length payloads and
 * includes a CRC for error detection.
 * 
 * Packet structure (Byte level)
 * START | LEN | TYPE | D0 | D1 | D2 | CRC_LOW | CRC_HIGH
*/

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "esp_err.h"

// === Protocol constants
#define UPKT_SOF 0xAA
#define UPKT_MAX_PAYLOAD 128
#define UPKT_MAX_PACKET_SIZE 133
#define UPKT_HEADER_LEN 3
#define CRC_POLY 0x1021

// Packet data structure
typedef struct {
    uint8_t type;
    uint8_t len;
    uint8_t data[UPKT_MAX_PAYLOAD];
} upacket_t;

typedef enum {
    PARSE_SOF,
    PARSE_LEN,
    PARSE_TYPE,
    PARSE_DATA,
    PARSE_CRC_LOW,
    PARSE_CRC_HIGH
} uparse_state_t;

typedef struct {
    uparse_state_t state;
    upacket_t pkt;
    uint8_t bytes_received;
    uint16_t crc;
    uint8_t crc_low;
} uparser_t;

esp_err_t upacket_encode(const upacket_t *pkt, uint8_t *buf, size_t buf_size, size_t *out_len);
void uparser_init(uparser_t *parser);
bool uparser_take(uparser_t *parser, uint8_t byte, upacket_t *out_pkt);

uint16_t compute_crc16(uint8_t *data, size_t len);
void print_bytes(uint8_t *data, size_t len);