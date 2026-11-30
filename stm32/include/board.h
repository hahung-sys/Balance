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

// HX711: dãy PE7-PE14
#define HX_PORT             GPIOE
#define HX1_DT_PIN          GPIO_PIN_7      // F1 trên - trái
#define HX1_SCK_PIN         GPIO_PIN_8
#define HX2_DT_PIN          GPIO_PIN_9      // F2 trên - phải
#define HX2_SCK_PIN         GPIO_PIN_10
#define HX3_DT_PIN          GPIO_PIN_11     // F3 dưới - trái
#define HX3_SCK_PIN         GPIO_PIN_12
#define HX4_DT_PIN          GPIO_PIN_13     // F4 dưới - phải
#define HX4_SCK_PIN         GPIO_PIN_14

// scaleFactor của từng kênh
#define HX1_SCALE           (46720.0f / 9.81f)
#define HX2_SCALE           (47800.0f / 9.81f)
#define HX3_SCALE           (46740.0f / 9.81f)
#define HX4_SCALE           (46700.0f / 9.81f)

#define HX_POWERUP_MS       1000U   // HX711 cần 400 ms ổn định (datasheet)
#define HX_READY_MS         200U    // chờ một mẫu tối đa (chu kỳ 100 ms ở 10 Hz)
#define HX_TARE_SAMPLES     10U
#define HX_STALE_MS         1000U   // quá lâu không có mẫu mới thì lực = 0

#endif
