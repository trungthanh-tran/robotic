# Build, nạp code và chạy thử trong trình mô phỏng

Hướng dẫn từng bước cho người nạp code. Chi tiết (đi dây, bảng chân, thư viện, `arduino-cli`) nằm trong [../firmware/README.md](../firmware/README.md); ở đây là thứ tự làm và các bước kiểm tra.

Mọi thứ chạy trên máy của đội, không cần mạng (trừ lúc cài thư viện và font chữ của trang mô phỏng). **Không** đưa trình mô phỏng hay tài liệu lên trang web hay dịch vụ lưu trữ nào.

## 1. Chuẩn bị máy (một lần)

| Cần | Để làm gì | Ghi chú |
|---|---|---|
| Git | lấy code | Trên Windows cài Git for Windows: có luôn **Git Bash** để chạy các script `.sh` |
| Node.js (bản LTS) | dựng trang mô phỏng, test bản JS | `node --version` phải chạy được |
| g++ (MinGW-w64 trên Windows) | test firmware trên máy tính | `g++ --version` phải chạy được |
| Arduino IDE 2 | nạp code lên board | Thư viện: xem [firmware/README.md](../firmware/README.md#nạp-code-lên-arduino-mega) |
| Microsoft Edge hoặc Chrome | mở trình mô phỏng, chạy test e2e | Edge có sẵn trên Windows |

```sh
git clone git@github.com:trungthanh-tran/robotic.git
cd robotic
```

## 2. Build và test trên máy tính

Chạy lệnh này **trước mỗi lần nạp code** và trước mỗi lần gộp code vào `main` (từ thư mục gốc, trong Git Bash):

```sh
bash firmware/test/run_all.sh --boards
```

Lệnh này làm 3 việc:
1. Biên dịch và chạy `firmware/test/host_test.cpp` (phần cứng giả) cho từng tuỳ chọn `HAS_*` / `LOG_*`, khi tắt cảm biến màu, khi tắt công tắc móc, và khi bật hết. Cảnh báo cũng tính là lỗi.
2. Dựng lại `sim/index.html` (`node sim/build.js`) và chạy `sim/test/fw_test.js`: cùng các test cho bản JavaScript.
3. (`--boards`) Biên dịch thử toàn bộ firmware cho Mega và ThingBot với header giả trong `firmware/test/stubs/`.

Mỗi bước in `ok` hoặc `FAIL`. **Dòng cuối phải là `ALL PASSED`.** Có `FAIL` thì không nạp: đọc dòng lỗi ngay phía trên.

`--boards` không dùng thư viện thật nên không biết code chiếm bao nhiêu RAM. Trước khi nạp bản mới lên Mega lần đầu, nên biên dịch thêm bằng Arduino IDE (bấm **Verify**) hoặc `arduino-cli` ([firmware/README.md](../firmware/README.md#biên-dịch-với-thư-viện-thật-arduino-cli-tuỳ-chọn)) và xem dòng `Global variables use …`: trên Mega nên dưới khoảng **75 %**.

## 3. Chọn board và linh kiện (`firmware/robot/config.h`)

1. Board: `#define BOARD BOARD_MEGA` (mặc định) hoặc `BOARD_THINGBOT`.
2. Linh kiện đã lắp: chỉ bật (`1`) cờ `HAS_*` của những gì **thật sự có trên robot** (`HAS_COLOUR_SENSOR`, `HAS_HOOK_SWITCH`, `HAS_HOPPER_BEAM`, `HAS_IMU`, `HAS_DISTANCE`, `HAS_DISPLAY`, `HAS_LINE_SENSORS`, `HAS_LIFT_LIMIT`, `HAS_TRAVERSE_END`…). Bật cờ mà chưa lắp linh kiện thì robot đọc giá trị rác.
3. Các giá trị chỉnh (tốc độ, góc servo, thời gian): xem [quick-config.md](quick-config.md).
4. Sửa `config.h` xong: chạy lại bước 2.

## 4. Nạp code lên board

### Arduino Mega 2560
1. Mở `firmware/robot/robot.ino` trong Arduino IDE (giữ nguyên cả thư mục `firmware/robot/`).
2. *Tools → Board → Arduino Mega or Mega 2560*, chọn cổng COM.
3. Bấm **Upload**.

### ThingBot (ESP32-C3)
1. Cài core **esp32** và thư viện PS2X bản chạy trên ESP32 (xem [firmware/README.md](../firmware/README.md#chuyển-sang-thingbot)).
2. `config.h`: `#define BOARD BOARD_THINGBOT`.
3. *Tools → Board → ESP32C3 Dev Module*, *USB CDC On Boot → Enabled*, chọn cổng, **Upload**.

Nếu Upload báo không thấy board: thử cáp USB khác (nhiều cáp chỉ có dây sạc), rồi chọn lại cổng COM.

## 5. Kiểm tra sau khi nạp (trên bàn, kê robot cho bánh không chạm bàn)

1. Mở **Serial Monitor**, 115200 baud. Phải thấy:
   - `board: Arduino Mega 2560` hoặc `board: ThingBot`;
   - không có dòng `... not found` cho linh kiện đã bật (`PCA9685 not found`, cảm biến màu, IMU…);
   - dòng `RESET CAUSE: ...` (ThingBot) cho biết vì sao board vừa khởi động.
2. Bật tay cầm PS2. Đẩy cần trái lên: cả 4 bánh quay tiến. Bánh nào quay ngược thì sửa `MOTOR_INVERT`; bánh nào ở sai góc thì đổi dây cắm.
3. Thử lần lượt: R1 (con lăn hút), R2 (cổng nhả), △ / ✕ (tay cờ), L2+R2 (chế độ leo), rồi ↑ (tời chỉ quay lên). Mỗi nút làm gì: [driver-guide.md](driver-guide.md).
4. Rút tay cầm (hoặc tắt tay cầm): mọi động cơ phải dừng trong khoảng 0.1 s.
5. Nếu có màn hình (`HAS_DISPLAY 1`): 4 dòng trạng thái hiện lên, dòng 2 là số bóng (`hop 0 ...`).
6. **Reset trước khi thi đấu:** đồng hồ trận đã chạy từ lần chạm cần đầu tiên và được lưu lại qua lần tắt nguồn. **Giữ SELECT + START 2 giây** để xoá (log `reset`). Chỉ tắt/bật nguồn thì **không** đủ: robot sẽ chạy tiếp đồng hồ cũ và rung 3 nhịp.

Có lỗi khi kiểm tra: tra [error-handling.md](error-handling.md) theo dòng log.

## 6. Chạy thử trong trình mô phỏng (bằng tay)

Trình mô phỏng chạy **cùng logic** với firmware (bản JavaScript, cùng tên tính năng), trên sân **3D**. Hình nhìn từ trên chỉ còn dùng khi trình duyệt không vẽ được 3D (không có WebGL).

### Mở trang
1. Nếu vừa sửa code: `node sim/build.js` (bước 2 cũng làm việc này).
2. Mở file `sim/index.html` bằng Edge hoặc Chrome (nhấp đúp, hoặc kéo file vào trình duyệt). Không cần máy chủ web.

Sửa trang thì sửa `sim/simulator.html`, **không** sửa `sim/index.html` (file này được tạo lại mỗi lần build).

### Chơi một trận
Trang có 4 tab: **Trận đấu** (đồng hồ, nút trận, điểm, trạng thái robot, góc camera), **Cài đặt trận**, **Máng nhả**, **Mã robot**. Dòng **Cài đặt:** dưới các nút của tab Trận đấu luôn cho biết robot đang dùng gì: profile, màu mục tiêu, lọc màu, số bóng / cỡ bóng của sân, số linh kiện tuỳ chọn đang lắp.

1. Trước trận (tuỳ chọn): mở tab **Cài đặt trận**, bấm **Profile**, **Màu mục tiêu**, **Khi hút bóng** (Lọc màu / Gom hết). Trang bấm giúp nút SW trên board (menu cài đặt của robot) đến khi robot nhận đúng; dòng cuối màn hình robot hiện menu trong lúc đó. Chỉ đổi được khi robot đang chờ trận; trận bắt đầu thì các nút bị khoá (đổi màu bằng SELECT, lọc màu bằng D-pad ←). Vẫn dùng được cách cũ: **Enter** + **I / O / K / U** (profile 0–3), hoặc phím **M** / nút **Nút SW (menu)**.
2. Bấm **Bắt đầu trận** (hoặc phím **G**): 10 s chuẩn bị (máy phát bóng rải bóng, robot đứng yên), rồi 3:00 thi đấu.
3. Lái tay (khi **không** bật **Tự chơi**): **tay PS2 trên màn hình** hiện ở dưới sân 3D, giống tay PS2 thật: L1/L2/R1/R2 ở trên, D-pad bên trái, △ ○ ✕ □ bên phải, hai cần ở giữa, SELECT / START / L2+R2 ở giữa, L3 / R3 dưới hai cần. Kéo cần bằng chuột hoặc ngón tay, giữ nút để bấm giữ (điện thoại / máy tính bảng: bấm nhiều nút cùng lúc bằng nhiều ngón). Nút **L2+R2** bấm cả hai một lần (vào / thoát chế độ leo). Nút **Ẩn** cất tay PS2, nút **🎮 Tay PS2** ở góc dưới mở lại. Bật **Tự chơi** thì tay PS2 tự ẩn. Bàn phím và tay cầm USB cắm vào máy chạy cùng lúc; danh sách phím ở mục **Điều khiển** trong tab **Trận đấu**; những phím hay dùng:

| Phím | Nút PS2 | Việc |
|---|---|---|
| W A S D / Q E | cần trái / cần phải | chạy / xoay |
| Shift | L1 | chậm 30 % |
| Space | R1 | bật/tắt hút bóng |
| F (giữ) | R2 | nhả bóng đúng màu |
| J (giữ) | L2 | xả bóng sai màu |
| C | SELECT | đổi màu mục tiêu |
| Enter | START | nhả hết bóng đúng màu / tự leo |
| X (giữ) | R3 | tự tới núi và nhả bóng |
| Y / H (khi đứng yên) | cần phải lên / xuống | nghiêng máng nhả: Y thoải hơn (bóng đi xa, Slot cao), H dốc hơn (bóng rơi gần). Ô **Máng** ở bảng trạng thái ghi góc và Slot dự đoán; trên sân có vạch nét đứt tới chỗ bóng sẽ rơi |
| I / K / O | △ / ✕ / ○ | tay lên / cắm cờ / thu tay |
| T | L2 + R2 | chế độ leo |

### Tự chơi
Nút **Tự chơi** (cạnh **Bắt đầu trận**) cho trang tự lái robot cả trận, để xem chiến thuật của profile đang chọn mà không cần lái:
- Nếu trận chưa bắt đầu, nút tự bắt đầu trận; khi đang tạm dừng thì chạy tiếp.
- Trang bấm đúng các nút PS2 như người lái (R1 hút, R2/L2 nhả ở Fire Zone, R3 nhả ở núi, L2 + R2 rồi START để tự leo), nên chương trình robot **không đổi gì**. Phím và tay cầm bị bỏ qua khi đang tự chơi.
- Profile cần bóng cam (P1, P0) gom cam rồi nhả ở Fire Zone **gần hơn**; profile gom hết (P2) đưa bóng xanh lên núi và xả cam ở Fire Zone. Số bóng mỗi chuyến, độ dài một lượt gom và lúc đi leo được dò bằng `sim/test/tune` (P0/P1/P3: tối đa 11 bóng, lượt gom tối đa 62 s; P2: 11 bóng, lượt gom 20 s); lúc 2:40 robot đi tới thanh leo.
- Khi gom, robot không đi vào Fire Zone (để không hút lại bóng cam đã ghi điểm). Trước khi tới Fire Zone hoặc thanh leo, robot tắt hút (bấm R1), để không nhả bóng xanh gặp trên đường vào Fire Zone; nhả xong thì lùi ra theo cạnh sân.
- Hết bóng để gom thì robot cắm cờ lên núi dưới (✕), rồi đi leo sớm.
- Dòng dưới hàng nút cho biết robot đang làm gì; nhật ký ghi `auto: ...`. Bấm **Dừng tự chơi** (hoặc dựng sân mới) để lái tay lại.

Tự chơi chỉ để xem và thử, không phải chương trình tự hành của robot thật.

Các số kế hoạch của Tự chơi (khi nào đi leo, bao nhiêu bóng mỗi chuyến, ...) được dò bằng cách chơi hàng trăm trận trong Node, không cần trình duyệt: xem `sim/test/tune/README.md`. Cuối mỗi trận Tự chơi, log ghi một dòng `auto time: ...`: số giây cho từng việc (gom, nhả, cắm cờ, leo, treo chờ) và điểm mỗi việc mang lại.
| ↑ / ← → | D-pad | kéo tời / trượt dọc thanh (khi leo) |
| C + Enter (giữ 2 s) | SELECT + START | đặt lại trận |
| P / R | | tạm dừng / đặt lại sân |

4. Theo dõi ở bảng bên phải: đồng hồ, điểm và công thức tính, **Phễu: thực tế · robot đếm** (hai số phải gần nhau), màu mục tiêu, trạng thái leo, và **Màn hình robot** (giống màn OLED thật).

### Thử lỗi giữa trận
Các nút này giả lập sự cố để xem robot xử lý thế nào (so với [edge-cases.md](edge-cases.md)):

| Nút | Giả lập | Robot phải |
|---|---|---|
| **Rút tay PS2** | mất tín hiệu tay cầm | dừng mọi động cơ sau 100 ms; cắm lại thì lái tiếp |
| **Sụt áp** | board khởi động lại (tắt 1 s) | rung 3 nhịp, chạy tiếp đồng hồ trận, nhớ profile, số bóng, trạng thái treo |
| **Hỏng cảm biến màu** | cảm biến màu ngừng trả lời | chuyển sang nhả hết theo thời gian, màn hình `hop ?` hoặc số không có màu |
| **Nút SW (menu)** | nút trên board | trước trận: nhấn nhanh = mục tiếp theo, giữ 0.7 s = đổi giá trị |

### Bật/tắt linh kiện (mục **Linh kiện của robot**)
Trong tab **Cài đặt trận**, mục **Linh kiện của robot (bật/tắt cảm biến)**: có **mọi** cờ `HAS_*` của `config.h`, mỗi ô một linh kiện. Tích / bỏ tích là robot nạp lại chương trình ngay (như khởi động lại). Cũng có thể **kéo thả**: kéo một linh kiện trong danh sách thả vào robot trên sân 3D để lắp, thả ra sân (chỗ không có robot) để tháo; lúc kéo, robot được khoanh xanh (thả là lắp) hoặc đỏ (thả là tháo). Mỗi linh kiện đang lắp hiện trên robot 3D đúng chỗ lắp ở [layout.md](layout.md) / [sensors.md](sensors.md) (vẽ to hơn thật khoảng 1,5 lần cho dễ thấy; màn OLED hiện đúng chữ của màn hình robot). Nhãn **đã chọn** = `config.h` là 1; **chờ quyết định** = đội chưa quyết định lắp (quyết định sau khi thử ở đây và hỏi BTC); **mới** = cảm biến đề xuất chưa chạy trên phần cứng (cảm biến khoảng cách thứ hai, đo dòng INA219, vạch trên thanh). Nút nhanh: **Bật tất cả**, **Như config.h (robot thật)**, **Mặc định trình mô phỏng**. Bật vạch trên thanh thì sân vẽ thêm vạch trên các thanh leo. Chi tiết từng cảm biến: [sensors.md](sensors.md).

### Quay video (nút **Quay video**)
- Bấm **⏺ Quay video** (tab **Trận đấu**), hoặc phím **B**, để bắt đầu quay. Nút chuyển sang đỏ và hiện **⏹ Dừng quay m:ss**.
- Video ghi sân 3D theo góc camera đang chọn (đổi góc giữa chừng thì video đổi theo; tay PS2 trên màn hình không vào video). Góc trên bên trái có đồng hồ trận, giai đoạn và điểm.
- Bấm nút lần nữa (hoặc **B**) để dừng: trình duyệt tải về file `robot-sim-<ngày>-<giờ>.webm` (1280 × 720, 30 khung/giây, khoảng 2 MB mỗi 10 giây).
- Video chỉ được ghi và lưu trên máy này, không gửi đi đâu.
- Cần Edge, Chrome hoặc Firefox mới. Trình duyệt không quay được thì nút hiện lý do khi rê chuột vào. Tab trình duyệt bị ẩn thì trang ngừng vẽ, video cũng dừng theo.

### Cài đặt sân (mục **Cài đặt sân**)
Trong tab **Cài đặt trận**, mục **Cài đặt sân (số bóng, kích thước bóng)** để đổi cài đặt chung của sân:

| | Mặc định (luật) | Khoảng cho phép |
|---|---|---|
| Bóng cam | 100 | 0–400 |
| Bóng xanh | 200 | 0–400 |
| Đường kính bóng cam | 40 mm | 30–50 mm |
| Đường kính bóng xanh | 40 mm | 30–50 mm |

- Bấm **Áp dụng (đặt lại sân)**: cài đặt được lưu trong trình duyệt và sân được đặt lại. Bấm **Bắt đầu**: máng chia bóng thả đúng số bóng đã đặt, mọi bóng ra hết trong 3 s.
- Mỗi màu bóng có đường kính riêng (bóng cam và bóng xanh có thể khác cỡ). Mỗi quả bóng dùng đúng cỡ của màu nó:
  - kích thước bóng trong 3D;
  - va chạm giữa các bóng (hai bóng khác cỡ chạm nhau khi tâm cách nhau bằng tổng hai bán kính), với tường, núi và robot;
  - đường bay của bóng từ máng nhả (bóng nhả ra bay theo cỡ của nó). Thiết kế máng ở tab **Máng nhả** và khoảng cách nhả đề xuất tính theo **bóng xanh** (bóng lên núi);
  - sức chứa mỗi Slot và bậc trang trí: mỗi bậc là một vòng dài cố định (đủ cho 22 / 12 / 8 bóng 40 mm ở Slot 1/2/3, 20 bóng ở bậc trang trí); bóng xếp trên vòng tới khi tổng đường kính hết chỗ. Ví dụ bóng xanh 48 mm: Slot 1/2/3 chứa 18 / 10 / 6 bóng xanh, bậc trang trí 16; bóng 40 mm: 22 / 12 / 8 và 20. Bóng lẫn hai cỡ thì tính theo tổng đường kính.
- **Mặc định** trả về như luật. Dòng dưới các nút cho biết cài đặt đang dùng và sức chứa các Slot (theo từng màu khi hai cỡ khác nhau).
- Đây là cài đặt của trang, không phải của robot: chương trình robot (`config.h`) không đổi. Robot thật vẫn phải chỉnh theo bóng thật (cổ hút ≈ đường kính + 4 mm, `BALL_PASS_MS`, khoảng cách nhả).

### Thiết kế máng nhả (tab **Máng nhả**)
Kéo các thanh trượt (độ cao mép máng, máng thò ra trước, độ dốc, bóng lăn từ cao bao nhiêu): hình nhìn ngang vẽ đường bay của bóng lên núi, bảng cho dải khoảng cách của từng Slot và đề xuất `APPROACH_TARGET_MM` / `APPROACH_SLOT2_MM` / `APPROACH_SLOT1_MM`. Nút **Áp dụng khoảng cách nhả vào chương trình** ghi ba số đó vào chương trình trong trang. Mọi lần nhả bóng trong trận đều dùng thiết kế đang chọn. Chi tiết: [layout.md](layout.md) mục 5.

### Sân 3D
Sân luôn vẽ 3D. Trên sân có đồng hồ, điểm và việc Tự chơi đang làm (**G** bắt đầu trận, **P** tạm dừng). Khi lắp thanh nối nghiêng máng (`HAS_CHUTE_TILT`), một vòng tròn trước robot cho biết bóng sẽ rơi ở đâu nếu nhả bây giờ, màu theo Slot.
- Góc camera: **Lái xe** (sau robot, nhìn về phía trước), **Theo robot**, **Ngang robot** (thấp, bên hông robot), **Toàn sân**, **Từ trên**, **Thanh leo**. Phím **V**: góc tiếp theo. Kéo chuột để xoay, lăn chuột để phóng to / thu nhỏ.
- **Toàn màn hình**: sân 3D chiếm cả màn hình, đồng hồ và điểm hiện trên sân; **Esc** để thoát.
- Bóng nhả qua máng được vẽ bay: lăn xuống máng, bay theo đường tính ở tab **Máng nhả**, rồi lăn vào chỗ trên bậc núi, kèm vệt mờ của đường bay; điểm vẫn tính ngay lúc nhả, hình bay chỉ phát lại.
- Vật lý vẫn tính trên mặt phẳng như hình nhìn từ trên (bóng không nảy lên cao); độ cao núi, thanh leo và tường lấy từ luật và mô hình 3D sân. Hình núi (bo tròn không đều, mỗi núi xoay một kiểu) và vị trí lỗ cờ lấy từ mô hình 3D sân bản 17/12/2026; va chạm, cảm biến khoảng cách và chỗ bóng nằm trên bậc đều theo đúng đường viền đó. Thư viện three.js (r149, giấy phép MIT, `sim/vendor/`) nằm sẵn trong trang, không cần mạng. Cần trình duyệt có WebGL (Edge / Chrome bản mới); không có WebGL thì trang báo và tạm hiện sân nhìn từ trên.

### Sửa chương trình ngay trong trang (tab **Mã robot**)
- Ô lớn là chương trình robot (JavaScript, cùng tên với firmware C++). Sửa rồi bấm **Nạp vào robot** (Ctrl+S): robot khởi động lại với mã mới. Lỗi cú pháp hiện ngay dưới nút.
- Phần `cfg` ở đầu là các cài đặt như `config.h`. Ví dụ đổi `HAS_HOPPER_BEAM: true` hoặc `HAS_IMU: true` để thử linh kiện tuỳ chọn, rồi nạp lại.
- **Serial monitor** ở cuối tab: các dòng log giống hệt Serial Monitor của board thật.
- **Hoàn tác lần nạp** / **Khôi phục bản gốc**: quay về mã trước đó / mã gốc từ firmware.
- **Xuất Arduino C++**: xem các file firmware tương ứng.
- Sửa trong trang **không** lưu vào repo và **không** đổi code nạp lên board. Muốn giữ thay đổi: sửa trong `firmware/robot/src/...` **và** trong `sim/simulator.html` (phần `<script id="fw-default">`), thêm test, rồi chạy lại bước 2.

## 7. Chạy thử tự động cả trận (e2e)

Bộ lái tự động chơi trọn một trận 3:00 trong chính trang mô phỏng (Edge chạy ẩn) và kiểm tra: robot dừng ở 3:00, failsafe, số bóng đếm khớp phễu, màn hình khớp trạng thái, không lỗi JavaScript. Không nằm trong `run_all.sh`; chạy trước khi gộp một thay đổi lớn về hành vi trận đấu.

```sh
node sim/test/e2e/run.js               # mọi kịch bản (khoảng 3–4 phút)
node sim/test/e2e/run.js sower         # một kịch bản
E2E_VERBOSE=1 node sim/test/e2e/run.js # in thêm ghi chú: điểm, số đếm, log tự leo
```

Kịch bản `sensors` bật cả ba cảm biến đề xuất và kiểm tra: R3 tự xoay vuông góc, tời dừng khi kẹt, tự leo dừng ở vạch trên thanh.

Mỗi kịch bản in `ok` hoặc `FAIL` kèm lý do; dòng cuối phải là `all scenarios passed`. Danh sách kịch bản và cách thêm kịch bản mới: [../sim/test/e2e/README.md](../sim/test/e2e/README.md).

## 8. Đo và chọn giá trị cài đặt bằng trình mô phỏng (benchmark)

`sim/test/bench/run.js` chạy trình mô phỏng ẩn (như e2e) với nhiều bộ giá trị cài đặt, đo từng bộ rồi xếp hạng. Hiện có bài đo **tự tới núi (R3)**: 18 lần thử ở 6 mặt núi, 3 khoảng cách, lệch ngang và lệch hướng khác nhau, nửa số lần dùng R3 + ↓ (mỗi Slot một bóng). Đo: bóng rơi đúng Slot, số lần thất bại, thời gian tới điểm nhả, sai số khoảng cách, vượt đích.

```sh
node sim/test/bench/run.js                                        # bảng mặc định: APPROACH_KP x APPROACH_MAX x APPROACH_SETTLE_MS
node sim/test/bench/run.js APPROACH_KP=0.002,0.003 APPROACH_SETTLE_MS=150,300   # tự chọn giá trị (mọi tổ hợp)
node sim/test/bench/run.js HAS_LINE_SENSORS=false,true            # so sánh có / không có linh kiện
BENCH_JOBS=2 node sim/test/bench/run.js                           # số trình duyệt chạy cùng lúc (mặc định 4)
```

Bảng kết quả xếp bộ tốt nhất lên đầu, dòng `<- current` là giá trị đang dùng. Chỉ trang tạm bị sửa, repo không đổi; muốn dùng giá trị mới thì sửa **cả** `config.h` và `cfg` trong `sim/simulator.html`, rồi chạy lại bước 2 và bước 7.

**Giới hạn:** trình mô phỏng không có quán tính và bánh không có vùng chết, nên **không** chọn được `APPROACH_MIN` (lực nhỏ nhất làm động cơ TT quay) hay độ mạnh khi chạm núi (`APPROACH_MAX`). Giá trị chọn bằng benchmark là điểm khởi đầu; kiểm tra lại trên robot thật.

Kết quả lần đo 2026-12-10 (đã áp dụng): `APPROACH_KP` 0.002 → 0.003 và `APPROACH_SETTLE_MS` 300 → 150, mỗi lần tới núi nhanh hơn khoảng 0.5 s (3.08 s → 2.59 s), vẫn 0 lần thất bại. Có cảm biến vạch: 98 % bóng rơi đúng Slot (không có: 84 %, các lần trượt đều do robot đứng lệch hướng 5°). Lần đo sau khi có mô hình máng nhả (cùng ngày): mọi tổ hợp cảm biến đều 100 %, vì dải Slot 3 của máng mặc định rộng 79 mm (xem [sensors.md](sensors.md) mục 2). Số dưới đây là của mô hình cũ. Có hai cảm biến khoảng cách (`HAS_DISTANCE2=true`): 100 %, như nhau với `DIST2_KP` 0.005–0.02 và `DIST2_TOL_MM` 3–6, nên giữ mặc định. Bảng so sánh các cảm biến: [sensors.md](sensors.md).

## Tóm tắt: trước mỗi trận

1. `bash firmware/test/run_all.sh --boards` → `ALL PASSED`.
2. `config.h`: đúng board, đúng các cờ `HAS_*` đã lắp.
3. Upload, Serial Monitor: tên board đúng, không có `not found`.
4. Kiểm tra trên bàn: 4 bánh tiến, các servo, rút tay cầm thì dừng.
5. Giữ SELECT + START 2 s (xoá đồng hồ của lần thử).
6. Pin đầy (màn hình không hiện `!` sau số vôn), chọn profile.
