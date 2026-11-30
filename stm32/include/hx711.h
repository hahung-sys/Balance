// Driver HX711 bằng GPIO bit-bang, kênh A gain 128.
// Cần DWT_Delay_Init() và bật clock GPIO trước khi dùng.
#ifndef HX711_H
#define HX711_H

#include <stdbool.h>
#include <stdint.h>
#include "stm32f4xx_hal.h"

typedef struct {
    GPIO_TypeDef *dt_port;
    uint16_t      dt_pin;
    GPIO_TypeDef *sck_port;
    uint16_t      sck_pin;
    float         scale;    // số đếm trên một đơn vị lực
    int32_t       offset;   // số đếm khi không tải (tare)
} HX711_t;

// Cấu hình chân và reset chip. Sau đó cần khoảng 400 ms để ổn định (10 Hz).
void HX711_Init(HX711_t *hx);

bool HX711_IsReady(const HX711_t *hx);

// Chờ DT xuống thấp, tối đa timeout_ms.
HAL_StatusTypeDef HX711_WaitReady(const HX711_t *hx, uint32_t timeout_ms);

// Đọc một mẫu thô 24 bit đã mở rộng dấu. HAL_TIMEOUT nếu chip chưa sẵn sàng.
HAL_StatusTypeDef HX711_Read(const HX711_t *hx, int32_t *raw, uint32_t timeout_ms);

// Đặt offset bằng trung bình `samples` mẫu; timeout_ms áp dụng cho từng mẫu.
// Khi lỗi, offset cũ được giữ nguyên.
HAL_StatusTypeDef HX711_Tare(HX711_t *hx, uint32_t samples, uint32_t timeout_ms);

float HX711_ToForce(const HX711_t *hx, int32_t raw);

#endif
