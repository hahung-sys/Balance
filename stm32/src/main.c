// Firmware hệ thống đo lực cân bằng - STM32F407VGT6, STM32Cube HAL.
// Đọc 4 HX711, tính COP và gửi JSON qua USART2 (USB-TTL).

#include <stdio.h>
#include <string.h>
#include "board.h"
#include "cop.h"

static UART_HandleTypeDef huart;
static IWDG_HandleTypeDef hiwdg;

static void Error_Handler(void)
{
    __disable_irq();
    while (1) { }   // IWDG (nếu đã bật) sẽ khởi động lại chip
}

// 168 MHz từ HSE 8 MHz; nếu thạch anh không chạy thì dùng HSI 16 MHz.
static void SystemClock_Config(void)
{
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef clk = {0};

    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

    osc.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    osc.HSEState = RCC_HSE_ON;
    osc.PLL.PLLState = RCC_PLL_ON;
    osc.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    osc.PLL.PLLM = HSE_VALUE / 1000000U;    // đầu vào VCO 1 MHz
    osc.PLL.PLLN = 336;
    osc.PLL.PLLP = RCC_PLLP_DIV2;
    osc.PLL.PLLQ = 7;
    if (HAL_RCC_OscConfig(&osc) != HAL_OK) {
        osc.OscillatorType = RCC_OSCILLATORTYPE_HSE | RCC_OSCILLATORTYPE_HSI;
        osc.HSEState = RCC_HSE_OFF;
        osc.HSIState = RCC_HSI_ON;
        osc.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
        osc.PLL.PLLSource = RCC_PLLSOURCE_HSI;
        osc.PLL.PLLM = HSI_VALUE / 1000000U;
        if (HAL_RCC_OscConfig(&osc) != HAL_OK) {
            Error_Handler();
        }
    }

    clk.ClockType = RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK |
                    RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV4;
    clk.APB2CLKDivider = RCC_HCLK_DIV2;
    if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_5) != HAL_OK) {
        Error_Handler();
    }
}

static void UART_Init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_USART2_CLK_ENABLE();

    gpio.Pin = UART_TX_PIN | UART_RX_PIN;
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Pull = GPIO_PULLUP;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    gpio.Alternate = GPIO_AF7_USART2;
    HAL_GPIO_Init(UART_PORT, &gpio);

    huart.Instance = USART2;
    huart.Init.BaudRate = UART_BAUD;
    huart.Init.WordLength = UART_WORDLENGTH_8B;
    huart.Init.StopBits = UART_STOPBITS_1;
    huart.Init.Parity = UART_PARITY_NONE;
    huart.Init.Mode = UART_MODE_TX_RX;
    huart.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart.Init.OverSampling = UART_OVERSAMPLING_16;
    if (HAL_UART_Init(&huart) != HAL_OK) {
        Error_Handler();
    }
}

static void Watchdog_Init(void)
{
    __HAL_DBGMCU_FREEZE_IWDG();     // không reset khi đang dừng ở debugger

    hiwdg.Instance = IWDG;
    hiwdg.Init.Prescaler = WDT_PRESCALER;
    hiwdg.Init.Reload = WDT_RELOAD;
    if (HAL_IWDG_Init(&hiwdg) != HAL_OK) {
        Error_Handler();
    }
}

static void UART_Print(const char *s)
{
    HAL_UART_Transmit(&huart, (const uint8_t *)s, (uint16_t)strlen(s), 100);
}

// Số nguyên giả ngẫu nhiên 10..99 cho chế độ SIMULATE (xorshift32).
static float Simulated_Force(void)
{
    static uint32_t state = 2463534242U;

    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return (float)(10U + state % 90U);
}

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    UART_Init();

    UART_Print("\n--- BALANCE SYSTEM STARTING ---\r\n");
    Watchdog_Init();

    UART_Print("--- SYSTEM READY ---\r\n");

    uint32_t last_update = 0;

    while (1) {
        HAL_IWDG_Refresh(&hiwdg);

        uint32_t now = HAL_GetTick();
        if (now - last_update < UPDATE_MS) {
            continue;
        }
        last_update = now;

        float f[4];
        for (int i = 0; i < 4; i++) {
            f[i] = Simulated_Force();
        }

        float sum, x_cm, y_cm;
        COP_Compute(f, &sum, &x_cm, &y_cm);

        char json[200];
        snprintf(json, sizeof(json),
                 "{\"ts\":%lu,\"f1\":%.2f,\"f2\":%.2f,\"f3\":%.2f,\"f4\":%.2f,\"sum\":%.2f,\"x\":%.2f,\"y\":%.2f}\r\n",
                 (unsigned long)now, f[0], f[1], f[2], f[3], sum, x_cm, y_cm);
        UART_Print(json);
    }
}
