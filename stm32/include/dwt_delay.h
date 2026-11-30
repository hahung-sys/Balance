#ifndef DWT_DELAY_H
#define DWT_DELAY_H

#include <stdint.h>

// Bật bộ đếm chu kỳ DWT. Gọi một lần sau khi cấu hình clock.
void DWT_Delay_Init(void);

// Chờ bận, dùng được cả khi ngắt đang tắt.
void DWT_Delay_us(uint32_t us);

#endif
