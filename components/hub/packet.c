#include "hub_packet.h"
#include "esp_mac.h"
#include "esp_log.h"
#include "esp_system.h"
#include <string.h>

static const char *TAG = "hub_pkt";

void hub_parser_init(hub_parser_t *hub_parser) {
    memset(hub_parser, 0, sizeof(*hub_parser));
    hub_parser->state = HUB_PARSE_SOF;
}

static uint8_t CRC8_Calc(uint8_t *data, uint8_t len) {
    uint8_t crc = 0x00;
    for (uint8_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (uint8_t j = 0; j < 8; j++) {
            if (crc & 0x80) crc = (crc << 1) ^ 0x07;
            else crc <<= 1;
        }
    }
    return crc;
}

uint8_t crc_feed(uint8_t crc_current, uint8_t byte) {
    crc_current ^= byte;
    for (uint8_t i = 0; i < 8; i++) {
        crc_current = (crc_current & 0x80)
            ? (crc_current << 1) ^ SENTINEL_CRC_POLY
            : (crc_current << 1);
    }
    return crc_current;
}

void hub_packet_encode(
    Sentinel_Sensor_Response_t* pkt, 
    uint16_t cup_weight, 
    uint8_t temperature,
    uint8_t noise_level,
    uint8_t status_flags,
    uint8_t vote_data)
{
    pkt->start_byte   = SENTINEL_START_BYTE;
    pkt->seat_id      = 0x01; // TODO Discussing seat_id
    pkt->cmd_id       = 0x41; // GET_SENSORS response
    pkt->len          = 0x06;
    pkt->cup_weight   = cup_weight;
    pkt->temperature  = temperature;
    pkt->noise_level  = noise_level;
    pkt->vote_data    = vote_data;

    pkt->crc          = CRC8_Calc((uint8_t*)(&pkt->seat_id), pkt->len);
    pkt->end_byte     = SENTINEL_END_BYTE;
}

bool hub_parser_take(hub_parser_t *hub_parser, uint8_t byte, Sentinel_Request_t *out_pkt) {
    switch (hub_parser->state) {
        case HUB_PARSE_SOF:
            if (byte == SENTINEL_START_BYTE) {
                hub_parser->state = HUB_PARSE_TID;
                hub_parser->crc = 0x00;
            }
            break;
        case HUB_PARSE_TID:
            hub_parser->pkt.target_id = byte;
            hub_parser->crc = crc_feed(hub_parser->crc, byte);
            hub_parser->state = HUB_PARSE_CID;
            break;
        case HUB_PARSE_CID:
            hub_parser->pkt.cmd_id = byte;
            hub_parser->crc = crc_feed(hub_parser->crc, byte);
            hub_parser->state = HUB_PARSE_LEN;
            break;
        case HUB_PARSE_LEN:
            hub_parser->pkt.payload_len = byte;
            hub_parser->bytes_received = 0;
            hub_parser->crc = crc_feed(hub_parser->crc, byte);
            if (byte == 0) {
                hub_parser->state = HUB_PARSE_CRC;
                break;
            }
            if (byte > MAX_PAYLOAD) {
                ESP_LOGD(TAG, "Invalid length: %u > %u", byte, MAX_PAYLOAD);
                hub_parser->state = HUB_PARSE_SOF;
                break;
            }
            hub_parser->state = HUB_PARSE_DATA;
            break;
        case HUB_PARSE_DATA:
            hub_parser->pkt.payload[hub_parser->bytes_received++] = byte;

            hub_parser->crc = crc_feed(hub_parser->crc, byte);

            if (hub_parser->bytes_received >= hub_parser->pkt.payload_len) {
                hub_parser->state = HUB_PARSE_CRC;
            }
            break;
        case HUB_PARSE_CRC:
            if (byte != hub_parser->crc) {
                ESP_LOGD(TAG, "CRC mismatch: calculated %u, expected %u", hub_parser->crc, byte);
                break;
            }
            hub_parser->state = HUB_PARSE_EOF;
            break;
        case HUB_PARSE_EOF:
            hub_parser->state = HUB_PARSE_SOF;
            if (byte == SENTINEL_END_BYTE) {
                *out_pkt = hub_parser->pkt;
                return true;
            }
            break;
        default:
            hub_parser->state = HUB_PARSE_SOF;
            break;
    }
    return false;
}