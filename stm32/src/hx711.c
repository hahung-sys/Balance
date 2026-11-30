#include "hx711.h"
#include "dwt_delay.h"

#define SCK_HALF_PERIOD_US  1U      // datasheet: SCK cao 0.2-50 us, thấp >= 0.2 us
#define POWER_DOWN_US       100U    // SCK cao > 60 us: chip vào power-down

static void sck_write(const HX711_t *hx, GPIO_PinState state)
{
    HAL_GPIO_WritePin(hx->sck_port, hx->sck_pin, state);
}

void HX711_Init(HX711_t *hx)
{
    GPIO_InitTypeDef gpio = {0};

    sck_write(hx, GPIO_PIN_RESET);
    gpio.Pin = hx->sck_pin;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(hx->sck_port, &gpio);

    // Pull-up: hở dây DT thì đọc mức cao, tức là "chưa sẵn sàng".
    gpio.Pin = hx->dt_pin;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(hx->dt_port, &gpio);

    // Reset HX711: MCU có thể vừa bị watchdog reset giữa lúc đang đọc.
    sck_write(hx, GPIO_PIN_SET);
    DWT_Delay_us(POWER_DOWN_US);
    sck_write(hx, GPIO_PIN_RESET);

    hx->offset = 0;
}

bool HX711_IsReady(const HX711_t *hx)
{
    return HAL_GPIO_ReadPin(hx->dt_port, hx->dt_pin) == GPIO_PIN_RESET;
}

HAL_StatusTypeDef HX711_WaitReady(const HX711_t *hx, uint32_t timeout_ms)
{
    uint32_t start = HAL_GetTick();

    while (!HX711_IsReady(hx)) {
        if (HAL_GetTick() - start >= timeout_ms) {
            return HAL_TIMEOUT;
        }
    }
    return HAL_OK;
}

HAL_StatusTypeDef HX711_Read(const HX711_t *hx, int32_t *raw, uint32_t timeout_ms)
{
    if (HX711_WaitReady(hx, timeout_ms) != HAL_OK) {
        return HAL_TIMEOUT;
    }

    uint32_t value = 0;

    // Ngắt chen vào lúc SCK cao quá 60 us sẽ đưa HX711 vào power-down.
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    for (int i = 0; i < 24; i++) {
        sck_write(hx, GPIO_PIN_SET);
        DWT_Delay_us(SCK_HALF_PERIOD_US);
        value <<= 1;
        if (HAL_GPIO_ReadPin(hx->dt_port, hx->dt_pin) == GPIO_PIN_SET) {
            value |= 1U;
        }
        sck_write(hx, GPIO_PIN_RESET);
        DWT_Delay_us(SCK_HALF_PERIOD_US);
    }

    // Xung thứ 25: lần chuyển đổi sau dùng kênh A, gain 128.
    sck_write(hx, GPIO_PIN_SET);
    DWT_Delay_us(SCK_HALF_PERIOD_US);
    sck_write(hx, GPIO_PIN_RESET);
    DWT_Delay_us(SCK_HALF_PERIOD_US);

    __set_PRIMASK(primask);

    // Mở rộng dấu từ 24 bit lên 32 bit.
    if (value & 0x800000U) {
        value |= 0xFF000000U;
    }
    *raw = (int32_t)value;
    return HAL_OK;
}

HAL_StatusTypeDef HX711_Tare(HX711_t *hx, uint32_t samples, uint32_t timeout_ms)
{
    int64_t total = 0;

    if (samples == 0U) {
        return HAL_ERROR;
    }
    for (uint32_t i = 0; i < samples; i++) {
        int32_t raw;
        if (HX711_Read(hx, &raw, timeout_ms) != HAL_OK) {
            return HAL_TIMEOUT;
        }
        total += raw;
    }
    hx->offset = (int32_t)(total / (int64_t)samples);
    return HAL_OK;
}

float HX711_ToForce(const HX711_t *hx, int32_t raw)
{
    return (float)(raw - hx->offset) / hx->scale;
}
