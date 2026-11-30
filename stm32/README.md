# Firmware STM32 – Hệ thống đo lực cân bằng

> Số chân và giá trị lấy từ [`src/main.cpp`](src/main.cpp) và [`platformio.ini`](platformio.ini).
> Thông tin từ nguồn khác được ghi rõ nguồn. Điều chưa kiểm chứng được ghi **"chưa xác nhận"**.
>
> **Trạng thái:** đã build thành công. Nạp, đấu dây và đo trên board thật: **chưa xác nhận**.

## 1. Giới thiệu

Firmware đọc 4 loadcell qua 4 module HX711, tính tổng lực và tâm áp lực (COP), rồi gửi
JSON qua Serial USB mỗi 200 ms.

| Mục | Giá trị (`platformio.ini`) |
|---|---|
| Board | `nucleo_f103rb` |
| Platform | `ststm32@20.1.0` |
| Framework | `arduino` (STM32duino) |
| Thư viện | `bogde/HX711@^0.7.5` |
| Cờ build | `-Wl,-u,_printf_float` (để `snprintf` in được `%f`) |

Khác với `arduino/arduino.ino` (ESP32):

| | ESP32 | STM32 |
|---|---|---|
| Kênh gửi dữ liệu | USB Serial, Bluetooth, WiFi TCP | Chỉ Serial qua ST-Link |
| mDNS | Có | Bỏ |
| Watchdog | `esp_task_wdt`, 10 s | IWDG (`IWatchdog`), 10 s danh định, thực tế khoảng 6.7–13.3 s (theo comment trong code) |
| `SIMULATE` mặc định | `false` | `true` |
| Chờ trước khi tare | Không chờ riêng | `HX_POWERUP_MS` = 1000 ms |

## 2. Bảng chân

Tất cả chân nằm trên header Arduino (CN5, CN9) của Nucleo.

| Loadcell | Vị trí góc | HX711 DT | HX711 SCK |
|---|---|---|---|
| F1 | trên – trái | **PB10** (D6, CN9) | **PB5** (D4, CN9) |
| F2 | trên – phải | **PA8** (D7, CN9) | **PC7** (D9, CN5) |
| F3 | dưới – trái | **PB6** (D10, CN5) | **PA7** (D11, CN5) |
| F4 | dưới – phải | **PB8** (D15, CN5) | **PB9** (D14, CN5) |

Chân **không dùng** (theo comment trong `main.cpp`):

| Chân | Lý do |
|---|---|
| PA2, PA3 | USART2 = UART của ST-Link (Serial USB) |
| PA13, PA14, PB3 | SWDIO, SWCLK, SWO (nạp / debug) |
| PA15, PB4 | JTDI, NJTRST |
| PA5, PC13 | LED LD2, nút USER |
| PC14, PC15 | Thạch anh LSE |
| PD0, PD1 | HSE |
| PB2 | BOOT1 |
| PA9, PA10 | USART1, để dành cho mở rộng |

## 3. Sơ đồ đấu dây

> ⚠️ **Cấp nguồn HX711 bằng 3.3 V (chân 3V3). KHÔNG dùng 5 V**, để tránh đưa mức 5 V vào chân STM32.
> Comment trong code ghi 4 chân DT chịu được 5 V, nhưng đó chỉ là dự phòng, đừng dựa vào.

```text
 NUCLEO F103RB                     4 x HX711
 +-----------+
 |       3V3 |----+--------------> VCC  (cả 4 module)
 |       GND |----+--------------> GND  (cả 4 module, nối chung)
 |           |
 |  PB10  D6 |<------------------- DT   \  HX711 #1 -> F1 (trên - trái)
 |  PB5   D4 |-------------------> SCK  /
 |           |
 |  PA8   D7 |<------------------- DT   \  HX711 #2 -> F2 (trên - phải)
 |  PC7   D9 |-------------------> SCK  /
 |           |
 |  PB6  D10 |<------------------- DT   \  HX711 #3 -> F3 (dưới - trái)
 |  PA7  D11 |-------------------> SCK  /
 |           |
 |  PB8  D15 |<------------------- DT   \  HX711 #4 -> F4 (dưới - phải)
 |  PB9  D14 |-------------------> SCK  /
 +-----------+

 Mỗi HX711                         Loadcell tương ứng
 +-----------+
 |        E+ |-------------------- E+   nguồn kích +
 |        E- |-------------------- E-   nguồn kích -
 |        A+ |-------------------- A+   tín hiệu +  (có hãng ghi S+)
 |        A- |-------------------- A-   tín hiệu -  (có hãng ghi S-)
 +-----------+
```

- Dùng **kênh A**: code gọi `begin(dt, sck)` không truyền gain (mặc định của thư viện HX711 là kênh A, gain 128).
- **Màu dây loadcell khác nhau tùy hãng.** Xem datasheet của loadcell đang dùng.
- Phần E+/E−/A+/A− là cách nối thông thường của loadcell 4 dây, không có trong code.
  Loại loadcell và module HX711 đang dùng: **chưa xác nhận**.

## 4. Build và nạp

Chạy trong thư mục `stm32`:

```powershell
cd stm32
```

```powershell
pio run
```

```powershell
pio run -t upload
```

```powershell
pio device monitor
```

- `pio device monitor` dùng `monitor_speed = 115200`.
  **Đóng monitor trước khi kết nối app**, vì chỉ một chương trình mở được cổng COM.
- `platformio.ini` không khai báo `upload_protocol`; định nghĩa board của PlatformIO mặc định là `stlink`.
  Lệnh nạp **chưa xác nhận** trên board thật.

**Đổi board:** sửa `board` (và nên đổi tên `[env:...]` cho khớp):

```ini
[env:ten_board_moi]
board = ten_board_moi
```

Tìm mã board bằng lệnh sau:

```powershell
pio boards nucleo
```

Sau khi đổi board, **phải kiểm tra lại toàn bộ chân** trong `main.cpp`. Sơ đồ ở mục 2 chỉ dành cho
Nucleo F103RB; board khác **chưa xác nhận**.

## 5. Chế độ SIMULATE

Trong `src/main.cpp`:

```cpp
#define SIMULATE            true
```

| Giá trị | Hành vi |
|---|---|
| `true` (mặc định) | F1–F4 là số nguyên ngẫu nhiên 10–99. Không khởi tạo, không đọc HX711 |
| `false` | Chờ 1 s, tare từng HX711, rồi đọc lực thật |

Đổi giá trị xong phải build và nạp lại.

Thứ tự test:

1. `SIMULATE true`, chưa nối loadcell: nạp, mở monitor, kiểm tra có JSON. Số nhảy ngẫu nhiên là **bình thường**.
2. Kết nối BalanceApp (mục 7), kiểm tra app nhận dữ liệu.
3. Rút USB, nối 4 HX711 và loadcell theo mục 3, kiểm tra lại VCC = 3.3 V.
4. Đặt `SIMULATE false`. **Để bàn cân trống** rồi nạp, vì tare chạy lúc khởi động.
5. Ấn từng góc: lần lượt F1, F2, F3, F4 phải tăng đúng góc.
6. Kiểm tra hiệu chuẩn (mục 8).

## 6. Định dạng dữ liệu

Serial **115200** baud, mỗi **200 ms** (`UPDATE_MS`) một dòng, kết thúc bằng `println`:

```text
{"ts":%lu,"f1":%.2f,"f2":%.2f,"f3":%.2f,"f4":%.2f,"sum":%.2f,"x":%.2f,"y":%.2f}
```

| Trường | Ý nghĩa | Đơn vị |
|---|---|---|
| `ts` | `millis()` từ lúc khởi động | ms |
| `f1`–`f4` | Lực từng góc, giá trị âm bị đưa về 0 | Newton, **chưa xác nhận** (xem mục 8) |
| `sum` | F1 + F2 + F3 + F4 | như trên |
| `x` | COP ngang, dương = phải | cm |
| `y` | COP dọc, dương = trên | cm |

Lúc khởi động còn có hai dòng không phải JSON: `--- BALANCE SYSTEM STARTING ---` và `--- SYSTEM READY ---`.

**Công thức COP** (deck 45.5 × 45.5 cm, nên `HALF_W = HALF_H = 22.75` cm):

```text
X = ((F2 + F4) - (F1 + F3)) / sum * HALF_W
Y = ((F1 + F2) - (F3 + F4)) / sum * HALF_H
```

**Ngưỡng không tải:** `sum < 0.5` (`NO_LOAD_THRESHOLD`) thì `x = y = 0`.

Ví dụ tính tay: F1=10, F2=20, F3=30, F4=40 → sum=100, x=4.55, y=−9.10.

Ở `SIMULATE false`, nếu HX711 chưa sẵn sàng khi đọc thì lực của góc đó được gửi là `0.00`.

## 7. Kết nối với BalanceApp

Firmware này không có WiFi/Bluetooth. Trong app, chế độ **Bluetooth** thực chất mở một cổng COM
ở 115200 baud, nên dùng được với ST-Link (theo `SerialSensorService.cs` và `MeasurementView.axaml`).

1. Cắm Nucleo qua USB, đóng mọi chương trình đang mở cổng COM.
2. Tìm số COM: nhấn `Win + X` → **Device Manager** → **Ports (COM & LPT)**. Tìm mục có chữ ST-Link
   (tên thường gặp: `STMicroelectronics STLink Virtual COM Port (COMx)`; tên trên máy bạn **chưa xác nhận**).
   Không chắc thì rút ra cắm lại, xem mục nào mất rồi hiện lại.
3. Trong app: **Kênh Kết Nối** → **Bluetooth**.
4. Bấm nút bánh răng → phần Bluetooth: bấm nút làm mới, chọn đúng cổng COM.
5. Bấm **Nối BT**.

Nút **Tự Động Quét & Kết Nối** cũng dò các cổng COM; nếu tìm thấy, app ghi "Đã tìm thấy ESP32"
dù thiết bị là STM32.

Kết nối app với board thật: **chưa xác nhận**.

## 8. Hiệu chuẩn

`scaleFactor` đang **hardcode** trong `src/main.cpp`:

| Loadcell | Trong code | Giá trị (xấp xỉ) |
|---|---|---|
| F1 | `46720.0 / 9.81` | 4762.49 |
| F2 | `47800.0 / 9.81` | 4872.58 |
| F3 | `46740.0 / 9.81` | 4764.53 |
| F4 | `46700.0 / 9.81` | 4760.45 |

- Cách chia cho 9.81 gợi ý đơn vị là Newton, nhưng code không ghi đơn vị: **chưa xác nhận**.
- Các giá trị được giữ nguyên từ bản ESP32. Có đúng với loadcell đang lắp hay không: **chưa xác nhận**.

**Kiểm tra bằng vật có khối lượng biết trước** (`SIMULATE false`):

1. Để bàn trống, nhấn RESET để tare. Kiểm tra `sum` gần 0.
   (Lực âm bị đưa về 0, nên đọc 0 chưa chắc là tare chuẩn.)
2. Đặt vật khối lượng `m` (kg) giữa bàn, đợi số ổn định. Nếu đơn vị là Newton: `sum ≈ m × 9.81`.
3. Để chỉnh từng góc, đặt tải lên **riêng từng loadcell** (nên làm trước khi lắp mặt bàn,
   vì mặt bàn chia tải sang các góc khác).
4. Tính hệ số mới, sửa `scaleFactor`, build và nạp lại:

   ```text
   hệ_số_mới = hệ_số_cũ × (lực_đọc_được / lực_thực)      với lực_thực = m × 9.81
   ```

5. Lặp lại với ít nhất một khối lượng khác để kiểm tra độ tuyến tính.

> **Chưa có chức năng lưu hệ số vào Flash.** Muốn đổi hệ số phải sửa code và nạp lại.
> Tare cũng không được lưu: thực hiện lại mỗi lần khởi động.

## 9. Xử lý sự cố

| Hiện tượng | Nguyên nhân có thể | Cách kiểm tra |
|---|---|---|
| Không thấy cổng COM | Cáp USB chỉ sạc, thiếu driver ST-Link | Đổi cáp/cổng USB; xem Device Manager có thiết bị lỗi không; cài driver ST-Link của ST |
| Có COM nhưng không mở được | Chương trình khác đang giữ cổng | Đóng `pio device monitor`, app khác |
| App không nhận dữ liệu | Sai cổng COM hoặc chọn nhầm kênh WiFi | Chạy `pio device monitor` xem có JSON; đóng monitor rồi nối lại app ở kênh Bluetooth |
| Monitor ra ký tự lạ | Sai baudrate | Đặt 115200 |
| Không có JSON nào | Chưa nạp được firmware, hoặc treo khi khởi động | Nhấn RESET, tìm dòng `STARTING` và `READY` |
| `STARTING` lặp lại liên tục | Board bị reset lặp; có thể do IWDG, ví dụ HX711 ngừng trả lời giữa lúc tare | Đặt `SIMULATE true`: hết lặp thì kiểm tra dây/nguồn HX711 |
| Số thực trong JSON bị trống | Thiếu cờ `-Wl,-u,_printf_float` | Kiểm tra `build_flags` |
| Một góc luôn `0.00` | HX711 chưa sẵn sàng, hở dây DT/VCC, hoặc lực âm bị đưa về 0 | Đo VCC, kiểm tra DT/SCK theo mục 2; nếu tín hiệu ngược thì đổi A+ và A− |
| Tất cả góc bằng 0 | Mất nguồn/GND chung, hoặc bàn trống | Đo 3V3 và GND; ấn thử từng góc |
| `x`, `y` luôn 0 dù có lực | `sum` < 0.5, hoặc tải cân đều | Xem `f1`–`f4`, đặt tải lệch về một góc |
| Số nhảy loạn | `SIMULATE` đang là `true`; dây lỏng, nhiễu, GND kém | Kiểm tra `SIMULATE`; siết dây, rút ngắn dây loadcell, nối GND chung |
| Không tải mà lực vẫn lớn | Có tải lúc khởi động (tare sai), hoặc HX711 không sẵn sàng nên bị bỏ qua tare | Để bàn trống rồi nhấn RESET |
| COP sai hướng | Nhầm vị trí loadcell | Ấn từng góc, đối chiếu F1–F4 ở mục 2 |

**HX711 không sẵn sàng:** lúc khởi động, code chờ mỗi HX711 tối đa 200 ms; quá thời gian thì **bỏ qua tare**
và không in cảnh báo. Khi chạy, góc đó được gửi là `0.00`. Chân DT phải xuống mức LOW thì HX711 mới
được coi là sẵn sàng (theo thư viện HX711).
