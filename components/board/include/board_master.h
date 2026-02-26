#pragma once

#include "driver/gpio.h"
#include "driver/uart.h"

#define BOARD_NAME "Master ESP"

// === RS-485 Hub Communications ===
#define UART_NUM_HUB           UART_NUM_1
#define UART_TXD_HUB           GPIO_NUM_43 // These pins are currently placeholders
#define UART_RXD_HUB           GPIO_NUM_44
#define UART_RTS_HUB           GPIO_NUM_1
#define UART_BAUD_HUB          115200
#define HUB_RX_BUF_SIZE        1024
#define HUB_TX_BUF_SIZE        1024
#define HUB_UART_TASK_PRIO     13
#define HUB_UART_TASK_STACK    4096

// === Master to Slave UART Communications ===
#define UART_NUM_LOCAL           UART_NUM_2
#define UART_TXD_LOCAL           GPIO_NUM_43 // These pins are currently placeholders
#define UART_RXD_LOCAL           GPIO_NUM_44
#define UART_BAUD_LOCAL          115200
#define LOCAL_RX_BUF_SIZE        1024
#define LOCAL_TX_BUF_SIZE        1024
#define LOCAL_UART_TASK_PRIO     12
#define LOCAL_UART_TASK_STACK    4096

// === Other board specific pins for everyone else ===