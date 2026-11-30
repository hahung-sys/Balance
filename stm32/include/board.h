// Chân và hằng số của mạch. Chi tiết đi dây: docs/hardware.md
#ifndef BOARD_H
#define BOARD_H

#include <stdbool.h>
#include "stm32f4xx_hal.h"

#define SIMULATE            true
#define UPDATE_MS           200U
#define NO_LOAD_THRESHOLD   0.5f
#define DECK_W_CM           45.5f
#define DECK_H_CM           45.5f

#define UART_BAUD           115200U

// IWDG: LSI danh định 32 kHz / 256 -> 1250 nhịp = 10 s.
// LSI của F407 là 17-47 kHz (DS8626) nên thực tế khoảng 6.8-18.8 s.
#define WDT_PRESCALER       IWDG_PRESCALER_256
#define WDT_RELOAD          1249U

// UART gửi JSON: USART2, nối USB-TTL 3.3 V
#define UART_PORT           GPIOA
#define UART_TX_PIN         GPIO_PIN_2      // PA2 -> RXD của USB-TTL
#define UART_RX_PIN         GPIO_PIN_3      // PA3 <- TXD của USB-TTL (dự phòng)

#endif
