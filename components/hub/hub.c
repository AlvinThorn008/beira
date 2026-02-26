#include "hub.h"
#include "driver/uart.h"
#include "hal/uart_ll.h"
#include "esp_mac.h"
#include "esp_log.h"
#include "esp_system.h"
#include "board.h"
#include "soc/uart_struct.h"

QueueHandle_t hub_queue;
hub_parser_t hub_parser;

// The scratch is large enough to read the whole rx buffer
static uint8_t rx_scratch[HUB_RX_BUF_SIZE];
TaskHandle_t task_handle;

static const char *TAG = "hub_comms";

esp_err_t hub_comms_init() {
    const uart_config_t uart_config = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .rx_flow_ctrl_thresh = 122,
        .source_clk = UART_SCLK_DEFAULT
    };

    uart_intr_config_t uart_intr = {
        .intr_enable_mask = UART_INTR_RXFIFO_FULL | UART_INTR_RXFIFO_TOUT | UART_INTR_RXFIFO_OVF,
        .rxfifo_full_thresh = 64,
        .rx_timeout_thresh = 3,
        .txfifo_empty_intr_thresh = 10
    };

    hub_queue = xQueueCreate(20, sizeof(uart_event_t));
    ESP_ERROR_CHECK(uart_driver_install(UART_NUM_HUB, HUB_RX_BUF_SIZE, HUB_TX_BUF_SIZE, 20, &hub_queue, 0));

    ESP_ERROR_CHECK(uart_param_config(UART_NUM_HUB, &uart_config));
    ESP_ERROR_CHECK(uart_set_pin(UART_NUM_HUB, UART_TXD_HUB, UART_RXD_HUB, UART_RTS_HUB, UART_PIN_NO_CHANGE));
    ESP_ERROR_CHECK(uart_set_mode(UART_NUM_HUB, UART_MODE_RS485_HALF_DUPLEX));
    ESP_ERROR_CHECK(uart_set_rx_timeout(UART_NUM_HUB, 3));

    ESP_ERROR_CHECK(uart_intr_config(UART_NUM_HUB, &uart_intr));
    ESP_ERROR_CHECK(uart_enable_rx_intr(UART_NUM_HUB));

    uart_enable_pattern_det_baud_intr(UART_NUM_HUB, SENTINEL_START_BYTE, 1, 9, 0, 0);
    uart_pattern_queue_reset(UART_NUM_HUB, 8);

    hub_parser_init(&hub_parser);

    xTaskCreate(hub_rx_task, "hub_evt", HUB_UART_TASK_STACK, NULL, HUB_UART_TASK_PRIO, &task_handle);

    uart_dev_t *uart_dev = UART_LL_GET_HW(UART_NUM_HUB);

    ESP_LOGI(TAG, "=== RS-485 Register Dump ===");
    ESP_LOGI(TAG, "rs485_conf.en = %d (should be 1)", uart_dev->rs485_conf.rs485_en);
    ESP_LOGI(TAG, "rs485_conf.dl0_en = %d", uart_dev->rs485_conf.dl0_en);
    ESP_LOGI(TAG, "rs485_conf.dl1_en = %d", uart_dev->rs485_conf.dl1_en);
    ESP_LOGI(TAG, "conf0.irda_en = %d (should be 0)", uart_dev->conf0.irda_en);
    ESP_LOGI(TAG, "============================");

    return ESP_OK;
}

void hub_rx_task(void *arg) {
    uart_event_t event;
    Sentinel_Request_t decoded_pkt;
    Sentinel_Sensor_Response_t response_pkt;

    for (;;) {
        if (xQueueReceive(hub_queue, (void*)&event, (TickType_t)portMAX_DELAY)) {
            switch (event.type) {
                case UART_DATA:
                    ESP_LOGD(TAG, "Received UART Data");
                    int bytes_read = uart_read_bytes(UART_NUM_HUB, rx_scratch, event.size, portMAX_DELAY);
                    if (bytes_read == 0) break;

                    for (int i = 0; i < bytes_read; i++){
                        if (hub_parser_take(&hub_parser, rx_scratch[i], &decoded_pkt)) {
                            switch (decoded_pkt.cmd_id) {
                            case CMD_GET_SENSORS:
                                ESP_LOGD(TAG, "(packet): recv GET_SENSORS");
                                hub_packet_encode(&response_pkt, 
                                    (uint16_t)(rand() % UINT16_MAX), 
                                    (uint8_t)(rand() % UINT8_MAX),
                                    (uint8_t)(rand() % UINT8_MAX),
                                    (uint8_t)(rand() % UINT8_MAX),
                                    (uint8_t)(rand() % UINT8_MAX)
                                );
                                ESP_LOGD(TAG, "(packet): send GET_SENSORS[cw=%lu, t=%u, n=%u, s=%u, v=%u]",
                                response_pkt.cup_weight, response_pkt.temperature, response_pkt.noise_level, response_pkt.status_flags, response_pkt.vote_data);
                                break;
                            case 0x10:
                                ESP_LOGD(TAG, "(packet): recv GOAL");
                                break;
                            case 0x21:
                                ESP_LOGD(TAG, "(packet): recv ANIM_START");
                                if (decoded_pkt.payload_len >= 4 && decoded_pkt.payload[0] == 0xE1) {
                                    uint8_t dir = decoded_pkt.payload[2];
                                    if (dir == 0xAA) ESP_LOGD(TAG, "(packet): dir LEFT");
                                    else if (dir == 0x55) ESP_LOGD(TAG, "(packet): dir RIGHT");
                                }
                                break;
                            case 0x99:
                                ESP_LOGD(TAG, "(packet): recv EMERGENCY");
                                break;
                            default:
                            }
                        }
                    }
                    break;
                case UART_PATTERN_DET:
                    ESP_LOGD(TAG, "UART Start position detected");
                    uart_get_buffered_data_len(UART_NUM_HUB, (size_t*)&event.size);

                    if (event.size > 0) {
                        int bytes_read = uart_read_bytes(UART_NUM_HUB, rx_scratch, event.size, portMAX_DELAY);
                        for (int i = 0; i < bytes_read; i++) {
                            if (hub_parser_take(&hub_parser, rx_scratch[i], &decoded_pkt)) {
                                uint8_t msg_out[5] = { 0xAA, 2, 0, 0, 0 };
                                switch (decoded_pkt.cmd_id) {
                                case CMD_PING:
                                    ESP_LOGI(TAG, "PING received");
                                    break;
                                case CMD_ANIM_START:
                                    ESP_LOGI(TAG, "Forwarding ANIM event");
                                    msg_out[2] = 0x02;
                                    uart_write_bytes(UART_NUM_HUB, msg_out, 5);
                                    break;
                                case CMD_EMERGENCY:
                                    ESP_LOGI(TAG, "EMERGENCY SEQUENCE Started");
                                    msg_out[2] = 0x03;
                                    uart_write_bytes(UART_NUM_HUB, msg_out, 5);
                                    break;
                                case CMD_GET_SENSORS:
                                    ESP_LOGI(TAG, "Hub Sensor Request");
                                    msg_out[2] = 0x04;
                                    msg_out[3] = (uint8_t)(rand() % 255);
                                    msg_out[4] = (uint8_t)(rand() % 255); 
                                    uart_write_bytes(UART_NUM_HUB, msg_out, 5);
                                    break;
                                default:
                                    break;
                                }
                            }
                        }
                    }
                    break;
                case UART_FIFO_OVF:
                    uart_flush_input(UART_NUM_HUB);
                    xQueueReset(hub_queue);
                    hub_parser_init(&hub_parser);
                    break;
                case UART_BUFFER_FULL:
                    uart_flush_input(UART_NUM_HUB);
                    xQueueReset(hub_queue);
                    hub_parser_init(&hub_parser);
                    break;
                default:
                    break;
            }
        }
    }

    vTaskDelay(10 / portTICK_PERIOD_MS);
}