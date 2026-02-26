#include <stdio.h>
#include "uart_comms.h"
#include "esp_system.h"
#include "packet.h"
#include "driver/uart.h"
#include "hal/uart_ll.h"
#include <string.h>
#include "esp_mac.h"
#include "esp_log.h"
#include "board.h"

QueueHandle_t local_uart_queue;
uparser_t local_parser;

// The scratch is large enough to read the whole rx buffer
static uint8_t rx_scratch[LOCAL_RX_BUF_SIZE];
TaskHandle_t uart_task_handle;

static const char *TAG = "comms";

esp_err_t local_node_comms_init() {
    //COMMS Line between ESPs
    const uart_config_t uart_config = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    // Configure a UART interrupt threshold and timeout
    uart_intr_config_t uart_intr = {
        .intr_enable_mask = UART_INTR_RXFIFO_FULL | UART_INTR_RXFIFO_TOUT | UART_INTR_RXFIFO_OVF,
        .rxfifo_full_thresh = 64,
        .rx_timeout_thresh = 3,
        .txfifo_empty_intr_thresh = 10
    };

    local_uart_queue = xQueueCreate(20, sizeof(uart_event_t));

    // Install driver and configure pins
    ESP_ERROR_CHECK(uart_driver_install(UART_NUM_LOCAL, LOCAL_RX_BUF_SIZE, LOCAL_TX_BUF_SIZE, 20, &local_uart_queue, 0));
    ESP_ERROR_CHECK(uart_param_config(UART_NUM_LOCAL, &uart_config));
    ESP_ERROR_CHECK(uart_set_pin(UART_NUM_LOCAL, UART_TXD_LOCAL, UART_RXD_LOCAL, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));

    ESP_ERROR_CHECK(uart_intr_config(UART_NUM_LOCAL, &uart_intr));

    // Enable UART RX FIFO full threshold and timeout interrupts
    ESP_ERROR_CHECK(uart_enable_rx_intr(UART_NUM_LOCAL));

    // Enable pattern detection to match the start byte
    uart_enable_pattern_det_baud_intr(UART_NUM_LOCAL, UPKT_SOF, 1, 9, 0, 0);
    uart_pattern_queue_reset(UART_NUM_LOCAL, 8);

    uparser_init(&local_parser);

    xTaskCreate(local_uart_rx_task, "uart_evt", LOCAL_UART_TASK_STACK, NULL, LOCAL_UART_TASK_PRIO, &uart_task_handle);
    ESP_LOGI(TAG, "Local UART interface initialization @ 115200 baud");

    return ESP_OK;
}

esp_err_t uart_send_packet(uint8_t type, uint8_t *payload, size_t len) {
    upacket_t pkt;
    uint8_t buf[UPKT_MAX_PACKET_SIZE];

    if (len > UPKT_MAX_PAYLOAD) {
        ESP_LOGE(TAG, "Max payload size exceeded: %u > %u", len, UPKT_MAX_PAYLOAD);
        return ESP_ERR_INVALID_ARG;
    }

    // Build packet
    pkt.type = type;
    pkt.len = len;
    if (payload) {
        memcpy(pkt.data, payload, len);
    }

    // Encode into `buf`
    size_t packet_len;
    ESP_ERROR_CHECK(upacket_encode(&pkt, &buf[0], sizeof(buf), &packet_len));

    // Write to UART
    int written = uart_write_bytes(UART_NUM_LOCAL, (void*)&buf, packet_len);

    if (written < 0) {
        ESP_LOGE(TAG, "uart_write_bytes failed");
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "TX type=0x%02X len=%u packet_len=%zu", pkt.type, pkt.len, packet_len);

    return ESP_OK;
}

void local_uart_rx_task(void *arg) {
    uart_event_t event;
    upacket_t decoded_pkt;

    for (;;) {
        if (xQueueReceive(local_uart_queue, (void*)&event, (TickType_t)portMAX_DELAY)) {
            switch (event.type) {
                case UART_DATA:
                    ESP_LOGD(TAG, "Received UART Data");
                    int bytes_read = uart_read_bytes(UART_NUM_LOCAL, rx_scratch, event.size, portMAX_DELAY);
                    if (bytes_read == 0) break;

                    for (int i = 0; i < bytes_read; i++) {
                        if (uparser_take(&local_parser, rx_scratch[i], &decoded_pkt)) {
                            ESP_LOGD(TAG, "(Recv): ");
                            
                        }
                    }
                    break;

                case UART_PATTERN_DET:
                    ESP_LOGD(TAG, "UART Start position detected");
                    uart_get_buffered_data_len(UART_NUM_LOCAL, (size_t*)&event.size);
                    // int _pos = uart_pattern_pop_pos(UART_NUM_LOCAL);
                    
                    if (event.size > 0) {
                        int bytes_read = uart_read_bytes(UART_NUM_LOCAL, rx_scratch, event.size, portMAX_DELAY);
                        for (int i = 0; i < bytes_read; i++) {
                            if (uparser_take(&local_parser, rx_scratch[i], &decoded_pkt)) {
                                ESP_LOGD(TAG, "(Recv): ");
                            }
                        }
                    }
                    break;

                case UART_FIFO_OVF:
                    uart_flush_input(UART_NUM_LOCAL);
                    xQueueReset(local_uart_queue);
                    uparser_init(&local_parser);
                    break;

                case UART_BUFFER_FULL:
                    uart_flush_input(UART_NUM_LOCAL);
                    xQueueReset(local_uart_queue);
                    uparser_init(&local_parser);
                    break;

                default:
                    break;
            }
        }
    }

    vTaskDelay(10 / portTICK_PERIOD_MS);
}
