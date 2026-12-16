# Cảm biến của robot

Mọi cảm biến robot dùng được, robot làm gì với từng cái, cái nào nên lắp trước, và cách thử trong trình mô phỏng trước khi mua.

**Trước khi lắp bất cứ cảm biến tuỳ chọn nào:** hỏi BTC xem có được lắp thêm cảm biến không. Luật chỉ giới hạn động cơ, servo, pin và tay cầm, nhưng chưa nói rõ về cảm biến (câu hỏi đang mở trong `MEMORY.md`).

Mọi cảm biến tuỳ chọn đều có cờ `HAS_*` trong `firmware/robot/config.h`, mặc định **0** (không lắp). Robot không có cảm biến nào thì vẫn chạy đủ, chỉ dùng thời gian thay cho cảm biến. Cảm biến mất giữa trận (dây lỏng) thì robot tự quay về cách chạy không có nó.

## 1. Danh sách

| Cảm biến | Cờ | Robot làm gì với nó | Trạng thái |
|---|---|---|---|
| Cảm biến màu TCS34725 ở cổ hút | `HAS_COLOUR_SENSOR` | Lọc màu khi hút, nhả đúng màu, đếm bóng | **Đã chọn** (`config.h` 1) |
| Công tắc trong móc leo | `HAS_HOOK_SWITCH` | Tời chỉ kéo khi móc đã vào thanh; tự leo dừng khi móc tuột | **Đã chọn** (`config.h` 1) |
| Cảm biến tia IR ở miệng phễu | `HAS_HOPPER_BEAM` | Đếm bóng chính xác | Chờ quyết định |
| Cảm biến khoảng cách VL53L0X phía trước | `HAS_DISTANCE` | Giữ R3: tự tới núi, dừng đúng khoảng cách, nhả bóng; nhả theo bậc | Chờ quyết định |
| Hai cảm biến vạch IR dưới góc trước | `HAS_LINE_SENSORS` | R3 căn thẳng theo vạch trước núi | Chờ quyết định |
| Con quay MPU6050 | `HAS_IMU` | Lái theo sân, giữ hướng, tự leo chờ hết đung đưa | Chờ quyết định |
| Công tắc đỉnh cột leo | `HAS_LIFT_LIMIT` | Tời dừng ở đỉnh | Chờ quyết định |
| Công tắc cuối thanh | `HAS_TRAVERSE_END` | Trượt dừng ở cuối thanh | Chờ quyết định |
| Màn hình OLED | `HAS_DISPLAY` | 4 dòng trạng thái | Chờ quyết định |
| Cầu phân áp đo pin (chỉ Mega) | `HAS_BATTERY_SENSE` | Đo pin, cảnh báo pin yếu | Chờ quyết định |
| Thanh nối nghiêng máng (cơ khí, không phải cảm biến) | `HAS_CHUTE_TILT` | Đứng yên: cần phải lên/xuống nghiêng máng nhả, nhắm Slot ([layout.md](layout.md) mục 5) | Chờ quyết định · **mới** |
| **Cảm biến khoảng cách thứ hai** VL53L0X | `HAS_DISTANCE2` | R3 tự **xoay vuông góc** với mặt núi trước khi nhả | Chờ quyết định · **mới** |
| **Mạch đo dòng và áp** INA219 | `HAS_POWER_MONITOR` | Đo pin (cả ThingBot); **tời kẹt thì tự dừng** | Chờ quyết định · **mới** |
| **Cảm biến vạch trên móc** + vạch dán trên thanh | `HAS_BAR_MARK` | Tự leo **dừng ngay khi móc vào vùng Nước** | Chờ quyết định · **mới** |

**Chưa quyết định lắp linh kiện nào ngoài hai cái đã chọn.** Đội quyết định sau khi (1) thử trong trình mô phỏng (mục 4) và (2) hỏi BTC linh kiện đó có được phép không (câu hỏi trong `MEMORY.md`). Quyết định xong thì đặt cờ trong `config.h` thành 1: mục đó tự chuyển sang **đã chọn** trong trình mô phỏng.

Ba cảm biến **mới** (đề xuất) đã có đủ code (firmware, trình mô phỏng, test) nhưng **chưa từng chạy trên phần cứng thật**.

## 2. Nên lắp cái nào trước

Thứ tự theo số điểm mang lại, đo bằng bài đo trong trình mô phỏng (`sim/test/bench`, xem [build-deploy-test.md](build-deploy-test.md) mục 8). Bài đo: 18 lần giữ R3 trước núi, robot đứng lệch ngang và lệch hướng tới 5°.

| Cảm biến ở mặt trước | Bóng đúng Slot: mô hình cũ (bóng luôn rơi cách mặt trước 190 mm) | Bóng đúng Slot: máng nhả mặc định (tính đường bay) | Thời gian mỗi lần |
|---|---|---|---|
| Chỉ một cảm biến khoảng cách | 84 % | 100 % | 2.59 s |
| + hai cảm biến vạch | 98 % | 100 % | 2.71 s |
| + cảm biến khoảng cách thứ hai | **100 %** | 100 % | 2.69 s |

**Kết quả phụ thuộc thiết kế máng nhả.** Với mô hình cũ, robot lệch 5° là bóng hụt xuống Slot dưới. Với máng nhả mặc định ([layout.md](layout.md) mục 5) dải Slot 3 rộng 79 mm, lệch tới 5° vẫn trúng, nên cảm biến căn thẳng không thêm điểm trong bài đo này. Máng thiết kế khác (dải hẹp hơn) hoặc robot lệch nhiều hơn thì cảm biến căn thẳng lại có ích. Khi đã có kích thước núi thật và máng thật: chạy lại `node sim/test/bench/run.js HAS_LINE_SENSORS=false,true HAS_DISTANCE2=false,true` trước khi mua.

Lý do cảm biến căn thẳng có ích: một cảm biến khoảng cách chỉ đo được khoảng cách, không biết robot đang lệch.

1. **Cảm biến khoảng cách** (`HAS_DISTANCE`): nền của macro R3. Không có nó thì R3 không tới núi được.
2. **Cảm biến khoảng cách thứ hai** (`HAS_DISTANCE2`): sửa lỗi đứng lệch, **không cần vạch trên sân**. Nên chọn cái này nếu sân thật không có vạch rõ trước núi.
3. **Hai cảm biến vạch** (`HAS_LINE_SENSORS`): cũng sửa lỗi đứng lệch (98 % với mô hình cũ), rẻ hơn, nhưng **chỉ dùng được nếu sân có vạch** trước núi, và phải chỉnh biến trở theo sân.
4. **INA219** (`HAS_POWER_MONITOR`): an toàn khi leo (tời kẹt ở đỉnh kéo ~2.5 A, có thể làm board khởi động lại) và là cách duy nhất để ThingBot biết điện áp pin.
5. **Cảm biến vạch trên móc** (`HAS_BAR_MARK`): tự leo dừng đúng vùng Nước thay vì trượt theo thời gian. Lắp khi đã có thanh và móc thật.

## 3. Ba cảm biến đề xuất

### 3.1 Cảm biến khoảng cách thứ hai (`HAS_DISTANCE2`)

**Linh kiện:** thêm một module VL53L0X (giống cái thứ nhất).

**Lắp:** hai cảm biến ở mặt trước, cùng độ cao, **cách nhau khoảng 120 mm** (đối xứng qua tâm robot): cái thứ nhất (`HAS_DISTANCE`) bên **trái**, cái thứ hai bên **phải**. Cả hai nhìn thẳng ra trước. Cách nhau càng xa thì đo độ lệch càng chính xác, nhưng cả hai phải cùng nhìn thấy mặt núi (núi rộng 400 mm).

**Đi dây:** cả hai cảm biến cùng bus I²C. Hai VL53L0X lúc bật nguồn cùng địa chỉ 0x29, nên chân **XSHUT** của cái thứ hai phải nối vào robot: robot tắt cái thứ hai, đổi địa chỉ cái thứ nhất sang 0x30, bật cái thứ hai rồi đổi nó sang 0x31.

| Board | XSHUT của cảm biến thứ hai |
|---|---|
| Mega | chân **39** (`DIST2_XSHUT_PIN` trong `boards/mega.cpp`) |
| ThingBot | chân **P4** của module PCF8574 (cùng module với cảm biến vạch, `LINE_EXP_ADDR`) |

**Robot làm gì:** khi giữ R3, robot lấy trung bình hai khoảng cách để biết còn bao xa, và lấy hiệu hai khoảng cách để biết đang lệch bao nhiêu. Nó vừa tiến vừa xoay cho tới khi hai số bằng nhau (lệch không quá `DIST2_TOL_MM` = 4 mm, khoảng 2°), **chỉ nhả khi đã vuông góc**. Đã tới đúng khoảng cách mà còn lệch thì xoay tại chỗ.
- Một cảm biến nhìn ra ngoài mép núi (hai số chênh hơn `DIST2_MAX_SKEW_MM` = 60 mm): không xoay, dùng số gần hơn.
- Một cảm biến hỏng: robot chạy bằng cái còn lại, như khi chỉ có một cảm biến.

**Cài đặt:** `DIST2_KP`, `DIST2_MAX_W`, `DIST2_TOL_MM`, `DIST2_MAX_SKEW_MM` (xem [quick-config.md](quick-config.md)). Cần cài thư viện **VL53L0X** (Pololu) như cảm biến thứ nhất.

### 3.2 Mạch đo dòng và áp INA219 (`HAS_POWER_MONITOR`)

**Linh kiện:** module INA219 (có điện trở shunt R100 = 0.1 Ω, đo tới ±3.2 A).

**Đi dây:**
- I²C: SDA, SCL, VCC 3.3 V (ThingBot) hoặc 5 V (Mega), GND.
- **Hàn cầu A0** trên module để có địa chỉ **0x41** (`POWER_MON_ADDR`). Địa chỉ mặc định 0x40 trùng với chip PCA9685 của ThingBot.
- Đo **dòng và áp**: dây + của pin đi **qua** VIN+ → VIN− rồi mới vào board.
- Chỉ đo **áp** (an toàn với luật hơn, xem dưới): nối VIN− vào dây + của pin, không cắt dây. Khi đó dòng luôn đọc ≈ 0 và chức năng dừng tời kẹt không hoạt động.

**Robot làm gì:**
- **Đo pin**: ThingBot không có chân đo pin, nên đây là cách duy nhất để màn hình hiện điện áp pin và robot cảnh báo pin yếu (như `HAS_BATTERY_SENSE` trên Mega). Trên Mega, INA219 thay cho cầu phân áp.
- **Tời kẹt thì dừng**: khi robot đã treo (bánh bị khoá), tời đang kéo mà dòng tổng vượt `WINCH_STALL_A` (2.0 A) liền `WINCH_STALL_MS` (0.3 s), robot coi là tời đã kẹt ở đỉnh. Tời dừng như khi chạm công tắc đỉnh, log `climb: winch stalled (2.8 A), stopped`, màn hình dòng 3 hiện `stl`. Bấm ↑ lần nữa là thử kéo tiếp (còn kẹt thì lại dừng sau 0.3 s). Đang tự leo thì bước kéo tời kết thúc. Robot còn đứng trên sàn thì bỏ qua (bánh cũng kéo dòng).

**Lưu ý luật:** luật yêu cầu pin nối **trực tiếp** vào ThingBot. Mắc INA219 nối tiếp với pin có thể bị coi là sai luật: hỏi BTC trước. Cách chỉ đo áp (không cắt dây) không thay đổi đường điện.

### 3.3 Cảm biến vạch trên móc (`HAS_BAR_MARK`)

**Linh kiện:** một module IR phản xạ (TCRT5000, giống cảm biến vạch dưới sàn) và một mẩu băng dính có màu khác thanh.

**Lắp:**
- Module gắn trên cụm móc, nhìn xuống (hoặc nhìn ngang) vào thanh, cách thanh 5–10 mm.
- Dán băng dính quanh thanh, **ngay trong vùng Nước**: khoảng 40 mm sau vạch chia Đất/Nước. Băng rộng ít nhất **20 mm** (robot đọc cảm biến mỗi 20 ms). Sáng trên thanh tối: `BAR_MARK_ACTIVE_LOW` = `true`; tối trên thanh sáng: `false`. Chỉnh biến trở của module trên thanh thật.

**Đi dây:**

| Board | Chân ra của module |
|---|---|
| Mega | chân **40** (`BAR_MARK_PIN` trong `boards/mega.cpp`) |
| ThingBot | chân **P5** của module PCF8574 |

**Robot làm gì:**
- Đang trượt về phía cuối thanh mà thấy vạch: robot biết móc **đã vào vùng Nước**. Tay cầm rung ngắn, log `climb: bar mark, hook in Water`, màn hình dòng 3 có thêm `W`.
- **Tự leo dừng ngay ở vạch** (log `auto-climb: done, in Water (bar mark)`) thay vì trượt đủ `AUTO_TRAVERSE_MS`.
- Trượt tay thì vẫn đi tiếp (người lái quyết định).
- Lùi qua vạch: `hook back in Land`, mất chữ `W`.
- Không thấy vạch (băng bong, cảm biến lệch): tự leo trượt theo thời gian như khi không có cảm biến.
- Board khởi động lại khi đang treo: robot quên là đã qua vạch; START tự leo sẽ trượt theo thời gian hoặc tới công tắc cuối thanh.

## 4. Thử trong trình mô phỏng

Trình mô phỏng có **đủ mọi cảm biến**; chương trình robot quyết định dùng cái nào (`cfg.HAS_*`, giống `config.h`).

1. Mở `sim/index.html`, tab **Cài đặt trận**, mục **Linh kiện của robot (bật/tắt cảm biến)**.
2. Mục này có **mọi** linh kiện tuỳ chọn của `config.h`. Nhãn: **đã chọn** (`config.h` là 1), **chờ quyết định** (chưa quyết định lắp), **mới** (ba cảm biến ở mục 3, chưa chạy trên phần cứng).
3. Tích hoặc bỏ tích từng linh kiện; robot nạp lại chương trình ngay (như khởi động lại). Ba nút nhanh:
   - **Bật tất cả**: robot có mọi linh kiện, để xem tất cả cùng chạy.
   - **Như config.h (robot thật)**: chỉ các linh kiện đã chọn, giống robot đang có.
   - **Mặc định trình mô phỏng**: như khi mới mở trang.
   So sánh "Như config.h" với "Bật tất cả" (hoặc bật từng cái) để thấy mỗi linh kiện đem lại gì.
4. Chơi thử:
   - `HAS_DISTANCE2`: đứng **lệch** trước núi, giữ R3 (phím <kbd>X</kbd>): robot xoay thẳng rồi mới nhả.
   - `HAS_POWER_MONITOR`: ô **Leo** hiện dòng điện (A). Leo bằng tay, giữ ↑ quá đỉnh: tời dừng khi dòng vượt 2 A. Bỏ tích **Công tắc đỉnh cột leo** để thấy rõ (có công tắc đỉnh thì tời dừng trước khi kẹt).
   - `HAS_BAR_MARK`: vạch trắng hiện trên mỗi thanh leo. Tự leo (START trong chế độ leo) dừng ở vạch.
5. Muốn đo bằng số: `node sim/test/bench/run.js HAS_DISTANCE2=false,true` ([build-deploy-test.md](build-deploy-test.md) mục 8). Kịch bản chạy cả trận với ba cảm biến đề xuất: `node sim/test/e2e/run.js sensors`.

Tích trong trang chỉ đổi chương trình trong trình duyệt. Robot thật dùng `config.h`.

## 5. Mua gì

| Cảm biến | Linh kiện | Số lượng |
|---|---|---|
| Cảm biến khoảng cách thứ hai | Module VL53L0X (GY-530 hoặc tương tự) có chân XSHUT | 1 |
| Đo dòng và áp | Module INA219 (shunt R100) | 1 |
| Vạch trên móc | Module TCRT5000 có chân ra số (DO) + băng dính trắng hoặc đen | 1 |
| ThingBot: thêm chân | Module mở rộng PCF8574 (nếu chưa có cho cảm biến vạch) | 1 |

Trên ThingBot chỉ dùng module chịu được logic 3.3 V (hoặc có mạch ổn áp và chuyển mức): chân ESP32-C3 không chịu được 5 V.
