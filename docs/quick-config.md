# Cấu hình nhanh

Có hai mức:
1. **Profile trên tay cầm** (không cần máy tính): chọn ngay trước trận.
2. **`config.h`** (cần nạp lại code): mọi giá trị chỉnh được nằm trong một file này.

## 1. Profile trên tay cầm

Trước khi đồng hồ trận chạy (vừa bật nguồn, hoặc sau khi reset): **giữ START, bấm một nút hình**. Tay cầm rung = đã nhận. Các lần bấm này **không** làm đồng hồ chạy.

| Nút | Profile | Tốc độ | Độ mượt (ramp) | Màu mục tiêu | Lọc màu khi hút | Khi nào dùng |
|---|---|---|---|---|---|---|
| START + △ | 0 `balanced` | 100 % | 0.20 s | Cam | Bật | Mặc định |
| START + ○ | 1 `fire runner` | 100 % | 0.15 s (nhanh hơn) | Cam | Bật | Chỉ đánh Fire Zone, người lái quen tay |
| START + ✕ | 2 `mountain sower` | 85 % | 0.22 s | Xanh | **Tắt** (gom hết) | Chuyên rải núi, phân loại khi nhả |
| START + □ | 3 `rookie driver` | 60 % | 0.35 s (rất mượt) | Cam | Bật | Người lái mới, sàn trơn |

Profile **giữ nguyên** khi reset (giữ SELECT + START 2 s), nhưng về profile 0 khi tắt nguồn.

Trong trận vẫn đổi được màu mục tiêu (SELECT) và lọc màu (D-pad ←). Profile chỉ là điểm xuất phát.

**Không cần tay cầm:** nút SW trên board (ThingBot; Mega cần lắp thêm nút, `MENU_PIN`) mở menu cài đặt trên màn hình trước trận: nhấn nhanh = mục tiếp theo (profile, màu mục tiêu, lọc màu), giữ 0.7 s = đổi giá trị. Xem [driver-guide.md](driver-guide.md) mục 1e.

## 2. `config.h`

File: `firmware/robot/config.h`. Sửa, lưu, nạp lại. Trình mô phỏng có cùng các giá trị trong object `cfg` ở đầu tab "Mã robot", nên thử trên mô phỏng trước rồi chép số sang `config.h`.

### Phần cứng đang lắp

| Cài đặt | Mặc định | Đặt 0 khi |
|---|---|---|
| `BOARD` | `BOARD_MEGA` | Đổi sang `BOARD_THINGBOT` (ESP32-C3, xem firmware/README.md: cài board esp32 và PS2X_lib cho ESP32) hoặc `BOARD_CUSTOM` |
| `HAS_COLOUR_SENSOR` | 1 | Chưa lắp cảm biến màu. Khi đó hút gom hết, không lọc màu được, và R2 / L2 / START / R3 nhả **mọi** bóng theo thời gian: có cảm biến tia thì tới khi số đếm về 0, không có thì `HOPPER_CAP` × `RELEASE_MS_PER_BALL` (3 s). Xem [edge-cases.md](edge-cases.md). |
| `HAS_MECANUM` | 0 | Đặt **1** khi robot dùng **bánh mecanum** (lắp hình X) thay cho 4 bánh thường. Mặc định (0): 4 bánh thường chủ động (lốp cao su, mỗi bánh một động cơ TT), lái kiểu xe tăng: hai bánh bên trái quay như nhau, hai bánh bên phải quay như nhau, **không đi ngang được**. Cần trái lên/xuống = tiến/lùi, cần trái hoặc cần phải gạt ngang = xoay (dùng cả hai thì cần phải được ưu tiên), không có lái theo sân (L3). Đặt 1: cần trái gạt ngang = đi ngang, có lái theo sân khi có IMU. Dây động cơ, `MOTOR_INVERT` và các macro giữ nguyên. Trong trình mô phỏng: bảng Linh kiện, mục Bánh mecanum. Đây là thay đổi cách lắp bánh, nên chọn trước khi làm khung. |
| `HAS_HOOK_SWITCH` | 1 | Chưa lắp công tắc trong móc. Khi đó tời chạy mà không cần biết móc đã chạm thanh chưa: cẩn thận. |
| `HAS_LIFT_LIMIT` | 0 | Đặt **1** khi đã lắp **công tắc đỉnh** (công tắc hành trình đóng khi cụm móc tới điểm chặn trên của cột leo, xem [layout.md](layout.md)). Tời tự dừng ở đỉnh (tay và tự leo), tự leo kết thúc bước kéo khi công tắc đóng. Mega: chân 37 (`LIFT_LIMIT_PIN`); ThingBot: chân P2 của module PCF8574. Trình mô phỏng để sẵn `true`. |
| `HAS_TRAVERSE_END` | 0 | Đặt **1** khi đã lắp **công tắc cuối thanh** (công tắc cần gạt phía trước bánh trượt, đóng khi chạm trụ đỡ ở đầu thanh phía vùng Nước, xem [layout.md](layout.md)). Trượt → dừng ở cuối thanh (tay và tự leo), tự leo xong khi tới đó. Mega: chân 38 (`TRAVERSE_END_PIN`); ThingBot: chân P3 của module PCF8574. Trình mô phỏng để sẵn `true`. |
| `HAS_DISTANCE` | 0 | Đặt **1** khi đã lắp cảm biến khoảng cách VL53L0X ở mặt trước (xem [layout.md](layout.md)) và cài thư viện **VL53L0X** (Pololu). Bật macro tự tới núi (giữ R3). Trình mô phỏng để sẵn `true`. |
| `HAS_IMU` | 0 | Đặt 1 khi đã lắp IMU MPU6050 (GY-521) trên bus I²C: bật **lái theo sân** (L3) và **giữ hướng**. Robot phải đứng yên khoảng 0.5 s sau khi bật nguồn để đo sai số con quay. Xem mục "Lái theo sân và giữ hướng" bên dưới. |
| `HAS_LINE_SENSORS` | 0 | Đặt **1** khi đã lắp 2 cảm biến vạch IR (module TCRT5000) dưới hai góc trước (xem [layout.md](layout.md)). Giữ R3: tự xoay vuông góc với vạch trước khi nhả; không có cảm biến khoảng cách thì bò tới vạch rồi nhả. Trình mô phỏng có sẵn cảm biến: đặt `HAS_LINE_SENSORS: true` trong tab "Mã robot" để thử. |
| `HAS_DISPLAY` | 0 | Đặt **1** khi đã cắm màn OLED 128×64 I²C (SSD1306, bộ ThingBot có kèm) để xem trạng thái robot (mục "Màn hình trạng thái" bên dưới). Trình mô phỏng để sẵn `true`. |
| `HAS_DISTANCE2` | 0 | **Đề xuất.** Đặt **1** khi đã lắp cảm biến khoảng cách **thứ hai** bên phải cảm biến thứ nhất (cần `HAS_DISTANCE 1`). Giữ R3: robot tự xoay vuông góc với mặt núi trước khi nhả. XSHUT: Mega chân 39, ThingBot chân P4 của PCF8574. Xem [sensors.md](sensors.md). |
| `HAS_POWER_MONITOR` | 0 | **Đề xuất.** Đặt **1** khi đã lắp mạch đo INA219 (địa chỉ 0x41): đo pin (cả trên ThingBot) và dòng; tời kẹt ở đỉnh thì tự dừng. Hỏi BTC trước khi mắc nối tiếp với pin. Xem [sensors.md](sensors.md). |
| `HAS_BAR_MARK` | 0 | **Đề xuất.** Đặt **1** khi đã lắp cảm biến IR trên móc và dán vạch trên thanh ngay trong vùng Nước: tự leo dừng ở vạch. Mega chân 40, ThingBot chân P5 của PCF8574. Xem [sensors.md](sensors.md). |
| `HAS_CHUTE_TILT` | 0 | **Đề xuất.** Đặt **1** khi đã lắp thanh nối từ servo cổng phễu (S3) sang máng nhả: robot đứng yên thì cần phải lên/xuống nghiêng máng. Không thêm servo. Xem [layout.md](layout.md) mục 5. |
| `HAS_BATTERY_SENSE` | 0 | Đặt 1 khi đã lắp cầu phân áp (và BTC cho phép). Rung cảnh báo khi pin < `BATT_WARN_V`, và màn hình trạng thái hiện điện áp pin (dòng 2, `!` khi yếu). |
| `RESUME_MATCH_AFTER_RESET` | 1 | Không muốn robot nhớ đồng hồ trận qua lần khởi động lại (board không có EEPROM). Xem [edge-cases.md](edge-cases.md). |
| `DEBUG_SERIAL` | 1 | In trạng thái mỗi 0.5 s ra Serial Monitor (115200). Để 1 khi tập, có thể để 1 cả khi thi. |
| `LOG_BALL_PASS` | 0 | (Nằm ở phần Intake.) Đặt 1 chỉ khi đo `BALL_PASS_MS` trong Pit (mục 4). Để 0 khi thi. |
| `LOG_COLOUR_RAW` | 0 | (Nằm ở phần Colour classification.) Đặt 1 chỉ khi hiệu chỉnh cảm biến màu (mục 3): in số đo thô mỗi `COLOUR_LOG_MS` (500 ms). Để 0 khi thi. |

### Cảm biến màu hỏng giữa trận (phần Colour classification)

Khi cảm biến màu mất (log `colour sensor lost`), robot tự chuyển sang nhả hết theo thời gian như `HAS_COLOUR_SENSOR 0`, không cần nạp lại. Xem [error-handling.md](error-handling.md).

| Cài đặt | Mặc định | Ý nghĩa |
|---|---|---|
| `COLOUR_CHECK_MS` | 100 | (Driver TCS34725.) Mỗi chừng này mili giây hỏi chip có trả lời I²C không. |
| `COLOUR_FAIL_N` | 3 | (Driver.) Số lần liên tiếp không trả lời / đọc lỗi thì coi là mất. |
| `COLOUR_STUCK_MS` | 2000 | (Driver.) Số đo thô giống hệt nhau lâu chừng này = cảm biến treo. Báo mất nhầm khi bóng nằm yên trước cảm biến: tăng (3000–5000). |
| `COLOUR_RECOVER_MS` | 2000 | (Intake.) Cảm biến phải tốt liên tục chừng này, và phễu chắc chắn rỗng, mới bật lọc màu lại. Trình mô phỏng có trong `cfg`. |

### Các giá trị hay chỉnh

| Triệu chứng | Chỉnh | Hướng |
|---|---|---|
| Một bánh quay ngược khi đẩy tiến | `MOTOR_INVERT[4]` (thứ tự FL, FR, RL, RR) | Đảo `true`/`false` của bánh đó |
| Robot trượt bánh khi tăng tốc | `RAMP_TAU_S` hoặc `rampTau` của profile | Tăng (0.25–0.35) |
| Robot ì, phản ứng chậm | `RAMP_TAU_S` | Giảm (0.12–0.15) |
| Robot tự trôi khi thả cần | `DEADZONE` | Tăng lên 0.10–0.12 |
| Cờ không vào lỗ đỉnh núi | `ARM_PLANT` | Chỉnh từng 1–2°. Trong trận dùng D-pad ↑↓ (±2°, tối đa ±12°). |
| Cờ lắc khi tay hạ | `ARM_RATE_DPS` | Giảm (40–50) |
| Bóng văng khỏi Fire Zone khi nhả | `INTAKE_RELEASE` | Gần 0 hơn (−0.3) |
| Bóng sai màu bị nhổ ra xa (> 30 cm), robot đẩy chúng đi trước mặt hoặc vào Fire Zone | `INTAKE_SORT_REJECT` (mặc định −1.0, chỉ cho lúc tự nhổ bóng sai màu khi gom; nút □ và gỡ kẹt vẫn dùng `INTAKE_REJECT`) | Gần 0 hơn (−0.6, −0.5), không nhỏ hơn −0.3 về độ lớn. Thử: bật hút với P1, cho robot đi chậm vào vài bóng xanh, đo bóng lăn bao xa. Nếu bóng không ra hết khỏi miệng hút thì tăng `REJECT_MS` (400) |
| Bóng sai màu bị nhả nhưng lại đi lên băng, được đọc lại và nhả thêm lần nữa | `BALL_LIFT_MM_S` | Đo lại tốc độ băng (bóng đi lên chậm hơn giá trị đặt): bấm giờ một bóng từ miệng hút tới cảm biến khi hút, `BALL_LIFT_MM_S` = `BALL_LIFT_MM` / số giây. Robot chạy ngược trong `REJECT_MS` + `BALL_LIFT_MM` / (`BALL_LIFT_MM_S` × \|`INTAKE_SORT_REJECT`\|) |
| Đường nâng bóng dài/ngắn hơn 210 mm, hoặc robot không có đường nâng | `BALL_LIFT_MM` | Đo quãng băng từ tâm bóng ở miệng hút tới cảm biến màu. Đặt 0 nếu cảm biến nằm ngay miệng hút (không có đường nâng) |
| Phễu chứa được nhiều/ít hơn 12 | `HOPPER_CAP` | Đặt đúng số bóng phễu chứa |
| Báo kẹt bóng sai (bóng chỉ đi chậm) | `JAM_MS` | Tăng (2000) |
| Hút 2 bóng cùng màu dính nhau nhưng chỉ đếm 1 | `BALL_PASS_MS` | Đặt bằng thời gian một bóng nằm trước cảm biến khi roller hút (`INTAKE_IN`). Đo bằng `LOG_BALL_PASS 1`: xem mục 4. Log `count was N off` với dấu `−` lặp lại cũng là dấu hiệu này. |
| Một bóng đi chậm bị đếm thành 2 | `BALL_PASS_MS` | Tăng (bóng thật đi chậm hơn giá trị đặt), đo lại theo mục 4. Đặt 0 để tắt việc tách bóng. Log `count was N off` với dấu `+` lặp lại cũng là dấu hiệu này. |
| "release: hopper empty" khi phễu còn bóng | `FEED_TIMEOUT_MS` | Tăng (1200), hoặc tăng độ dốc đáy phễu |
| Sau khi khởi động lại, robot dừng sớm hoặc muộn hơn 3:00 thật | `RESUME_GAP_MS` | Thời gian board tắt khi khởi động lại (mặc định 1000 ms, + `IMU_CAL_MS` nếu có IMU). Đo: đang chạy trận thì rút nguồn thật nhanh rồi cắm lại, quay video từ lúc rút đến 3 nhịp rung "đã khôi phục"; làm 3 lần, lấy số **lớn nhất**. Robot tự cộng thêm 1 s (EEPROM chỉ lưu giây chẵn, phần lẻ không biết), nên nó dừng sớm 0–1 s, **không bao giờ muộn**, miễn là số này không nhỏ hơn thời gian thật |
| Bản ghi EEPROM đè lên dữ liệu khác của đội | `NV_MATCH_ADDR` (3 byte, mặc định 0), `NV_CLIMB_ADDR` (3 byte "đang treo", mặc định 3), `NV_SETTINGS_ADDR` (3 byte profile / màu mục tiêu / lọc màu, mặc định 6), `NV_HOPPER_ADDR` (6 byte số bóng trong phễu + hút bật, mặc định 9) | Dời sang vùng trống; các bản ghi không được chồng lên nhau. ThingBot chỉ có 64 byte. |
| Vòng lặp bị chậm khi bóng vào phễu (mỗi lần số bóng đổi robot ghi EEPROM ≈ 3–7 ms trên Mega) | `HOPPER_SAVE_MS` | Mặc định 0 = ghi ngay mỗi lần đổi (sụt áp ngay sau khi đếm một bóng vẫn không mất bóng đó). Đặt 250: ghi tối đa 4 lần/giây, nhưng bóng đếm trong 250 ms trước khi sụt áp có thể bị mất khỏi số đếm |
| Tự leo dừng trước khi qua vạch | `AUTO_TRAVERSE_MS` | Tăng |
| Tự leo chưa nhấc bánh khỏi sàn | `AUTO_LIFT_MS` | Tăng (đo lại `T_TOP`, mục Tự leo). Tại sân: menu trên board, mục `lift` (+0.25 s mỗi lần) |
| Bánh còn quay khi robot đã rời sàn (robot xoay trên móc) | `LIFT_LOCKOUT_MS` | Giảm: phải nhỏ hơn thời gian kéo đến lúc bánh rời sàn (mục Tự leo) |
| Tự leo báo `hook not on the bar` dù móc đã vào | `AUTO_SEAT_TIMEOUT_MS`, `AUTO_SEAT_MS` | Tăng thời gian chờ; giảm `AUTO_SEAT_MS` nếu công tắc rung nhiều |
| Tự leo huỷ vì công tắc móc chớp mở khi robot lắc | `AUTO_HOOK_LOST_MS` | Tăng (400) |
| Tự leo trượt khi robot còn lắc (có IMU) | `SETTLE_RATE_DPS`, `SETTLE_STILL_MS` | Giảm tốc độ xoay coi là đứng yên / tăng thời gian đứng yên |
| Tự leo chờ quá lâu trước khi trượt | `AUTO_SETTLE_MS` (không IMU), `AUTO_SETTLE_MAX_MS` (có IMU) | Giảm |
| Tự tới núi: bóng rơi ra sàn, không lên núi | `APPROACH_TARGET_MM` | Giảm (robot đứng gần hơn). Đo khoảng cách cảm biến–thành núi khi đặt robot tay ở chỗ nhả tốt nhất. Tại sân: menu trên board, mục `dist` (±5 mm mỗi lần) |
| Tự tới núi: robot chạm/đẩy núi | `APPROACH_TARGET_MM`, `APPROACH_MAX` | Tăng khoảng cách, giảm tốc độ tối đa |
| Tự tới núi: robot dừng hơi xa rồi nhích tới mãi | `APPROACH_MIN` | Tăng (0.18–0.22) đến khi robot nhích được với lực đó |
| Tự tới núi: lắc qua lại ở đích | `APPROACH_TOL_MM` | Tăng (25–30), hoặc giảm `APPROACH_MIN` |
| Tự tới núi báo `timeout` khi bắt đầu xa | `APPROACH_TIMEOUT_MS` | Tăng (5000), hoặc bắt đầu gần hơn |
| Bò tới vạch nhưng không dừng ở vạch | `LINE_ACTIVE_LOW`, biến trở trên module | Xem đèn báo trên module khi đặt tay robot lên vạch. Đèn sáng ngược (sáng trên sàn, tắt trên vạch): đổi `LINE_ACTIVE_LOW`. |
| Xoay vuông góc xong vẫn còn lệch | `LINE_PIVOT` | Xem bảng cảm biến vạch ở trên |
| Nhả theo bậc: bóng "Slot 1" hoặc "Slot 2" rơi nhầm slot | `APPROACH_SLOT1_MM`, `APPROACH_SLOT2_MM` | Rơi vào slot cao hơn hoặc nằm trên bậc trang trí: tăng. Rơi xuống slot thấp hơn hoặc ra sàn: giảm. |
| Nhả theo bậc: robot lắc qua lại, không chịu nhả | `APPROACH_STEP_TOL_MM` | Tăng (12–15), miễn là vẫn nằm trong dải của slot |

### Tự tới núi (`HAS_DISTANCE`)

Khoảng cách tính từ cảm biến (mặt trước robot) tới thành núi.

| Cài đặt | Mặc định | Ý nghĩa |
|---|---|---|
| `APPROACH_RANGE_MM` | 600 | Chỉ bắt đầu khi thấy vật gần hơn mức này |
| `APPROACH_TARGET_MM` | 36 | Khoảng cách nhả bóng. Trên mô phỏng phải ≤ 61 để bóng rơi lên núi. |
| `APPROACH_TOL_MM` | 20 | ± bao nhiêu thì coi là đã tới |
| `APPROACH_KP` | 0.003 | Lực chạy theo sai số (mỗi mm). 0.003: còn 150 mm trở lên thì chạy tối đa. Chọn bằng bài đo trong trình mô phỏng (`sim/test/bench`): cùng với `APPROACH_SETTLE_MS` 150, mỗi lần tới núi nhanh hơn khoảng 0.5 s mà không vượt đích. 0.004 nhanh hơn chút nữa nhưng khi có cảm biến vạch robot dừng lệch trên vạch. Robot thật vượt đích hoặc rung khi tới gần: giảm về 0.002. |
| `APPROACH_MAX` | 0.45 | Lực tối đa (≈ 0.3 m/s), không đâm mạnh vào núi |
| `APPROACH_MIN` | 0.15 | Lực nhỏ nhất mà robot vẫn nhích được (động cơ TT) |
| `APPROACH_OVERRIDE` | 0.5 | Đẩy cần quá mức này là huỷ macro |
| `APPROACH_SETTLE_MS` | 150 | Đứng yên ở đích bao lâu rồi mới nhả. Trình mô phỏng không có quán tính nên chưa đo được giá trị thật: robot còn trôi khi bắt đầu nhả thì tăng lên 300. |
| `APPROACH_TIMEOUT_MS` | 4000 | Phải tới đích trong thời gian này |
| `APPROACH_LOST_MS` | 200 | Mất số đo liên tục bao lâu thì coi là mất mục tiêu |
| `APPROACH_RELEASE_MS` | 8000 | Giới hạn thời gian nhả |
| `APPROACH_SLOT2_MM` | 94 | Nhả theo bậc (R3 + D-pad ↓): khoảng cách nhả 1 bóng vào Slot 2 |
| `APPROACH_SLOT1_MM` | 204 | Nhả theo bậc: khoảng cách nhả 1 bóng vào Slot 1 (xa hơn bậc trang trí, nơi bóng không được điểm) |
| `APPROACH_STEP_TOL_MM` | 10 | ± cho hai bậc trên (dải của mỗi slot ≈ 50–65 mm với máng mặc định) |

Đo trên núi thật: đặt robot vuông góc với núi, mở cổng, đẩy từng bóng ra ở nhiều khoảng cách, ghi lại bóng nằm ở slot nào. Lấy **giữa** dải của mỗi slot. Trình mô phỏng (máng nhả mặc định): Slot 3 khi robot cách núi 10–89 mm, Slot 2 từ 90 đến 139 mm, Slot 1 từ 140 đến 234 mm, xa hơn thì bóng rơi xuống sàn. Thiết kế máng khác thì các dải này khác: tab **Máng nhả** của trình mô phỏng tính dải và đề xuất ba giá trị ([layout.md](layout.md) mục 5).

Macro không dùng tốc độ của profile và L1: luôn chạy theo các giá trị trên.

### Cảm biến khoảng cách thứ hai (`HAS_DISTANCE2`)

| Cài đặt | Mặc định | Ý nghĩa |
|---|---|---|
| `DIST2_KP` | 0.01 | Lực xoay theo độ chênh hai khoảng cách (mỗi mm). Bài đo trong trình mô phỏng: 0.005–0.02 cho kết quả như nhau (100 % bóng đúng Slot), vì lực xoay nhỏ nhất là `APPROACH_MIN`. |
| `DIST2_MAX_W` | 0.25 | Lực xoay tối đa |
| `DIST2_TOL_MM` | 4 | Chênh không quá chừng này (mm) là đã vuông góc (≈ 2° khi hai cảm biến cách nhau 120 mm). 6 nhanh hơn 0.1 s nhưng kém chính xác hơn. |
| `DIST2_MAX_SKEW_MM` | 60 | Chênh hơn chừng này: một cảm biến nhìn ra ngoài mép núi, robot không xoay, dùng số gần hơn |

### Đo dòng và áp (`HAS_POWER_MONITOR`)

| Cài đặt | Mặc định | Ý nghĩa |
|---|---|---|
| `POWER_MON_ADDR` | 0x41 | Địa chỉ I²C của INA219 (hàn cầu A0). Không dùng 0x40: trùng PCA9685 của ThingBot. |
| `POWER_SHUNT_OHM` | 0.1 | Điện trở shunt trên module (R100 = 0.1 Ω) |
| `WINCH_STALL_A` | 2.0 | Robot đã treo, tời đang kéo mà dòng tổng vượt mức này: coi là tời kẹt. Đo trên robot thật: dòng khi tời kéo bình thường phải thấp hơn rõ (trình mô phỏng: ≈ 1 A khi kéo, ≈ 3 A khi kẹt). |
| `WINCH_STALL_MS` | 300 | ... liền chừng này (ms) thì dừng tời |

### Vạch trên thanh (`HAS_BAR_MARK`)

| Cài đặt | Mặc định | Ý nghĩa |
|---|---|---|
| `BAR_MARK_ACTIVE_LOW` | true | Module ra mức LOW khi thấy vạch (băng sáng trên thanh tối). Băng tối trên thanh sáng: đặt `false`. |

### Nghiêng máng (`HAS_CHUTE_TILT`)
| Bạn thấy | Chỉnh | Thế nào |
|---|---|---|
| Nghiêng máng quá chậm / quá nhanh khi giữ cần phải | `CHUTE_AIM_DPS` (60 độ servo/giây) | Tăng / giảm |
| Máng chạm khung hoặc chạm núi ở góc dốc nhất | `CHUTE_AIM_MAX` (140) | Giảm. Đo góc servo lúc máng vừa chạm, trừ đi 5° |
| Cổng chưa mở hết hoặc máng chạm thân ở góc thoải nhất | `CHUTE_AIM_MIN` (50) | Tăng. Không nhỏ hơn 45 (cổng phải mở hết) |
| Bóng không đi đúng Slot ở góc thiết kế | `GATE_OPEN` (70) | Góc servo lúc máng đúng thiết kế. Macro R3 luôn nhả ở góc này, nên các khoảng cách `APPROACH_*` đo ở góc này |

### Cảm biến vạch (`HAS_LINE_SENSORS`)

| Cài đặt | Mặc định | Ý nghĩa |
|---|---|---|
| `LINE_ACTIVE_LOW` | true | Chân ra của module ở mức LOW khi thấy vạch (vạch sáng trên sàn tối). Sân có vạch tối trên sàn sáng: đặt `false`. Chỉnh biến trở trên module ngay tại sân cho đèn báo chỉ sáng trên vạch. |
| `LINE_EXP_ADDR` | 0x20 | ThingBot: địa chỉ I²C của module mở rộng PCF8574 nối 2 cảm biến vạch (PCF8574A: 0x38). Mega không dùng. |
| `LINE_EXP_PIN` | {0, 1} | ThingBot: chân của module mở rộng cho cảm biến trái, phải |
| `LINE_CREEP` | 0.20 | Lực bò tới vạch khi không có cảm biến khoảng cách. Có cảm biến khoảng cách thì đây cũng là tốc độ tối đa khi còn cách núi `LINE_SQUARE_RANGE_MM` mà chưa căn xong vạch (tới nhanh hơn thì robot dừng lệch trên vạch). Nhỏ thì dừng chính xác hơn. |
| `LINE_SQUARE_MS` | 1500 | Một cảm biến thấy vạch, cảm biến kia phải thấy trong thời gian này, nếu không thì huỷ |
| `LINE_SQUARE_RANGE_MM` | 150 | Có cảm biến khoảng cách: chỉ xoay vuông góc khi cách núi dưới mức này (để không bám nhầm vạch khác trên đường đi) |
| `LINE_PIVOT` | 2.0 | (nửa chiều dài cơ sở + nửa chiều rộng vệt bánh) / (nửa khoảng cách hai cảm biến). Robot xoay quanh cảm biến đã thấy vạch. Sau khi xoay, góc đã thấy vạch bị lùi ra sau vạch: giảm. Góc đó vẫn trượt qua vạch: tăng. |

### Lái theo sân và giữ hướng (`HAS_IMU 1`)

| Cài đặt | Mặc định | Ý nghĩa | Chỉnh khi |
|---|---|---|---|
| `FIELD_ORIENTED_AT_START` | `false` | Lái theo sân bật sẵn khi bắt đầu trận | Người lái đã quen lái theo sân: đặt `true` (L3 vẫn tắt/bật được) |
| `HEADING_HOLD` | `true` | Giữ hướng khi chạy mà không xoay | Muốn tắt hẳn giữ hướng: `false` |
| `HOLD_KP` | 0.02 | Lực xoay bù cho mỗi độ lệch | Robot bù chậm, vẫn lệch: tăng (0.03). Robot lắc qua lại: giảm (0.015) |
| `HOLD_KD` | 0.001 | Hãm theo tốc độ xoay (chống vọt) | Robot vọt quá rồi lắc: tăng (0.002) |
| `HOLD_MAX_W` | 0.35 | Lực xoay bù tối đa (thang −1..1) | Bị va chạm mà robot không bù nổi: tăng (0.5). Bù quá mạnh, giật: giảm |
| `HOLD_DEADBAND_DEG` | 1.0 | Lệch nhỏ hơn mức này thì bỏ qua | Bánh rung, kêu khi chạy thẳng: tăng (2) |
| `HOLD_SETTLE_MS` | 300 | Sau khi thả cần xoay, chờ bấy nhiêu ms rồi mới chốt hướng cần giữ | Robot "giật ngược" sau khi xoay: tăng (400–500) |
| `IMU_CAL_MS` | 500 | Thời gian đo sai số con quay lúc bật nguồn (robot phải đứng yên). Cộng vào `RESUME_GAP_MS` | Hướng trôi nhanh khi đứng yên: tăng (1000) |
| `IMU_INVERT` | `false` | IMU lắp úp ngược | Xoay phải mà góc giảm (robot xoay càng lúc càng lệch thêm khi giữ hướng): đặt `true` |

Kiểm tra nhanh sau khi lắp: Serial Monitor phải **không** có dòng `MPU6050 not found`. Bật lái theo sân (L3), xoay robot 90° rồi đẩy cần lên: robot phải chạy ra xa người lái.

### Tự leo (START trong chế độ leo)

Công tắc móc (`HAS_HOOK_SWITCH`) xác nhận móc đã vào thanh và huỷ khi móc tuột. Công tắc đỉnh (`HAS_LIFT_LIMIT`) kết thúc bước kéo đúng lúc tới đỉnh. Công tắc cuối thanh (`HAS_TRAVERSE_END`) chặn trượt quá cuối thanh. IMU (`HAS_IMU`) cho biết robot đã hết xoay lắc trên móc. Thiếu cảm biến nào thì bước đó chạy theo thời gian.

| Cài đặt | Mặc định | Ý nghĩa | Chỉnh khi |
|---|---|---|---|
| `AUTO_LIFT_MS` | 2500 | Thời gian kéo tời. Có công tắc đỉnh: chỉ là giới hạn khi công tắc không đóng. **Số tạm**, phải đo trên robot thật (xem "Đo thời gian kéo tới đỉnh" bên dưới) | Không có công tắc đỉnh: đặt **bằng** thời gian đo được tới đỉnh (`T_TOP`). Có công tắc đỉnh: `T_TOP` + 0.5 s |
| `MANUAL_LIFT_CAP_MS` | `AUTO_LIFT_MS` + 1000 (3500) | Chỉ khi **không** có công tắc đỉnh: tời đã chạy tổng cộng bấy nhiêu ms trong trận (tính cả tự leo) thì giữ ↑ không kéo nữa (tránh servo tời kẹt ở đỉnh, ~2.5 A). Có công tắc đỉnh: không dùng | Mặc định đã là `AUTO_LIFT_MS` + 1 s, nên chỉ cần đo và đặt đúng `AUTO_LIFT_MS`. Robot chưa tới đỉnh mà tời đã dừng: `AUTO_LIFT_MS` đang ngắn hơn thời gian thật, đo lại |
| `LIFT_LOCKOUT_MS` | 250 | Tời đã kéo bấy nhiêu ms thì robot coi là đang treo: **khoá bánh**, ghi "đang treo" vào EEPROM, tời không cần công tắc móc nữa. Phải **nhỏ hơn** thời gian kéo đến lúc cả 4 bánh rời sàn | Đo: móc lên thanh, bấm ↑ từng nhịp ngắn, ghi thời gian kéo tổng khi cả 4 bánh vừa hở sàn (`T_OFF`), đặt khoảng `T_OFF` − 100. Đừng đặt quá nhỏ: tời bỏ qua công tắc móc sớm hơn |
| `MANUAL_LIFT_BURST_MS` | 300 | Sau giới hạn trên: mỗi lần nhả rồi bấm lại ↑ được kéo thêm bấy nhiêu ms | Kéo lại sau khi tụt quá chậm: tăng (500) |
| `AUTO_TRAVERSE_MS` | 3000 | Thời gian trượt (không tính lúc tạm dừng). Có công tắc cuối thanh: tự leo có thể xong sớm hơn khi tới cuối thanh | Dừng trước vạch vùng Nước: tăng |
| `AUTO_SEAT_MS` | 150 | Công tắc móc phải đóng liền bấy nhiêu ms mới kéo | Công tắc rung, kéo quá sớm: tăng (250) |
| `AUTO_SEAT_TIMEOUT_MS` | 1500 | Chờ móc vào tối đa | Cần thêm thời gian căn: tăng (2500) |
| `AUTO_HOOK_LOST_MS` | 250 | Công tắc mở lâu hơn: huỷ (ngắn hơn: chỉ tạm dừng) | Huỷ oan khi robot lắc: tăng (400) |
| `AUTO_SETTLE_MS` | 800 | Không IMU: chờ cố định sau khi kéo | Robot còn lắc khi bắt đầu trượt: tăng |
| `SETTLE_RATE_DPS` | 20 | Có IMU: xoay chậm hơn mức này coi là đứng yên | Chờ mãi không trượt: tăng (30) |
| `SETTLE_STILL_MS` | 300 | ... trong bấy nhiêu ms liền | — |
| `AUTO_SETTLE_MAX_MS` | 2000 | Có IMU: chờ tối đa (cũng là tổng thời gian tạm dừng khi trượt) | — |
| `TRAVERSE_PAUSE_DPS` | 60 | Có IMU: xoay nhanh hơn mức này thì tạm dừng trượt | Trượt bị dừng liên tục: tăng (90) |

**Đo thời gian kéo tới đỉnh (`T_TOP`)**, làm một lần khi cơ cấu leo đã xong, pin đầy:
1. Treo móc lên thanh, robot còn đứng trên sàn, bật chế độ leo (L2 + R2).
2. Giữ ↑ và bấm giờ (quay video bằng điện thoại là chính xác nhất) từ lúc tời bắt đầu quay đến lúc cụm móc chạm điểm chặn trên. Thả ↑ ngay khi chạm (đừng để servo kẹt lâu).
3. Làm 3 lần, lấy số **nhỏ nhất** (pin đầy kéo nhanh nhất; số lớn hơn sẽ làm tời kẹt ở đỉnh).
4. Không có công tắc đỉnh: `AUTO_LIFT_MS` = `T_TOP`. Có công tắc đỉnh: `AUTO_LIFT_MS` = `T_TOP` + 500. `MANUAL_LIFT_CAP_MS` tự theo (+ 1000).

Trình mô phỏng dùng đúng câu chuyện đó với số tạm: hành trình 150 mm, tời 60 mm/s, nên `T_TOP` = 2.5 s = `AUTO_LIFT_MS`; giữ ↑ bằng tay khi không có công tắc đỉnh thì tời kẹt ở đỉnh tối đa khoảng 1 s rồi giới hạn mềm dừng tời.

### Màn hình trạng thái (`HAS_DISPLAY 1`)

| Cài đặt | Mặc định | Ý nghĩa |
|---|---|---|
| `BATT_WARN_V` | 7.0 | Ngưỡng pin yếu (so với số đã làm mượt) (chỉ khi đo được pin): rung mỗi 10 s trong trận và `!` sau số vôn trên màn. Pack 2S: 8.4 V đầy, dưới 7.0 V là gần cạn. |
| `BATT_FILTER_MS` | 3000 | Số vôn được làm mượt (lọc thông thấp, hằng số thời gian 3 s): pin sụt nhất thời khi động cơ, tời kéo mạnh không làm số trên màn nhảy hay báo pin yếu oan. Pin yếu thật được báo sau vài giây. Báo chậm quá: giảm (1500); số vẫn nhảy: tăng (5000). |
| `BATT_HYST_V` | 0.1 | Đã báo yếu thì chỉ hết báo khi pin lên trên `BATT_WARN_V` + 0.1 V, để `!` không nhấp nháy quanh ngưỡng. |
| `DISPLAY_MS` | 100 | Mỗi lần gửi **một** dòng (4 dòng làm mới mỗi 0.4 s). Không gửi cả màn một lúc để vòng lặp 50 Hz không bị chậm. Dòng không đổi thì không gửi. |
| `DISPLAY_ADDR` | 0x3C | Địa chỉ I²C của màn. Một số màn là 0x3D (xem chữ in sau màn). |
| `DISPLAY_COL_OFFSET` | 0 | 0 = SSD1306 (0.96"). Màn 1.3" (SH1106) thì đặt 2, nếu không chữ bị lệch / có cột rác. |

Ý nghĩa các dòng: xem [driver-guide.md](driver-guide.md) mục 1d.

### Menu cài đặt (nút trên board, trước trận)

| Cài đặt | Mặc định | Ý nghĩa |
|---|---|---|
| `MENU_DEBOUNCE_MS` | 40 | Nút phải giữ nguyên trạng thái (nhấn / nhả) lâu chừng này mới tính. Nút rung, bấm một lần nhảy hai mục: tăng (60–80). |
| `MENU_LONG_MS` | 700 | Giữ lâu chừng này = đổi giá trị; nhả sớm hơn = sang mục tiếp theo. |
| `MENU_SHOW_MS` | 15000 | Menu tự đóng sau chừng này mili giây không bấm. |
| `MENU_DIST_STEP_MM` / `MENU_DIST_MAX_MM` | 5 / 25 | Mục **khoảng cách nhả**: mỗi lần giữ cộng bấy nhiêu mm, tối đa ± bấy nhiêu. Cộng vào `APPROACH_TARGET_MM`, `APPROACH_SLOT2_MM`, `APPROACH_SLOT1_MM`. `APPROACH_TARGET_MM` − `MENU_DIST_MAX_MM` phải > 0 (code không biên dịch nếu sai). |
| `MENU_LIFT_STEP_MS` / `MENU_LIFT_MAX_MS` | 250 / 1500 | Mục **thời gian kéo tời**: mỗi lần giữ cộng bấy nhiêu ms, tối đa ± bấy nhiêu. Cộng vào `AUTO_LIFT_MS` và `MANUAL_LIFT_CAP_MS`. `AUTO_LIFT_MS` − `MENU_LIFT_MAX_MS` phải ≥ `LIFT_LOCKOUT_MS`. |
| `NV_TUNE_ADDR` | 15 | Chỗ lưu hai số chỉnh trong EEPROM (4 byte). Đọc mỗi lần khởi động, không bị xoá khi đặt lại trận. |
| `MENU_PIN` (trong `src/hal/boards/mega.cpp`) | `NO_PIN` | Chân nút menu trên Mega (nút nối xuống GND, dùng điện trở kéo lên trong board), ví dụ 36. ThingBot dùng sẵn nút SW (GPIO 3). |

### Tạo profile riêng

Sửa một dòng trong `PROFILES`, ví dụ:

```cpp
{"fire runner", 1.00f, 0.15f, true, true},
//  tên          tốc độ ramp  Cam?  lọc màu?
```

## 3. Hiệu chỉnh cảm biến màu (bắt buộc ở mỗi sân mới)

Ánh sáng sân khác nhau, nên làm lại khi đến địa điểm thi.

Robot phân loại theo số đo thô của TCS34725: `c` (clear, độ sáng tổng) nhỏ hơn `BALL_MIN_CLEAR` = không có bóng; `r > g × ORANGE_R_OVER_G` = cam; `g > r × GREEN_G_OVER_R` = xanh; còn lại = `unknown`.

1. Trong `config.h` đặt `#define LOG_COLOUR_RAW 1` (phần "Colour classification"), giữ `DEBUG_SERIAL 1`, nạp code, mở Serial Monitor 115200. Bật tay cầm (khi mất tay cầm robot dừng mọi phần, không in).
2. Robot in mỗi 0.5 s (`COLOUR_LOG_MS`), có bóng hay không:
   `colour r412 g203 b95 c702 r/g 2.02 g/r 0.49 orange`
   = số đo thô đỏ / xanh lá / xanh dương / clear, hai tỉ lệ mà ngưỡng so sánh, và kết quả hiện tại (`none` / `orange` / `green` / `unknown`).
3. Đặt robot ở chỗ thi (ánh sáng sân), để tay cầm yên, đo ba trường hợp, mỗi trường hợp ít nhất 10 dòng:
   - **không có bóng** trong cổ hút;
   - **bóng cam** giữ tay ở đúng chỗ bóng dừng trước cảm biến, xoay bóng vài hướng (vết bẩn, đường nối);
   - **bóng xanh** như trên. Dùng bóng thật của sân, cả bóng cũ lẫn mới.
4. Ghi vào bảng, ví dụ:

   | Trường hợp | `c` nhỏ nhất – lớn nhất | `r/g` nhỏ nhất – lớn nhất | `g/r` nhỏ nhất – lớn nhất |
   |---|---|---|---|
   | không bóng | 80 – 95 | | |
   | cam | 650 – 720 | 1.90 – 2.15 | |
   | xanh | 520 – 580 | 0.52 – 0.60 | 1.65 – 1.90 |

5. Đặt:
   - `BALL_MIN_CLEAR`: giữa `c` lớn nhất khi **không có bóng** và `c` nhỏ nhất khi **có bóng** (ví dụ trên: (95 + 520) / 2 ≈ 300).
   - `ORANGE_R_OVER_G`: nhỏ hơn `r/g` nhỏ nhất của bóng cam khoảng 10 % (1.90 → 1.70), và phải lớn hơn `r/g` lớn nhất của bóng xanh (0.60).
   - `GREEN_G_OVER_R`: nhỏ hơn `g/r` nhỏ nhất của bóng xanh khoảng 10 % (1.65 → 1.50), và phải lớn hơn `g/r` lớn nhất của bóng cam.
6. Nạp lại, xem cột kết quả: mỗi bóng phải ra đúng màu, không bóng phải ra `none`. Thử thêm 20 bóng hút thật (R1): không được nhầm quả nào.
7. Đặt lại `LOG_COLOUR_RAW 0` khi thi (log tốn thời gian Serial và RAM). Chỉ báo cáo, không đổi cách robot chạy.

Trình mô phỏng có cùng cài đặt: tab "Mã robot", đặt `LOG_COLOUR_RAW: true`, nạp lại; cảm biến mô phỏng trả số đo giả (cam ≈ r412 g203, xanh ≈ r148 g262, không bóng c ≈ 84, rung vài %) để tập đọc log. Các ngưỡng thật (`BALL_MIN_CLEAR`, `ORANGE_R_OVER_G`, `GREEN_G_OVER_R`) chỉ có trong `config.h`.

Board tự viết (`BOARD_CUSTOM`): cài `colourRaw()` trong `boards/custom.cpp` thì mới có log này; không có thì robot im lặng.

Nếu cảm biến hay trả về `UNKNOWN`: che chắn ánh sáng ngoài (ống che màu đen quanh cảm biến) và giữ khoảng cách cảm biến–bóng cố định 5–10 mm.

## 4. Đo `BALL_PASS_MS` (đếm bóng cùng màu dính nhau)

Khi không có cảm biến tia (`HAS_HOPPER_BEAM 0`), hai bóng cùng màu dính nhau đi qua cảm biến màu không để lại khe hở. Robot tách chúng theo thời gian: thấy cùng một màu lâu hơn 1.5 × `BALL_PASS_MS` thì đếm thêm một bóng. Vì vậy `BALL_PASS_MS` phải bằng thời gian **một** bóng nằm trước cảm biến khi roller hút ở `INTAKE_IN`. Đo lại khi đổi roller, servo, khe cổ hút hoặc điện áp pin.

1. Trong `config.h` đặt `#define LOG_BALL_PASS 1` (cạnh `BALL_PASS_MS`), giữ `DEBUG_SERIAL 1`, nạp code, mở Serial Monitor 115200.
2. Bật hút (R1), bật gom hết (D-pad ←) để không bóng nào bị nhổ ra.
3. Đưa **từng bóng một** vào roller, bóng sau cách bóng trước ít nhất một nhịp (cảm biến phải thấy khoảng trống trước và sau mỗi bóng). Làm ít nhất 9 bóng, cả cam lẫn xanh, như khi hút trên sân (cùng tốc độ tiến của robot).
4. Mỗi bóng in một dòng:
   `ball pass 124 ms (last 9: median 122 min 110 max 140)`
   = bóng vừa rồi nằm trước cảm biến 124 ms; trung vị / nhỏ nhất / lớn nhất của 9 bóng gần nhất (`BALL_PASS_LOG_N`). Không in khi hai bóng dính nhau khác màu, khi bóng bị nhổ ra, khi roller không hút, hoặc khi đang nhả bóng.
5. Đặt `BALL_PASS_MS` = **median** (làm tròn lên tới 10 ms). Kiểm tra `max` < 1.5 × `BALL_PASS_MS`; nếu không, bóng chậm nhất sẽ bị đếm thành 2: tìm nguyên nhân bóng chậm (roller trượt, khe hẹp) hoặc tăng `BALL_PASS_MS` tới `max` / 1.4.
6. Đặt lại `LOG_BALL_PASS 0` khi thi (log tốn thời gian Serial và RAM). Việc đo không làm thay đổi cách robot đếm hay hút bóng.

Ghi chú:
- Nếu lỡ đưa hai bóng cùng màu dính nhau, dòng đó ghi khoảng gấp đôi; trung vị bỏ qua được một vài dòng như vậy.
- 9 số gần nhất được giữ qua lần reset trận (SELECT + START), mất khi tắt nguồn.
- Trình mô phỏng: trong tab "Mã robot" đặt `LOG_BALL_PASS: true`, nạp lại, hút bóng: cổ hút mô phỏng giữ bóng 120 ms, log in khoảng 121 ms.
- Sau đó kiểm tra bằng log `count was N off` mỗi lần nhả hết phễu (xem [error-handling.md](error-handling.md)): không còn lệch là đạt.
