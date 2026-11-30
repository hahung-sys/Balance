// Firmware hệ thống đo lực cân bằng cho STM32 Nucleo F103RB (STM32duino).
// Chuyển từ arduino/arduino.ino (ESP32); bỏ WiFi, mDNS, Bluetooth.

#include <Arduino.h>
#include <IWatchdog.h>
#include "HX711.h"

#define WDT_TIMEOUT_US      10000000UL  // IWDG 10 s (IWatchdog dùng micro giây)
#define SIMULATE            true
#define UPDATE_MS           200
#define NO_LOAD_THRESHOLD   0.5f
#define HX_POWERUP_MS       1000

const float DECK_W_CM = 45.5f;
const float DECK_H_CM = 45.5f;

const float HALF_W = DECK_W_CM / 2.0f;
const float HALF_H = DECK_H_CM / 2.0f;

// ============================ SƠ ĐỒ ĐI DÂY ============================
//  Tất cả chân nằm trên header Arduino (CN5, CN9) của Nucleo F103RB.
//
//  Cảm biến | Vị trí góc  | HX711 DT (DOUT) | HX711 SCK
//  ---------+-------------+-----------------+-----------------
//   HX711 1 | trên - trái | PB10  (D6, CN9) | PB5  (D4,  CN9)
//   HX711 2 | trên - phải | PA8   (D7, CN9) | PC7  (D9,  CN5)
//   HX711 3 | dưới - trái | PB6   (D10,CN5) | PA7  (D11, CN5)
//   HX711 4 | dưới - phải | PB8   (D15,CN5) | PB9  (D14,CN5)
//
//  Nguồn: GND của cả 4 HX711 nối chung với GND của Nucleo.
//         Nên cấp VCC HX711 = 3V3 để mức logic hai bên khớp nhau.
//         Cả 4 chân DT đều chịu được 5V (FT), phòng khi HX711 dùng VCC = 5V.
//
//  Các chân đã tránh:
//   PA2, PA3          USART2 = UART của ST-Link (Serial USB 115200)
//   PA13, PA14, PB3   SWDIO, SWCLK, SWO (nạp / debug)
//   PA15, PB4         JTDI, NJTRST
//   PA5, PC13         LED LD2, nút USER
//   PC14, PC15        thạch anh LSE;  PD0, PD1: HSE;  PB2: BOOT1
//   PA9, PA10         USART1, để dành (vd. module Bluetooth/WiFi UART sau này)
// =====================================================================
const uint32_t HX_DT1 = PB10;
const uint32_t HX_SCK1 = PB5;

const uint32_t HX_DT2 = PA8;
const uint32_t HX_SCK2 = PC7;

const uint32_t HX_DT3 = PB6;
const uint32_t HX_SCK3 = PA7;

const uint32_t HX_DT4 = PB8;
const uint32_t HX_SCK4 = PB9;

HX711 hx1, hx2, hx3, hx4;

float scaleFactor[4] = {
    46720.0 / 9.81,
    47800.0 / 9.81,
    46740.0 / 9.81,
    46700.0 / 9.81
};

unsigned long lastUpdate = 0;
char jsonBuffer[200];

void safeInit(HX711 &hx, uint32_t dt, uint32_t sck, float factor) {
    hx.begin(dt, sck);
    hx.set_scale(factor);

    unsigned long t = millis();
    while (!hx.is_ready() && millis() - t < 200) {
        delay(10);
    }

    if (hx.is_ready()) hx.tare();

    // tare() lấy 10 mẫu (~1 s ở 10 SPS): nạp lại IWDG sau mỗi cảm biến.
    IWatchdog.reload();
}

float readForce(HX711 &h) {
    if (!h.is_ready()) return 0.0f;
    float val = h.get_units(1);
    return (val < 0) ? 0.0f : val;
}

static void computeCOP(float F1, float F2, float F3, float F4, float Ftot, float &outX, float &outY) {
    if (Ftot <= 0) { outX = 0; outY = 0; return; }

    float Right = F2 + F4;
    float Left  = F1 + F3;
    float Top   = F1 + F2;
    float Bot   = F3 + F4;

    outX = ((Right - Left) / Ftot) * HALF_W;
    outY = ((Top - Bot) / Ftot) * HALF_H;
}

void setup() {
    // Trên Nucleo F103RB, Serial = USART2 (PA2/PA3) đi qua cổng COM ảo của ST-Link.
    Serial.begin(115200);
    Serial.println("\n--- BALANCE SYSTEM STARTING ---");

    // IWDG chạy bằng dao động LSI (30-60 kHz trên F103), nên 10 s là danh định,
    // thực tế khoảng 6.7-13.3 s. Đã bật thì không tắt được cho tới khi reset.
    IWatchdog.begin(WDT_TIMEOUT_US);

    if (!SIMULATE) {
        // HX711 cần ~400 ms ổn định sau khi có nguồn. Bản ESP32 có thời gian chờ
        // WiFi che mất việc này; ở đây phải chờ, nếu không safeInit() (200 ms)
        // có thể bỏ qua tare của cảm biến đầu tiên.
        delay(HX_POWERUP_MS);

        safeInit(hx1, HX_DT1, HX_SCK1, scaleFactor[0]);
        safeInit(hx2, HX_DT2, HX_SCK2, scaleFactor[1]);
        safeInit(hx3, HX_DT3, HX_SCK3, scaleFactor[2]);
        safeInit(hx4, HX_DT4, HX_SCK4, scaleFactor[3]);
    }
    Serial.println("--- SYSTEM READY ---");
}

void loop() {
    IWatchdog.reload();

    unsigned long now = millis();
    if (now - lastUpdate < UPDATE_MS) return;
    lastUpdate = now;

    float F1, F2, F3, F4;

    if (SIMULATE) {
        F1 = random(10, 100);
        F2 = random(10, 100);
        F3 = random(10, 100);
        F4 = random(10, 100);
    } else {
        F1 = readForce(hx1);
        F2 = readForce(hx2);
        F3 = readForce(hx3);
        F4 = readForce(hx4);
    }

    float Ftot = F1 + F2 + F3 + F4;
    bool noLoad = (Ftot < NO_LOAD_THRESHOLD);

    float X_cm = 0, Y_cm = 0;
    if (!noLoad) {
        computeCOP(F1, F2, F3, F4, Ftot, X_cm, Y_cm);
    }

    snprintf(jsonBuffer, sizeof(jsonBuffer),
             "{\"ts\":%lu,\"f1\":%.2f,\"f2\":%.2f,\"f3\":%.2f,\"f4\":%.2f,\"sum\":%.2f,\"x\":%.2f,\"y\":%.2f}",
             now, F1, F2, F3, F4, Ftot, X_cm, Y_cm);

    Serial.println(jsonBuffer);
}
