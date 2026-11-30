# Firmware STM32F407 – Hệ thống đo lực cân bằng

> Số chân và giá trị lấy từ [`include/board.h`](include/board.h), [`src/`](src) và [`platformio.ini`](platformio.ini).
> Điều chưa kiểm chứng được ghi **"chưa xác nhận"**.
>
> **Trạng thái:** đã build thành công; driver HX711 và công thức COP đã thử trên máy tính với HX711 mô phỏng.
> Nạp, đấu dây và đo trên phần cứng thật: **chưa xác nhận**.

## 1. Giới thiệu

Firmware đọc 4 loadcell qua 4 HX711, tính tổng lực và tâm áp lực (COP), rồi gửi JSON qua UART mỗi 200 ms.

| Mục | Giá trị |
|---|---|
| Chip | STM32F407VGT6, mạch tự thiết kế |
| Board PlatformIO | `disco_f407vg` |
| Platform / framework | `ststm32@20.1.0` / `stm32cube` (HAL) |
| Clock | 168 MHz từ HSE 8 MHz; HSE không chạy thì dùng HSI 16 MHz |
| HX711 | Driver tự viết, GPIO bit-bang, kênh A gain 128, 10 Hz |
| UART | USART2, 115200 8N1 |
| Watchdog | IWDG 10 s danh định; LSI 17–47 kHz nên thực tế khoảng 6,8–18,8 s |

| File | Nội dung |
|---|---|
| `include/board.h` | Chân và hằng số |
| `src/hx711.c`, `include/hx711.h` | Driver HX711 |
| `src/dwt_delay.c`, `include/dwt_delay.h` | Delay micro giây bằng DWT |
| `src/cop.c`, `include/cop.h` | Công thức COP |
| `src/main.c` | Clock, UART, IWDG, vòng lặp |
| `src/stm32f4xx_it.c`, `include/stm32f4xx_hal_conf.h` | Ngắt và cấu hình HAL |

## 2. Bảng chân

| Loadcell | Vị trí góc | HX711 DT | HX711 SCK |
|---|---|---|---|
| F1 | trên – trái | **PE7** | **PE8** |
| F2 | trên – phải | **PE9** | **PE10** |
| F3 | dưới – trái | **PE11** | **PE12** |
| F4 | dưới – phải | **PE13** | **PE14** |

| UART | Chân STM32 | USB-TTL |
|---|---|---|
| TX | **PA2** (USART2_TX) | RXD |
| RX (dự phòng) | **PA3** (USART2_RX) | TXD |
| GND | GND | GND |

Chân IC, linh kiện, sơ đồ khối và các mục mạch còn thiếu: xem [docs/hardware.md](../docs/hardware.md).

## 3. Sơ đồ đấu dây

> ⚠️ **HX711 (DVDD) và USB-TTL phải dùng mức 3,3 V. KHÔNG dùng 5 V.**

```text
 STM32F407VGT6                     4 x HX711
 +-----------+
 |     3,3 V |-------------------> DVDD (cả 4 IC)
 |       GND |-------------------> GND  (cả 4 IC, nối chung)
 |           |
 |  PE7      |<------------------- DT   \  HX711 #1 -> F1 (trên - trái)
 |  PE8      |-------------------> SCK  /
 |           |
 |  PE9      |<------------------- DT   \  HX711 #2 -> F2 (trên - phải)
 |  PE10     |-------------------> SCK  /
 |           |
 |  PE11     |<------------------- DT   \  HX711 #3 -> F3 (dưới - trái)
 |  PE12     |-------------------> SCK  /
 |           |
 |  PE13     |<------------------- DT   \  HX711 #4 -> F4 (dưới - phải)
 |  PE14     |-------------------> SCK  /
 |           |
 |           |                     USB-TTL 3,3 V
 |  PA2 (TX) |-------------------> RXD
 |  PA3 (RX) |<------------------- TXD  (dự phòng)
 |       GND |-------------------- GND
 +-----------+
```

- Chân RATE của HX711 nối GND (10 Hz). Cách cấp AVDD và mạch lọc INA+/INA-: xem [docs/hardware.md](../docs/hardware.md).
- **Màu dây loadcell khác nhau tùy hãng**, xem datasheet của loadcell đang dùng.

## 4. Build và nạp

Chạy trong thư mục `stm32`:

```powershell
pio run
```

Nạp qua ST-Link, nối header SWD của mạch (3,3 V, SWCLK = PA14, SWDIO = PA13, GND):

```powershell
pio run -t upload
```

Xem dữ liệu (cổng COM của USB-TTL):

```powershell
pio device monitor
```

- Mạch không có ST-Link sẵn, cần ST-Link ngoài. Lệnh nạp **chưa xác nhận** trên mạch thật.
- Trên kit Discovery, ST-Link có sẵn dùng để nạp, nhưng **vẫn cần USB-TTL**: chân VCP của ST-Link không nối với
  USART của STM32F407 (UM1472).
- **Đóng monitor trước khi kết nối app**, vì chỉ một chương trình mở được cổng COM.
- Dùng thạch anh khác 8 MHz thì sửa `HSE_VALUE` trong `platformio.ini` (số MHz nguyên).

## 5. Chế độ SIMULATE

Trong `include/board.h`:

```c
#define SIMULATE            true
```

| Giá trị | Hành vi |
|---|---|
| `true` (mặc định) | F1–F4 là số nguyên giả ngẫu nhiên 10–99, không dùng HX711 |
| `false` | Khởi tạo HX711, chờ 1 s, tare từng kênh, rồi đọc lực thật |

Đổi giá trị xong phải build và nạp lại. Thứ tự thử:

1. `SIMULATE true`, chưa nối HX711: nạp, mở monitor, kiểm tra có JSON. Số nhảy ngẫu nhiên là **bình thường**.
2. Kết nối BalanceApp (mục 7).
3. Ngắt nguồn, nối HX711 và loadcell, kiểm tra lại 3,3 V.
4. Đặt `SIMULATE false`. **Để bàn cân trống** rồi nạp, vì tare chạy lúc khởi động.
5. Ấn từng góc: F1, F2, F3, F4 phải tăng đúng góc.
6. Kiểm tra hiệu chuẩn (mục 8).

## 6. Dữ liệu

UART **115200** baud, mỗi **200 ms** một dòng, kết thúc bằng `\r\n`:

```text
{"ts":%lu,"f1":%.2f,"f2":%.2f,"f3":%.2f,"f4":%.2f,"sum":%.2f,"x":%.2f,"y":%.2f}
```

| Trường | Ý nghĩa | Đơn vị |
|---|---|---|
| `ts` | `HAL_GetTick()` từ lúc khởi động | ms |
| `f1`–`f4` | Lực từng góc, giá trị âm bị đưa về 0 | Newton, **chưa xác nhận** (mục 8) |
| `sum` | F1 + F2 + F3 + F4 | như trên |
| `x` | COP ngang, dương = phải | cm |
| `y` | COP dọc, dương = trên | cm |

Các dòng không phải JSON lúc khởi động: `--- BALANCE SYSTEM STARTING ---`, `--- SYSTEM READY ---`, và
`HX711 #n: tare failed` nếu tare lỗi.

**Công thức COP** (deck 45,5 × 45,5 cm, `HALF_W = HALF_H = 22,75` cm):

```text
X = ((F2 + F4) - (F1 + F3)) / sum * HALF_W
Y = ((F1 + F2) - (F3 + F4)) / sum * HALF_H
```

**Ngưỡng không tải:** `sum < 0.5` thì `x = y = 0`.

**Khi HX711 chưa có mẫu mới** (10 Hz): kênh đó giữ giá trị lần trước. Quá **1 s** không có mẫu mới thì lực về 0.

**Khi đọc một mẫu:** chờ DT xuống thấp có timeout, tắt ngắt trong lúc phát 25 xung SCK (SCK cao quá khoảng 60 µs
sẽ đưa HX711 vào power-down), rồi khôi phục trạng thái ngắt trước đó.

## 7. Kết nối với BalanceApp

Firmware không có WiFi/Bluetooth; dữ liệu đi qua USB-TTL.

1. Cắm USB-TTL, đóng mọi chương trình đang mở cổng COM.
2. Tìm số COM: `Win + X` → **Device Manager** → **Ports (COM & LPT)**. Tên cổng tùy chip USB-TTL (**chưa xác nhận**);
   không chắc thì rút ra cắm lại, xem mục nào mất rồi hiện lại.
3. Trong app: **Kênh Kết Nối** → **Serial (COM)**.
4. Bấm nút bánh răng, làm mới danh sách, chọn đúng cổng COM rồi bấm **Nối COM**.

Kết nối app với mạch thật: **chưa xác nhận**.

## 8. Hiệu chuẩn

Hệ số đang **hardcode** trong `include/board.h`:

| Loadcell | Trong code | Giá trị (xấp xỉ) |
|---|---|---|
| F1 | `46720.0f / 9.81f` | 4762.49 |
| F2 | `47800.0f / 9.81f` | 4872.58 |
| F3 | `46740.0f / 9.81f` | 4764.53 |
| F4 | `46700.0f / 9.81f` | 4760.45 |

- Phép chia cho 9.81 gợi ý đơn vị là Newton, nhưng code không ghi: **chưa xác nhận**.
- Các giá trị này có đúng với loadcell và nguồn AVDD của mạch hay không: **chưa xác nhận**.

Kiểm tra bằng vật có khối lượng biết trước (`SIMULATE false`):

1. Để bàn trống, nhấn RESET để tare, kiểm tra `sum` gần 0 (lực âm bị đưa về 0 nên đọc 0 chưa chắc là chuẩn).
2. Đặt vật khối lượng `m` (kg) giữa bàn. Nếu đơn vị là Newton: `sum ≈ m × 9.81`.
3. Để chỉnh từng góc, đặt tải lên **riêng từng loadcell**, nên làm trước khi lắp mặt bàn.
4. Tính hệ số mới, sửa `board.h`, build và nạp lại:

   ```text
   hệ_số_mới = hệ_số_cũ × (lực_đọc_được / lực_thực)      với lực_thực = m × 9.81
   ```

> **Chưa có chức năng lưu hệ số vào Flash.** Tare cũng không được lưu, chạy lại mỗi lần khởi động.

## 9. Xử lý sự cố

| Hiện tượng | Nguyên nhân có thể | Cách kiểm tra |
|---|---|---|
| Không thấy cổng COM | USB-TTL thiếu driver hoặc cáp lỗi | Device Manager; đổi cáp, cài driver của chip USB-TTL |
| Có COM nhưng không mở được | Chương trình khác đang giữ cổng | Đóng `pio device monitor`, app khác |
| Không có dữ liệu | Đảo TX/RX, thiếu GND chung, chưa nạp firmware | PA2 phải nối RXD; nhấn RESET, tìm dòng `STARTING` |
| Ký tự lạ | Sai baudrate, hoặc `HSE_VALUE` khác thạch anh thật | Đặt 115200; kiểm tra thạch anh 8 MHz |
| Không nạp được | Sai dây SWD, chip chưa có nguồn, BOOT0 không ở mức thấp | Kiểm tra 4 dây SWD, 3,3 V, tụ VCAP, BOOT0 |
| App không nhận dữ liệu | Sai cổng COM hoặc nhầm kênh TCP | Xem JSON bằng monitor, đóng monitor rồi nối ở kênh Serial (COM) |
| `STARTING` lặp lại | Chip bị reset lặp (nguồn hoặc IWDG) | Đặt `SIMULATE true`: hết lặp thì kiểm tra phần HX711 |
| Số thực trong JSON bị trống | Thiếu cờ `-Wl,-u,_printf_float` | Kiểm tra `build_flags` |
| `HX711 #n: tare failed` | HX711 không trả mẫu trong 200 ms | Đo DVDD/AVDD, RATE, DT/SCK của kênh đó |
| Một góc luôn `0.00` | Không có mẫu mới quá 1 s, hoặc lực âm | Kiểm tra DT/SCK; tín hiệu ngược thì đổi A+ và A- |
| Không tải mà lực vẫn lớn | Có tải lúc khởi động, hoặc tare lỗi | Xem có dòng `tare failed`; để bàn trống rồi RESET |
| Số nhảy loạn | `SIMULATE` là `true`; dây lỏng, nhiễu | Kiểm tra `SIMULATE`, dây, GND, mạch lọc |
| `x`, `y` luôn 0 | `sum` < 0.5 hoặc tải cân đều | Đặt tải lệch về một góc |
| COP sai hướng | Nhầm vị trí loadcell | Ấn từng góc, đối chiếu mục 2 |
