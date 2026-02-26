#include "packet.h"
#include <string.h>
#include "esp_mac.h"
#include "esp_log.h"
#include "esp_system.h"

static const char *TAG = "uart_pkt";

uint16_t compute_crc16(uint8_t *data, size_t len) {
    uint16_t crc = 0x0000;
    for (size_t i = 0; i < len; i++) {
        crc ^= (uint16_t)data[i] << 8;
        for (uint8_t i = 0; i < 8; i++) {
            crc = (crc & 0x8000)
                    ? (crc << 1) ^ CRC_POLY
                    : (crc << 1);
        }
    }
    return crc;
}

/**
 * Encode the packet `pkt` in the byte array `buf`
*/
esp_err_t upacket_encode(const upacket_t *pkt, uint8_t *buf, size_t buf_size, size_t *out_len)
{
    if (pkt->len > UPKT_MAX_PAYLOAD) {
        ESP_LOGE(TAG, "Payload too large: %u > %u", pkt->len, UPKT_MAX_PAYLOAD);
        return ESP_ERR_INVALID_ARG;
    }

    size_t frame_len = UPKT_HEADER_LEN + pkt->len + 2;
    if (buf_size < frame_len) {
        ESP_LOGE(TAG, "Buffer too small: need %zu, have %zu", frame_len, buf_size);
        return ESP_ERR_INVALID_ARG;
    }

    size_t idx = 0;

    buf[idx++] = UPKT_SOF;
    buf[idx++] = pkt->len;
    buf[idx++] = pkt->type;

    if (pkt->len > 0) {
        memcpy(&buf[idx], pkt->data, pkt->len);
        idx += pkt->len;
    }

    // CRC16 over everything after SOF (LEN + TYPE + PAYLOAD)
    uint16_t crc = compute_crc16(&buf[1], idx - 1);
    buf[idx++] = (uint8_t)(crc & 0xFF);  // low 
    buf[idx++] = (uint8_t)(crc >> 8);    // high

    *out_len = idx;
    return ESP_OK;
}

void uparser_init(uparser_t *parser){
    memset(parser, 0, sizeof(*parser));
    parser->state = PARSE_SOF;
}

bool uparser_take(uparser_t *parser, uint8_t byte, upacket_t *out_pkt) {
    // ESP_LOGI(TAG, "Got byte: %u in state %u", byte, parser->state);
    switch (parser->state) {
        case PARSE_SOF:
            if (byte == UPKT_SOF) {
                parser->state = PARSE_LEN;
                parser->crc = 0x0000;
            }
            break;
        case PARSE_LEN:
            parser->pkt.len = byte;

            // Shift byte in crc register
            parser->crc ^= (uint16_t)byte << 8;
            for (uint8_t i = 0; i < 8; i++) {
                parser->crc = (parser->crc & 0x8000)
                      ? (parser->crc << 1) ^ CRC_POLY
                      : (parser->crc << 1);
            }

            if (parser->pkt.len > UPKT_MAX_PAYLOAD) {
                ESP_LOGD(TAG, "Invalid length %u", parser->pkt.len);
                parser->state = PARSE_SOF;
                break;
            }
            parser->state = PARSE_TYPE;
            break;
        case PARSE_TYPE:
            parser->pkt.type = byte;
            parser->bytes_received = 0;

            // Shift byte in crc register
            parser->crc ^= (uint16_t)byte << 8;
            for (uint8_t i = 0; i < 8; i++) {
                parser->crc = (parser->crc & 0x8000)
                      ? (parser->crc << 1) ^ CRC_POLY
                      : (parser->crc << 1);
            }

            if (parser->pkt.len == 0) {
                parser->state = PARSE_CRC_LOW;
                break;
            }

            parser->state = PARSE_DATA;
            break;
        case PARSE_DATA:
            parser->pkt.data[parser->bytes_received++] = byte;

             // Shift byte in crc register
            parser->crc ^= (uint16_t)byte << 8;
            for (uint8_t i = 0; i < 8; i++) {
                parser->crc = (parser->crc & 0x8000)
                      ? (parser->crc << 1) ^ CRC_POLY
                      : (parser->crc << 1);
            }

            if (parser->bytes_received >= parser->pkt.len) {
                parser->state = PARSE_CRC_LOW;
            }
            break;
        case PARSE_CRC_LOW:
            parser->crc_low = byte;
            parser->state = PARSE_CRC_HIGH;
            break;
        case PARSE_CRC_HIGH:
            uint16_t message_crc = (uint16_t)parser->crc_low | ((uint16_t)byte << 8);
            parser->state = PARSE_SOF;

            if (message_crc != parser->crc) {
                ESP_LOGD(TAG, "CRC mismatch: calculated %u, expected %u", parser->crc, message_crc);
                break;
            }
            *out_pkt = parser->pkt;
            return true;
        default:
            parser->state = PARSE_SOF;
            break;
    }
    return false;
}

void print_bytes(uint8_t *data, size_t len) {
  printf("[ ");
  for (size_t i = 0; i < len; i++) {
    printf("%*u ", 3, data[i]);
  }
  printf("]\n");
}