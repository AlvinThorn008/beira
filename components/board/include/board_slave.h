#pragma once

#include "driver/gpio.h"
#include "driver/uart.h"

#define BOARD_NAME "Slave ESP"

// === Slave to Master UART Communications ===
#define UART_NUM_LOCAL           UART_NUM_2
#define UART_TXD_LOCAL           GPIO_NUM_43 // These pins are currently placeholders
#define UART_RXD_LOCAL           GPIO_NUM_44
#define UART_BAUD_LOCAL          115200
#define LOCAL_RX_BUF_SIZE        1024
#define LOCAL_TX_BUF_SIZE        1024
#define LOCAL_UART_TASK_PRIO     12
#define LOCAL_UART_TASK_STACK    4096

// === Other board specific pins for everyone else ===