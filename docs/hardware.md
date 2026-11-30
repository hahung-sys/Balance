# Phần cứng – Hệ thống đo lực cân bằng

Cột **Nguồn** trong các bảng:

| Ký hiệu | Nghĩa |
|---|---|
| báo cáo | Có trong báo cáo môn Kỹ thuật Vi xử lý (theo thông tin chủ dự án cung cấp) |
| đề xuất | Thêm khi viết firmware/tài liệu, không có trong báo cáo |
| cần xác nhận | Đang xem lại, phải đối chiếu datasheet trước khi làm mạch |

Số chân LQFP100 lấy từ datasheet STM32F405xx/407xx (DS8626 Rev 12). Số chân HX711 lấy từ datasheet
HX711 của Avia Semiconductor. Phần cứng thật là **mạch tự thiết kế**; kit Discovery chỉ để thử firmware.
Mạch và firmware **chưa được thử trên phần cứng thật**.

## 1. Sơ đồ khối

```mermaid
flowchart LR
    PWR["Nguồn 3,3 V"]

    LC1["Loadcell 1<br/>F1 trên - trái"] --> HX1["HX711 #1"]
    LC2["Loadcell 2<br/>F2 trên - phải"] --> HX2["HX711 #2"]
    LC3["Loadcell 3<br/>F3 dưới - trái"] --> HX3["HX711 #3"]
    LC4["Loadcell 4<br/>F4 dưới - phải"] --> HX4["HX711 #4"]

    HX1 <-->|"DT PE7, SCK PE8"| MCU["STM32F407VGT6"]
    HX2 <-->|"DT PE9, SCK PE10"| MCU
    HX3 <-->|"DT PE11, SCK PE12"| MCU
    HX4 <-->|"DT PE13, SCK PE14"| MCU

    MCU <-->|"USART2 PA2/PA3, 115200"| TTL["USB-TTL 3,3 V"]
    TTL <-->|USB| PC["Máy tính chạy BalanceApp"]

    PWR -.-> MCU
    PWR -.-> HX1
    PWR -.-> HX2
    PWR -.-> HX3
    PWR -.-> HX4
```

## 2. Bảng chân

Báo cáo không có bảng chân; phần chân tín hiệu dưới đây là **đề xuất**, trùng với
`stm32/include/board.h`.

### 2.1. STM32F407VGT6 (LQFP100)

| Chân | Tên | Chức năng | Nối với | Nguồn |
|---|---|---|---|---|
| 38 | PE7 | Vào, pull-up trong | DOUT (12) của HX711 #1 | đề xuất |
| 39 | PE8 | Ra push-pull | PD_SCK (11) của HX711 #1 | đề xuất |
| 40 | PE9 | Vào, pull-up trong | DOUT (12) của HX711 #2 | đề xuất |
| 41 | PE10 | Ra push-pull | PD_SCK (11) của HX711 #2 | đề xuất |
| 42 | PE11 | Vào, pull-up trong | DOUT (12) của HX711 #3 | đề xuất |
| 43 | PE12 | Ra push-pull | PD_SCK (11) của HX711 #3 | đề xuất |
| 44 | PE13 | Vào, pull-up trong | DOUT (12) của HX711 #4 | đề xuất |
| 45 | PE14 | Ra push-pull | PD_SCK (11) của HX711 #4 | đề xuất |
| 25 | PA2 | USART2_TX | RXD của USB-TTL | đề xuất |
| 26 | PA3 | USART2_RX (dự phòng) | TXD của USB-TTL | đề xuất |
| 72 | PA13 | SWDIO | Header SWD | báo cáo |
| 76 | PA14 | SWCLK | Header SWD | báo cáo |
| 12, 13 | PH0, PH1 | OSC_IN, OSC_OUT | Thạch anh 8 MHz | báo cáo |
| 14 | NRST | Reset | 100 nF xuống GND, 10 kΩ lên 3,3 V, nút reset | báo cáo |
| 94 | BOOT0 | Chọn chế độ khởi động | 10 kΩ xuống GND | báo cáo |
| 22 | VDDA | Nguồn analog | 3,3 V qua ferrite bead (hoặc 10 Ω), 100 nF + 1 µF | báo cáo |

Các chân trong báo cáo được ghi theo chức năng; **số chân** là phần tra thêm từ datasheet.
PE7–PE14 chịu được 5 V (FT) theo datasheet, nhưng mạch dùng 3,3 V nên không cần tới.

### 2.2. HX711 (SOP-16, 4 IC giống nhau)

| Chân | Tên | Nối với | Nguồn |
|---|---|---|---|
| 16 | DVDD | 3,3 V chung với STM32 | báo cáo |
| 3 | AVDD | Qua transistor PNP S8550, xem mục 4 | báo cáo, cần xác nhận |
| 7 | INA- | Loadcell A-, qua mạch lọc mục 3.2 | báo cáo |
| 8 | INA+ | Loadcell A+, qua mạch lọc mục 3.2 | báo cáo |
| 15 | RATE | GND (10 Hz) | báo cáo |
| 11 | PD_SCK | Chân SCK của STM32 | đề xuất |
| 12 | DOUT | Chân DT của STM32 | đề xuất |
| 5 | AGND | GND, xem mục 5 | báo cáo |
| 14 | XI | GND (dùng dao động trong) | đề xuất |
| 13 | XO | Để hở | đề xuất |
| 9, 10 | INB-, INB+ | Không dùng; cách nối khi không dùng: chưa xác nhận | đề xuất |
| 1, 2, 4, 6 | VSUP, BASE, VFB, VBG | Tùy cách cấp AVDD, xem mục 4 | cần xác nhận |

## 3. Danh sách linh kiện

### 3.1. STM32

| Linh kiện | Giá trị | Số lượng | Ghi chú | Nguồn |
|---|---|---|---|---|
| Vi điều khiển | STM32F407VGT6 | 1 | LQFP100 | báo cáo |
| Tụ lọc VDD/VSS | 100 nF | 1 mỗi cặp VDD/VSS | Đặt sát chân | báo cáo |
| Tụ tổng | 4,7–10 µF | 1 | | báo cáo |
| Lọc VDDA | Ferrite bead hoặc 10 Ω | 1 | | báo cáo |
| Tụ VDDA | 100 nF + 1 µF | 1 mỗi loại | | báo cáo |
| Tụ NRST | 100 nF | 1 | Xuống GND | báo cáo |
| Trở NRST | 10 kΩ | 1 | Lên 3,3 V | báo cáo |
| Nút reset | – | 1 | | báo cáo |
| Trở BOOT0 | 10 kΩ | 1 | Xuống GND | báo cáo |
| Header SWD | 4 chân | 1 | 3,3 V, SWCLK, SWDIO, GND | báo cáo |
| Thạch anh HSE | 8 MHz | 1 | | báo cáo |
| Tụ tải thạch anh | 12–22 pF | 2 | Giá trị chính xác theo CL của thạch anh | báo cáo |
| Header UART | 3 chân (TX, RX, GND) | 1 | Nối USB-TTL 3,3 V | đề xuất |
| Module USB-TTL | Mức 3,3 V | 1 | | đề xuất |

### 3.2. HX711 và loadcell

| Linh kiện | Giá trị | Số lượng | Ghi chú | Nguồn |
|---|---|---|---|---|
| ADC | HX711 | 4 | Mỗi IC một loadcell | báo cáo |
| Loadcell | Chưa xác nhận loại và tải | 4 | Vị trí góc theo firmware | báo cáo (số lượng) |
| Trở đầu vào | 100 Ω | 2 mỗi IC | Nối tiếp INA+ và INA- | báo cáo |
| Tụ vi sai | 0,1 µF | 1 mỗi IC | Giữa INA+ và INA- | báo cáo |
| Tụ chế độ chung | 10 nF | 2 mỗi IC | Từ mỗi đầu vào xuống GND | báo cáo |
| Transistor AVDD | PNP S8550 | Chưa xác nhận | Xem mục 4 | báo cáo, cần xác nhận |
| Tụ lọc DVDD/AVDD | 100 nF + 10 µF | 1 mỗi loại mỗi chân nguồn | Đặt sát IC | đề xuất |
| Đầu nối loadcell | 4 chân (E+, E-, A+, A-) | 4 | | đề xuất |

```text
 Loadcell A+ ---[100R]---+----------+------ INA+ (8)
                         |          |
                        10nF      0,1uF
                         |          |
                        GND         |
                                    |
 Loadcell A- ---[100R]---+----------+------ INA- (7)
                         |
                        10nF
                         |
                        GND
```

## 4. Nguồn AVDD của HX711 (cần xác nhận với datasheet)

Báo cáo cấp AVDD qua transistor PNP S8550, đang được xem lại vì có thể nối thẳng 3,3 V.
Các điểm trong datasheet HX711 cần đối chiếu khi quyết định:

- **Dùng mạch ổn áp trong với S8550:** `VAVDD = VBG × (R1 + R2) / R1`, và VAVDD phải thấp hơn VSUP ít nhất 100 mV.
  Báo cáo không có giá trị R1, R2. Cần thêm tụ 0,1 µF ở VBG; ví dụ ứng dụng của datasheet còn có tụ 10 µF ở AVDD.
- **Không dùng ổn áp trong:** VSUP nối với AVDD hoặc DVDD (chân nào điện áp cao hơn), VFB nối GND, BASE để hở,
  không cần tụ 0,1 µF ở VBG.
- AVDD phải trong khoảng 2,6–5,5 V; điện áp chung ở đầu vào phải từ AGND + 1,2 V tới AVDD − 1,3 V.
- E+ của loadcell nối với AVDD (đề xuất). Đầu vào toàn thang là ±0,5 × (AVDD / 128), nên đổi AVDD
  thì cả tín hiệu loadcell lẫn toàn thang cùng đổi theo.

## 5. Layout

| Yêu cầu | Nguồn |
|---|---|
| Tách vùng analog và digital | báo cáo |
| Có mặt phẳng GND | báo cáo |
| Nối AGND và DGND tại một điểm | báo cáo |
| Đặt 4 HX711 gần đầu nối loadcell, đường INA+/INA- đi song song và ngắn | đề xuất |
| Thạch anh và tụ tải sát PH0/PH1 | đề xuất |

## 6. Cần bổ sung

**Báo cáo chưa có** các mục sau:

| Mục | Nội dung |
|---|---|
| VCAP_1 (chân 49), VCAP_2 (chân 73) | Mỗi chân một tụ 2,2 µF xuống GND, ESR < 2 Ω (datasheet, Table 16) |
| VBAT (chân 6) | Chưa có cách nối. Nếu không dùng pin, đề xuất nối VDD kèm tụ 100 nF, cần đối chiếu datasheet |
| VREF+ (chân 21), VSSA (chân 20) | Chưa được nhắc. Datasheet yêu cầu VDDA − VREF+ < 1,2 V; đề xuất VREF+ nối VDDA kèm tụ lọc, VSSA nối GND |
| BOOT1 (PB2, chân 37) | Chưa được nhắc. Chỉ có tác dụng khi BOOT0 = 1 |
| Nguồn 3,3 V | Chưa có mạch tạo 3,3 V, dòng tối đa và đầu vào |
| Ngõ UART | Chưa có header nối USB-TTL |
| NRST trên header SWD | Header 4 chân không có NRST; nên cân nhắc thêm chân thứ 5 |
| AVDD của HX711 | Chưa chốt, xem mục 4 |
| Loại loadcell | Chưa có tải, độ nhạy và sơ đồ màu dây |

## 7. Thử trên kit Discovery

Các chân HX711 và UART ở mục 2 đều là Free I/O trên kit (UM1472 Rev 9, Table 7): PE7–PE14 ở
P1-25 đến P1-32, PA2 ở P1-14, PA3 ở P1-13. ST ghi chân VCP của ST-LINK/V2-A không nối với USART của
STM32F407, nên vẫn cần USB-TTL. Chân nguồn trên kit được ghi là 3V, cần đo trước khi cấp cho HX711.
