# Dự án: Hệ Thống Đo Lực Cân Bằng (NewBalanceApp)

Dự án dựa trên NewBalanceApp của qrellw.

Dự án này là một hệ thống IoT kết hợp ứng dụng Desktop (App) để đo đạc và phân tích tâm áp lực (Center of Pressure - COP) của người dùng hoặc bệnh nhân, dùng trong y tế hoặc thể thao. Hệ thống bao gồm phần cứng (STM32F407 + 4 cảm biến loadcell HX711) và phần mềm C# (Avalonia UI).

## 1. Kiến Trúc Hệ Thống (Architecture)

Hệ thống được chia thành 2 phần chính:

### Một. Phần cứng (Firmware) - Nằm trong thư mục `stm32/`
- **Chip**: STM32F407VGT6 trên mạch tự thiết kế, build bằng PlatformIO (`disco_f407vg`) + STM32Cube HAL.
- **Cảm biến**: 4 IC HX711 kết nối với 4 Loadcell đặt ở 4 góc của bàn cân.
- **Mã nguồn chính**: `stm32/src/main.c`
- **Hoạt động**:
  - Đọc tín hiệu lực từ 4 góc (F1, F2, F3, F4) bằng driver HX711 tự viết (GPIO bit-bang, `stm32/src/hx711.c`).
  - Tính toán tổng lực (sum) và tọa độ tâm áp lực (X, Y).
  - Đóng gói dữ liệu thành một chuỗi JSON.
  - Liên tục gửi chuỗi JSON này (ở tần số ~5Hz/200ms) qua **UART** (USART2, 115200 baud) nối **USB-TTL 3,3 V**. **Không có WiFi/Bluetooth.**
  - Có tích hợp Watchdog (IWDG) để tự động khởi động lại nếu bị treo.
- **Trạng thái**: Đã build thành công, chưa chạy thử trên phần cứng thật. `SIMULATE` mặc định là `true`.
- Firmware, đấu dây và cách nạp: xem [stm32/README.md](stm32/README.md). Bảng chân, linh kiện và sơ đồ khối: xem [docs/hardware.md](docs/hardware.md).

### Hai. Phần mềm Desktop (App) - Nằm trong thư mục `BalanceApp/`
- **Framework**: .NET 9.0 + Avalonia UI (Cross-platform GUI).
- **Kiến trúc code**: MVVM (Model-View-ViewModel) với `CommunityToolkit.Mvvm`.
- **Thư viện vẽ đồ thị**: `ScottPlot` (vẽ biểu đồ tâm áp lực COP theo thời gian thực).
- **Database**: SQLite qua `Microsoft.EntityFrameworkCore` (EF Core). Schema tạo bằng `EnsureCreated`, không dùng migration.
- **Hoạt động**:
  - **Kết nối đa kênh**: `DualSensorService.cs` quản lý linh hoạt giữa `TcpSensorService.cs` (kết nối TCP Socket, dùng với `tools/fake_sensor.py`) và `SerialSensorService.cs` (kết nối COM Port). Hỗ trợ chọn chế độ **TCP (giả lập)**, **Serial (COM)**, hoặc **chạy đồng thời cả 2 kênh (Dual-link)** kèm cơ chế khử trùng lặp dữ liệu theo timestamp.
  - **Xử lý luồng dữ liệu (Real-time)**: Dữ liệu bay vào được đẩy lên `MeasurementViewModel.cs`, từ đó kích hoạt view (`MeasurementView.axaml.cs`) thông qua `UpdateGraphAction` để vẽ quỹ đạo điểm COP dời đổi trên biểu đồ ScottPlot dạng Scatter.
  - **Lưu trữ**: Khi bấm "BẮT ĐẦU ĐO", app bắt đầu đệm dữ liệu vào RAM. Khi bấm "DỪNG ĐO", app dùng `TestSessionService.cs` gom các mẫu đo lại và chèn vào Database (vào bảng `TestSessions` và `TestSamples`).

---

## 2. Cấu trúc Thư Mục (Directory Structure)

```text
Balance/
├── docs/
│   └── hardware.md          // Bảng chân, linh kiện, sơ đồ khối
├── stm32/                   // Firmware cho STM32F407VG (PlatformIO, HAL)
│   ├── platformio.ini       // Cấu hình build
│   ├── include/board.h      // Chân và hằng số
│   ├── src/                 // main.c, hx711.c, dwt_delay.c, cop.c, stm32f4xx_it.c
│   └── README.md            // Đấu dây, nạp, hiệu chuẩn, xử lý sự cố
├── tools/
│   └── fake_sensor.py       // TCP server giả lập cảm biến để test app
├── BalanceApp/              // Mã nguồn C# Avalonia UI App
│   ├── Assets/              // Hình ảnh, icon (logo, v.v..)
│   ├── Models/              // Định nghĩa các bảng Database (Patient, TestSession, TestSample, User)
│   ├── Services/
│   │   ├── BalanceDbContext.cs       // Cấu hình Database SQLite
│   │   ├── PatientService.cs         // Thao tác DB (CRUD) với Bệnh nhân
│   │   ├── TestSessionService.cs     // Thao tác DB để lưu lịch sử Đo
│   │   └── Sensor/
│   │       ├── ISensorService.cs     // Interface quy chuẩn cảm biến
│   │       ├── DualSensorService.cs  // Gộp kênh TCP và COM, khử trùng lặp theo ts
│   │       ├── TcpSensorService.cs   // Đọc JSON qua TCP (dùng với tools/fake_sensor.py)
│   │       └── SerialSensorService.cs // Code đọc Serial COM (JSON) từ STM32
│   ├── ViewModels/          // Chứa Logic cho giao diện (MVVM)
│   │   ├── MainViewModel.cs          // Điều hướng chính
│   │   └── MeasurementViewModel.cs   // Điều khiển đo đạc, start/stop, dữ liệu biểu đồ
│   └── Views/               // Giao diện người dùng (.axaml)
│       └── MeasurementView.axaml.cs  // Chứa logic vẽ biểu đồ ScottPlot thực tế
└── BalanceApp.slnx          // File Solution mới nhất của .NET
```

---

## 3. Các thành phần Database cốt lõi (Entity Core)

Các bảng chính trong CSDL SQLite (tạo thông qua Code-First Entity Framework):
1. **Users**: Lưu thông tin bác sĩ / người quản trị (Đăng nhập).
2. **Patients**: Lưu thông tin người dùng / bệnh nhân (Mã y tế, Tên, Tuổi, Cân nặng...).
3. **TestSessions**: Ghi nhận một "phiên đo" (Thời gian đo, thuộc bệnh nhân nào, giá trị X/Y trung bình, BMI lúc đo, ghi chú). BMI tính từ chiều cao (cm) và cân nặng (kg) của bệnh nhân; thiếu một trong hai thì BMI = 0.
4. **TestSamples**: Chi tiết từng điểm lấy mẫu trong lúc đo đạc (khoảng 200ms mỗi mẫu, theo chu kỳ gửi của firmware) của một `TestSession`. Chứa lực `F1, F2, F3, F4` và tung độ/hoành độ `X, Y`.

---

## 4. Hướng dẫn thiết lập (Setup & Build)

### 4.1. Đối với phần cứng (STM32)
1. Cài đặt **PlatformIO**.
2. Mở terminal tại thư mục `stm32/`:
   ```bash
   pio run
   pio run -t upload
   ```
3. Nạp qua ST-Link (header SWD). Dữ liệu ra ở PA2 (USART2_TX), nối với RXD của USB-TTL 3,3 V và nối chung GND.
4. Trong app, chọn **Kênh Kết Nối** là **Serial (COM)**, bấm nút bánh răng, chọn cổng COM của USB-TTL rồi bấm **Nối COM**.
5. Đấu dây, chế độ `SIMULATE` và xử lý sự cố: xem [stm32/README.md](stm32/README.md).

### 4.2. Đối với phần mềm (Balance App)
1. Yêu cầu tải / Cài đặt **.NET 9.0 SDK**.
2. IDE khuyên dùng: **Visual Studio 2022**, **Rider**, hoặc **VS Code** (kèm Avalonia extension).
3. Mở terminal tại thư mục `BalanceApp/`:
   ```bash
   dotnet restore
   dotnet build
   dotnet run
   ```
4. Database sẽ tự động sinh file `BalanceApp.db` ở thư mục chạy (nhờ `DataSeeder.cs` và `EnsureCreated`).
   `EnsureCreated` không cập nhật schema của file đã có: khi đổi model, xóa `BalanceApp.db` để tạo lại (mất dữ liệu cũ), hoặc chuyển sang EF Core migrations.

### 4.3. Test app khi chưa có phần cứng (server giả)
1. Yêu cầu Python 3. Mở terminal tại thư mục gốc của repo:
   ```bash
   python tools/fake_sensor.py
   ```
   Server lắng nghe `127.0.0.1:8888` và gửi JSON mỗi 200ms. Bấm `Ctrl+C` để dừng.
2. Trong app, chọn **Kênh Kết Nối** là **TCP (giả lập)** (mặc định), bấm nút bánh răng, để Host là `127.0.0.1`, Port là `8888`, rồi bấm **Nối TCP**.
3. Nút **Tự Động Quét & Kết Nối** dùng Host và Port trong hai ô này. Khi mở, app cũng tự thử kết nối một lần ở kênh mặc định.

---

## 5. Bàn giao thao tác cho người tiếp theo (Next Steps)

**Đã xong:**
- Thời gian mẫu (`TimestampMs`) được tính theo trường `ts` trong JSON thay vì giả định 20ms mỗi mẫu.
- `TcpSensorService.cs` phát hiện khi server đóng kết nối, dừng vòng đọc và báo "Mất kết nối".
- Danh sách mẫu đang đo được khóa giữa luồng đọc cảm biến và luồng giao diện; trạng thái kết nối được cập nhật trên luồng giao diện.
- Mỗi thao tác database dùng một `DbContext` riêng. Trang lịch sử chỉ nạp mẫu của phiên đang chọn.
- Quét cổng COM chạy nền, không làm đơ giao diện.

**Còn lại:**

1. **Hiệu chuẩn cảm biến (Calibration)**:
   Hiện tại, biến `scaleFactor` đang được hardcode trong `stm32/include/board.h` (`46720.0 / 9.81` ...). Người được bàn giao cần làm một hệ thống/menu trên app hoặc tool rời để hiệu chuẩn lại 4 góc tải khi đổi Loadcell mới rồi nạp xuống STM32 và lưu vào Flash.
2. **Phân quyền người dùng**: Hiện đã có bảng Users ở Database, nhưng App chủ yếu đang bypass login, cần viết View và ViewModel đăng nhập riêng tư. 

---

