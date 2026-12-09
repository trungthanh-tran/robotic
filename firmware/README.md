# Firmware robot

Code cho Arduino Mega 2560 (mặc định) và ThingBot. Toàn bộ code và cài đặt viết bằng tiếng Anh; tài liệu bằng tiếng Việt.

## Cấu trúc (theo tính năng)

```
firmware/
  robot/
    robot.ino                 vòng lặp 50 Hz: đọc tay cầm -> robot_step
    config.h                  CẤU HÌNH NHANH: board, linh kiện, mọi giá trị chỉnh
    src/core/                 controls.cpp (bản đồ nút PS2), robot.cpp (an toàn, thứ tự chạy)
    src/features/drive/       chạy mecanum
    src/features/intake/      roller, cổng phễu, lọc màu, nhả chọn màu
    src/features/arm/         tay cờ
    src/features/climb/       leo thanh
    src/features/match/       đồng hồ trận, profile, rung
    src/features/approach/    giữ R3: tự tới núi bằng cảm biến khoảng cách rồi nhả bóng
    src/features/heading/     IMU: lái theo sân, giữ hướng (HAS_IMU)
    src/hal/hal.h             giao diện phần cứng chung (13 hàm, gồm lưu EEPROM)
    src/hal/hal_common.cpp    driver dùng chung: PS2, cầu H, servo, cảm biến màu
    src/hal/boards/           mỗi board một file: bảng chân, hoặc adapter
  test/host_test.cpp          test chạy trên máy tính (phần cứng giả)
```

Code tính năng (`core/`, `features/`) **không bao giờ** gọi chân trực tiếp, chỉ gọi hàm trong `hal.h`. Nhờ vậy cùng một code chạy trên Mega, ThingBot, test máy tính và trình mô phỏng.

## Nạp code lên Arduino Mega

1. Cài Arduino IDE 2.
2. Cài thư viện (Library Manager):
   - **PS2X_lib** (Bill Porter). Nếu không có trong danh sách: tải zip từ GitHub, *Sketch → Include Library → Add .ZIP Library*.
   - **Adafruit TCS34725** (chỉ khi `HAS_COLOUR_SENSOR 1`).
   - **VL53L0X** của Pololu (chỉ khi `HAS_DISTANCE 1`, cảm biến khoảng cách phía trước, driver `src/hal/drivers/tof_vl53l0x.cpp`).
3. Mở `firmware/robot/robot.ino`. Giữ nguyên cả thư mục: Arduino tự biên dịch mọi file trong `src/`.
4. *Tools → Board → Arduino Mega or Mega 2560*, chọn cổng COM, bấm **Upload**.
5. Mở Serial Monitor 115200: phải thấy `board: Arduino Mega 2560` và dòng trạng thái mỗi 0.5 s.

## Đi dây Arduino Mega

| Linh kiện | Chân Mega |
|---|---|
| Bộ thu PS2 DAT / CMD / ATT / CLK | 50 / 51 / 53 / 52, **nguồn 3.3 V** |
| TB6612 #1 (bánh trước) | FL: PWM 2, IN 22/23 · FR: PWM 3, IN 24/25 · STBY 26 |
| TB6612 #2 (bánh sau) | RL: PWM 5, IN 27/28 · RR: PWM 6, IN 29/30 · STBY 31 |
| Servo ARM / INTAKE / GATE / WINCH / TRAVERSE | 9 / 10 / 11 / 12 / 13 |
| Công tắc móc | 32 ↔ GND (dùng điện trở kéo lên trong board) |
| Cảm biến màu TCS34725 | SDA 20, SCL 21, 5 V, GND |
| Cảm biến khoảng cách VL53L0X (tuỳ chọn) | SDA 20, SCL 21 (chung bus), 5 V, GND. Code tự đổi địa chỉ sang 0x30 (xem [docs/layout.md](../docs/layout.md)). |
| IMU MPU6050 / GY-521 (tuỳ chọn, `HAS_IMU 1`) | SDA 20, SCL 21 (chung bus I²C với cảm biến màu), 5 V, GND, chân AD0 để trống |
| Đo pin (tuỳ chọn) | A0 qua cầu phân áp 20k/10k |

Bảng chân nằm trong `src/hal/boards/mega.cpp`.

**Lưu ý về luật:** luật yêu cầu động cơ và pin nối **trực tiếp** vào ThingBot, không dùng mạch điều khiển động cơ hay mạch tăng/giảm áp. Bản Mega dùng TB6612 nên chỉ dùng được ở vòng loại cho phép Arduino. Pin 2S đầy là 8.4 V, cao hơn điện áp định mức của SG90 (≈ 6 V) và MG996R (≈ 7.2 V): hỏi BTC cách cấp nguồn servo trên bản Mega.

## Chuyển sang ThingBot

Có hai cách. Code tính năng không đổi.

**Cách 1: bảng chân** (ThingBot có chân thường)
1. `config.h`: `#define BOARD BOARD_THINGBOT`.
2. Điền mọi `TODO` trong `src/hal/boards/thingbot.cpp` theo sơ đồ chân của board.
3. Xoá dòng `#error`.
4. Nếu ThingBot dùng chip ESP32: cài thêm thư viện **ESP32Servo** (code tự chọn).

**Cách 2: adapter** (có sẵn code chạy được cho ThingBot: thư viện hãng, code mẫu, code đội khác)
1. `config.h`: `#define BOARD BOARD_CUSTOM`.
2. Trong `src/hal/boards/custom.cpp`: chép phần driver của code đó vào (bỏ `setup()` và `loop()` của nó), rồi cho mỗi hàm `hal_*` gọi sang. File có hướng dẫn và ví dụ.
3. Kiểm tra từng hàm một: động cơ −1..1, servo 0–180°, servo 360° −1..1, cần trái đẩy lên = `ly` +1.

## Chạy test trên máy tính

Cần g++ (MinGW trên Windows):

```sh
cd firmware/test
g++ -std=c++11 -Wall -Wextra host_test.cpp $(find ../robot/src/core ../robot/src/features -name '*.cpp') -o host_test.exe
./host_test.exe
```

Kết quả phải là `all checks passed`. Test giả lập phần cứng, phễu bóng và EEPROM, kiểm tra: chạy, failsafe, lọc màu, nhả chọn màu, xả sai màu, kẹt bóng, phễu rỗng, tay cờ, leo, hết giờ, reset, profile, khôi phục đồng hồ sau khi khởi động lại.

## Trình mô phỏng

`sim/index.html` chạy cùng logic bằng JavaScript (cùng tên tính năng). Sau khi sửa firmware:

```sh
cd sim
node build.js          # nhúng firmware mới vào trang
node test/fw_test.js   # cùng các test như host_test, cho bản JS
```

Khi sửa logic, sửa **cả hai**: file C++ trong `features/` và object cùng tên trong `sim/simulator.html`.

## Thêm một tính năng mới

1. Tạo `src/features/<tên>/<tên>.h` và `.cpp` với `namespace <tên> { reset(); update(...); stop(); }`.
2. Cài đặt của nó: thêm một nhóm trong `config.h`.
3. Nút bấm: thêm vào `Cmd` (`core/robot.h`) và `decodePad` (`core/controls.cpp`).
4. Gọi `reset/update/stop` trong `core/robot.cpp`.
5. Thêm test vào `host_test.cpp`, thêm object cùng tên trong trình mô phỏng.
