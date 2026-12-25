# Hướng dẫn người lái

## 1. Tay cầm PS2

Có hai chế độ: **bình thường** và **leo** (bật/tắt bằng L2 + R2 cùng lúc).

| Nút | Chế độ bình thường | Chế độ leo |
|---|---|---|
| Cần trái | lên/xuống = tiến/lùi, gạt ngang = **xoay** (lái một cần). Robot 4 bánh thường (mặc định) không đi ngang được. Bánh mecanum (`HAS_MECANUM 1`): gạt ngang = **đi ngang** | chạy (bị khoá khi robot đã treo) |
| Cần phải (trục X) | xoay | xoay |
| Cần phải (trục Y), **khi robot đứng yên** (cần trái thả) | **nghiêng máng nhả** (cần `HAS_CHUTE_TILT`): lên = máng thoải hơn, mép cao hơn, bóng bay **xa** hơn; xuống = máng dốc hơn, bóng rơi **gần** hơn. Góc giữ nguyên tới khi chỉnh lại (trận mới: như thiết kế). Đang chạy thì trục Y không làm gì | — |
| L3 (bấm cần trái xuống) | bật/tắt **lái theo sân** (chỉ khi có IMU và bánh mecanum `HAS_MECANUM 1`) | như bình thường |
| L1 (giữ) | chậm 30 % để căn chỉnh | chậm 30 % |
| R1 | bật/tắt hút bóng | bật/tắt hút bóng |
| R2 (giữ) | **nhả bóng đúng màu mục tiêu** (chỉ màu đó) | — |
| L2 (giữ) | **xả bóng sai màu** (chỉ màu không phải mục tiêu) | — |
| L2 + R2 | vào chế độ leo | thoát chế độ leo |
| SELECT | đổi màu mục tiêu Cam ↔ Xanh | thoát chế độ leo |
| START | nhả **hết** bóng đúng màu (không cần giữ) | **tự leo**: chờ móc vào thanh, kéo tời, chờ hết đung đưa, trượt dọc thanh (mục 1c) |
| △ / ✕ / ○ | tay cờ: dựng lên / cắm cờ / thu gọn | như bình thường |
| D-pad ↑ ↓ | chỉnh góc tay cờ ±2° (chỉ khi ở vị trí cắm cờ). **Khi đang giữ R3: ↓ = nhả theo bậc** (1 bóng Slot 1, 1 bóng Slot 2, còn lại Slot 3, xem mục 1b) | ↑ = kéo tời |
| D-pad ← | bật/tắt **lọc màu khi hút** (tắt = gom hết) | ← → = trượt dọc thanh (→ tự dừng ở cuối thanh nếu có công tắc cuối thanh) |
| D-pad → | **đặt hướng "phía trước"**: hướng robot đang quay mặt lúc bấm = hướng ra xa người lái (chỉ khi có IMU) | ← → = trượt dọc thanh |
| □ (giữ) | nhổ bóng ra (roller quay ngược hết tốc) | như bình thường |
| R3 (giữ, ấn cần phải xuống) | **tự tới núi và nhả bóng đúng màu** (cần cảm biến khoảng cách hoặc 2 cảm biến vạch, xem mục 1b) | bị chặn |

Không lắp cảm biến màu (`HAS_COLOUR_SENSOR 0`): robot gom hết mọi bóng; SELECT và D-pad ← không có tác dụng; R2, L2, START và R3 đều nhả **mọi** bóng (theo thời gian, khoảng 3 s, hoặc tới khi cảm biến tia đếm hết), nên chỉ nhả ở chỗ nhận được mọi màu.

Cảm biến màu hỏng giữa trận (log `colour sensor lost`, màn hình `hop ?`): robot tự làm y như trên, không cần nạp lại. Lọc màu tự bật lại khi cảm biến chạy tốt 2 s **và** phễu đã nhả hết (R2 / L2 / START xong một lần, hoặc đặt lại trận) mà chưa hút thêm (log `colour sensor back`).

Rung tay cầm:
- 1 lần rung dài lúc **còn 0:30**: đi leo ngay.
- Rung ngắt quãng **5 giây cuối**.
- Rung ngắn mỗi giây: phễu đầy, hút đã tự tắt.
- Rung 0.2 s mỗi 10 giây: pin yếu (chỉ khi robot đo được pin), màn hình hiện `!` sau số vôn.
- Rung mạnh khi chọn profile trước trận: đã nhận profile.
- Rung ngắn 0.3 s khi đang giữ R3: macro tự tới núi đã nhả xong.
- Rung ngắn 0.3 s trong chế độ leo: **tự leo xong**. Rung mạnh 0.6 s: **tự leo bị huỷ** (móc chưa vào hoặc tuột khỏi thanh), xem log.
- **3 nhịp rung ngay sau khi robot khởi động lại**: board vừa khởi động lại giữa trận (sụt áp) và đồng hồ trận đã được khôi phục, cùng profile, màu mục tiêu và lọc màu đã chọn. Lái tiếp bình thường: số bóng trong phễu và hút bật/tắt cũng được khôi phục (log `hopper restored`), R2 / R3 / START / L2 làm như trước khi sụt áp. Nếu màn hình hiện **`hop ?`** sau khởi động lại (log `hopper count lost at the restart`: bản ghi số bóng bị hỏng): robot không biết trong phễu có gì, hút **tắt** (bấm R1 nếu cần); R2 / R3 / START vẫn nhả bóng đúng màu nhưng chạy tới khi phễu rỗng (lâu hơn một chút, bóng sai màu bị giữ lại vài vòng), L2 xả bóng sai màu; `hop ?` mất khi một lần nhả thấy phễu rỗng. Nếu robot đang **treo trên thanh** lúc sụt áp, nó vẫn nhớ là đang treo: chế độ leo bật sẵn, bánh vẫn bị khoá; ← → trượt tiếp, START tự leo tiếp (bỏ qua bước kéo tời, ↑ vẫn kéo tay được; có công tắc đỉnh thì START kéo tiếp tới đỉnh rồi mới trượt).

## 1b. Tự tới núi và nhả bóng (giữ R3)

Chỉ chạy khi robot có cảm biến khoảng cách phía trước (`HAS_DISTANCE 1`). Trình mô phỏng có sẵn cảm biến: phím <kbd>X</kbd> hoặc nút "Tự tới núi".

1. Quay mặt trước robot **thẳng vào thành núi** (macro chỉ chạy tiến/lùi, không tự xoay, không tự trượt ngang). Đứng cách núi không quá 60 cm (`APPROACH_RANGE_MM`).
2. Chọn đúng màu mục tiêu (SELECT) **trước** khi bấm.
3. **Giữ R3**, thả cần. Robot tự chạy tới, chậm dần, dừng cách núi khoảng 5 cm (`APPROACH_TARGET_MM`), đứng yên 0.3 s rồi nhả bóng đúng màu như R2.
4. Nhả xong: tay cầm rung ngắn, robot đứng yên. Thả R3 rồi lái tiếp. Muốn nhả lần nữa: thả R3 rồi giữ lại.

**Nhả theo bậc (để được cờ 40 điểm):** đang giữ R3, bấm **D-pad ↓** trước khi robot bắt đầu nhả. Bóng rơi càng xa tâm núi khi robot đứng càng xa, nên robot:
1. đứng ở `APPROACH_SLOT1_MM` (≈ 20 cm, xa hơn bậc trang trí: bóng nằm trên bậc trang trí không được điểm), nhả **1** bóng → Slot 1;
2. tiến tới `APPROACH_SLOT2_MM` (≈ 9 cm), nhả **1** bóng → Slot 2;
3. tiến tới `APPROACH_TARGET_MM` (≈ 4 cm), nhả **hết** số còn lại → Slot 3.

Dùng một lần cho núi định cắm cờ, khi Slot 1 và Slot 2 của núi đó còn trống. Các lần sau chỉ giữ R3 (mọi bóng vào Slot 3, 15 điểm). Màn hình mô phỏng ghi "(Slot 1)", "(Slot 2)", "(Slot 3)" khi đang chạy. Bấm ↓ sau khi robot đã bắt đầu nhả thì không có tác dụng.

**Có 2 cảm biến vạch dưới đầu robot (`HAS_LINE_SENSORS 1`):**
- Có cảm biến khoảng cách: khi đi qua vạch gần núi (trong 15 cm), robot **tự xoay vuông góc với vạch** rồi mới đi tiếp tới khoảng cách nhả. Bóng rơi đúng giữa slot hơn.
- Không có cảm biến khoảng cách (hoặc không thấy gì trong 60 cm): giữ R3 là robot **bò chậm thẳng tới** (20 %), dừng ở **vạch đầu tiên** cả hai cảm biến cùng thấy, xoay vuông góc với vạch, đứng 0.3 s rồi nhả bóng. Dùng được ở vạch quanh khu núi (cách mặt ngoài núi ≈ 7 cm, chỉ có ở mặt ngoài) và ở mép Fire Zone. Robot dừng ở **bất kỳ** vạch nào (cả vạch khu xuất phát, khu nạp), nên chỉ giữ R3 khi trước mặt robot là vạch mình muốn. Nhả theo bậc (↓) không dùng được khi chỉ có cảm biến vạch.
- Chỉ một cảm biến thấy vạch quá 1.5 s (`LINE_SQUARE_MS`): robot dừng, không nhả (có thể đó là bóng hoặc vết bẩn, không phải vạch).

**Có cảm biến khoảng cách thứ hai (`HAS_DISTANCE2 1`):** không cần quay robot thật thẳng nữa. Giữ R3 là robot vừa tiến vừa **tự xoay vuông góc** với mặt núi, và chỉ nhả khi đã thẳng (nếu đã tới đúng khoảng cách mà còn lệch thì xoay tại chỗ). Vẫn phải để cả hai cảm biến cùng nhìn vào mặt núi: đứng lệch ra ngoài mép núi quá nhiều thì robot không xoay (chỉ chạy tới như khi có một cảm biến). Xem [sensors.md](sensors.md).

Huỷ bất cứ lúc nào:
- **Thả R3**: robot dừng macro ngay, cần trái điều khiển lại bình thường.
- **Đẩy cần mạnh** (quá nửa hành trình) khi đang giữ R3: người lái giành quyền lái ngay. Macro không chạy lại cho đến khi thả R3.

Macro không chạy (ghi log, robot đứng yên) khi: không có cảm biến hoặc cảm biến mất tín hiệu, không thấy gì trong 60 cm, đang ở chế độ leo, tay cờ đang hạ (dưới `ARM_LOWERED`), hoặc sau 4 s vẫn chưa tới (`APPROACH_TIMEOUT_MS`). Tốc độ tối đa của macro là 45 % (`APPROACH_MAX`) để không đâm mạnh vào núi.

### Lái theo sân và giữ hướng (khi robot có IMU, `HAS_IMU 1`)

- **Lái theo sân** (bấm L3 để bật/tắt, chỉ robot bánh mecanum `HAS_MECANUM 1` có IMU): đẩy cần trái lên là robot chạy **ra xa người lái**, gạt phải là chạy sang phải của người lái, **bất kể robot đang quay mặt hướng nào**. Cần phải vẫn xoay robot như cũ. Tắt (L3 lần nữa) là về lái theo robot như bình thường.
- **Hướng "phía trước"** được chốt ở **lần chạm tay cầm đầu tiên** của trận (lúc bắt đầu). Vì vậy đặt robot trong khu xuất phát **quay mặt ra xa người lái**. Nếu lái theo sân bị lệch (con quay trôi dần, hoặc sau khi board khởi động lại): quay robot ra xa người lái rồi bấm **D-pad →**.
- **Giữ hướng** (luôn bật nếu có IMU): khi chạy mà không xoay, robot tự giữ hướng, kể cả khi bị va chạm hoặc bánh trượt. Chạm cần phải là robot thôi giữ; thả cần phải 0.3 s sau robot giữ hướng mới. Thả hết cần thì robot đứng yên, không tự xoay. Không giữ hướng trong chế độ leo, khi đang treo, và khi đang giữ R3.
- Mất IMU giữa trận (dây lỏng): robot tự về lái theo robot, không giật. Khi IMU chạy lại, phải bấm **D-pad →** (robot quay ra xa người lái) thì lái theo sân mới bật lại.

## 1c. Tự leo (START trong chế độ leo)

Tự leo đi qua 4 bước, mỗi bước dựa vào cảm biến nếu có:

1. **Chờ móc vào thanh** (`SEAT`): công tắc móc phải đóng liền 0.15 s (`AUTO_SEAT_MS`). Trong lúc chờ, người lái vẫn lái được để đẩy móc vào thanh (trượt ngang nhẹ). Sau 1.5 s (`AUTO_SEAT_TIMEOUT_MS`) mà móc chưa vào: huỷ, rung mạnh.
2. **Kéo tời** (`LIFT`): kéo đến khi **công tắc đỉnh** đóng (nếu lắp, `HAS_LIFT_LIMIT 1`) hoặc tời kẹt (nếu có mạch đo dòng, `HAS_POWER_MONITOR 1`), không thì kéo đủ `AUTO_LIFT_MS` (cũng là giới hạn khi công tắc đỉnh không đóng). Công tắc móc mở thì tời **dừng ngay**; mở quá 0.25 s (`AUTO_HOOK_LOST_MS`) thì huỷ (móc tuột khỏi thanh).
3. **Chờ hết đung đưa** (`SETTLE`): có IMU thì chờ robot hết xoay lắc trên móc (tối đa 2 s); không có IMU thì chờ cố định 0.8 s.
4. **Trượt sang vùng Nước** (`TRAVERSE`): trượt đủ `AUTO_TRAVERSE_MS`, hoặc đến khi **công tắc cuối thanh** đóng (nếu lắp, `HAS_TRAVERSE_END 1`; tới cuối thanh là chắc chắn ở vùng Nước), hoặc đến **vạch trên thanh** (nếu lắp cảm biến trên móc, `HAS_BAR_MARK 1`). Tạm dừng khi công tắc móc mở hoặc robot xoay lắc mạnh (thời gian dừng không tính).

Bấm ↑ hoặc ← → giữa chừng: huỷ tự leo, chuyển sang điều khiển tay. Bấm START lại: tự leo tiếp từ chỗ đang dừng (đã treo thì bỏ qua bước 1). Mất tay cầm (failsafe) hoặc hết giờ cũng huỷ tự leo.

**Công tắc đỉnh** (tuỳ chọn): khi lắp, tời **tự dừng** ở đỉnh cả lúc giữ ↑ bằng tay, nên giữ ↑ lâu không làm servo tời bị kẹt (kẹt kéo ~2.5 A, có thể làm board khởi động lại). Màn hình dòng 3 hiện `top` thay cho `hang`.

**Không có công tắc đỉnh** (`HAS_LIFT_LIMIT 0`, mặc định): tời có **giới hạn mềm theo thời gian**. Khi tời đã chạy tổng cộng `MANUAL_LIFT_CAP_MS` (3.5 s, tính cả thời gian tự leo đã kéo) trong trận, giữ ↑ thì tời **dừng** (lúc đó robot chắc chắn đã ở đỉnh, giữ tiếp chỉ làm servo kẹt). Muốn kéo thêm (robot bị tụt): **nhả ↑ rồi bấm lại**, mỗi lần bấm được kéo thêm một nhịp ngắn `MANUAL_LIFT_BURST_MS` (0.3 s). Màn hình dòng 3 hiện `cap`. Log "climb: lift time cap" một lần.

**Công tắc cuối thanh** (tuỳ chọn): khi lắp, giữ → (trượt về phía vùng Nước) thì robot **tự dừng** ở cuối thanh, không đâm vào trụ đỡ; ← vẫn lùi lại được. Màn hình dòng 3 hiện `end`.

**Đo dòng INA219** (đề xuất, `HAS_POWER_MONITOR 1`): khi đã treo mà tời kẹt ở đỉnh (giữ ↑ quá lâu), tời **tự dừng** sau 0.3 s. Màn hình dòng 3 hiện `stl`. Bấm ↑ lần nữa nếu robot bị tụt: tời kéo tiếp, còn kẹt thì lại dừng.

**Vạch trên thanh** (đề xuất, `HAS_BAR_MARK 1`): khi trượt (→) qua vạch dán ngay trong vùng Nước, tay cầm **rung ngắn** và màn hình dòng 3 có thêm `W`: móc đã ở vùng Nước, có thể dừng trượt. Tự leo dừng ngay ở vạch. Lùi (←) qua vạch thì mất `W`.

## 1d. Màn hình trạng thái (khi lắp màn OLED, `HAS_DISPLAY 1`)

Bốn dòng, làm mới khoảng 0.4 s một lần. Trình mô phỏng hiện y hệt ở ô "Màn hình robot".

| Dòng | Ví dụ | Ý nghĩa |
|---|---|---|
| 1 | `2:31 RUN  P0 OR sort` | Thời gian còn lại; `WAIT` chưa bắt đầu / `RUN` đang thi / `OVER` hết giờ / `FAIL` mất tay cầm; profile; màu mục tiêu (`OR` cam, `GR` xanh); `sort` lọc màu khi hút, `all` gom hết |
| 2 | `hop 5 or3 gr2 7.4V +1` | Số bóng robot **nghĩ** là đang có trong phễu (tổng, cam, xanh); điện áp pin nếu robot đo được (Mega có cầu phân áp, `HAS_BATTERY_SENSE 1`). `6.8V!` = pin dưới `BATT_WARN_V` (7.0 V): thay pin sau trận. Số đã được làm mượt (khoảng 3 s), nên khi chạy mạnh số không nhảy. Không đo được (ThingBot, chưa lắp cầu phân áp) thì không hiện. Số có dấu ở cuối (`+1`, `-2`) = lần **kiểm tra số đếm** gần nhất bị lệch bấy nhiêu bóng (`+` đếm thừa, `−` đếm thiếu, xem log `count was N off` trong [error-handling.md](error-handling.md)); không lệch thì không hiện, và chỉ hiện khi còn chỗ (dòng tối đa 21 ký tự, pin được ưu tiên). Reset (SELECT + START) xoá nó. **`hop ?`** = robot **không đếm được** (không có cảm biến màu hoặc cảm biến màu đã mất giữa trận, và không có cảm biến tia): đừng tin số bóng, nhìn phễu bằng mắt. `hop 4 or? gr?` = cảm biến tia đếm được tổng nhưng không biết màu. |
| 3 | `climb ON SETTLE hang` | Chế độ leo bật/tắt; bước tự leo (`SEAT` chờ móc, `LIFT` kéo, `SETTLE` chờ hết lắc, `TRAV` trượt, `DONE` xong, `-` không chạy); `hang` = đã treo, bánh bị khoá; `top` = đã treo và tời ở đỉnh (công tắc đỉnh đóng); `cap` = không có công tắc đỉnh và tời đã chạm giới hạn thời gian, ↑ chỉ kéo từng nhịp ngắn (mỗi lần bấm lại); `end` = ở cuối thanh (công tắc cuối thanh đóng); `stl` = tời kẹt nên đã dừng (đo dòng INA219, bấm ↑ để thử lại); `W` ở cuối = móc đã qua vạch vào vùng Nước (cảm biến vạch trên móc) |
| 4 | `imu ok FO H ap HOLD` | IMU chạy (`ok`) hay không (`--`); `FO` lái theo sân đang bật; `H` đang giữ hướng; bước tự tới núi (`GO`, `HOLD`, `REL` đang nhả, `DONE`) |
| 4 (menu đang mở) | `> P1 fire runner` / `> target GR` / `> sort ON` / `> dist 55mm (+5)` / `> lift 2.75s (+0.25)` | Mục đang chọn của **menu cài đặt** và giá trị hiện tại (mục 1e) |

Màn chủ yếu để kiểm tra trong khu Pit và trước trận (profile, màu mục tiêu, IMU). Khi lái thì nhìn robot, không nhìn màn.

## 1e. Menu cài đặt trên màn hình (nút SW trên board, trước trận)

Chọn profile, màu mục tiêu, lọc màu, và chỉnh **khoảng cách nhả** và **thời gian kéo tời** **không cần tay cầm**, bằng nút bấm trên board: ThingBot dùng nút **SW** có sẵn; Mega cần lắp thêm một nút (đặt `MENU_PIN` trong `src/hal/boards/mega.cpp`, mặc định không có). Kết quả hiện ở dòng 4 của màn hình trạng thái, nên cần màn OLED (`HAS_DISPLAY 1`).

| Thao tác | Tác dụng |
|---|---|
| Nhấn nhanh lần đầu | Mở menu ở mục **profile** (chưa đổi gì) |
| Nhấn nhanh | Sang mục tiếp theo: profile → màu mục tiêu → lọc màu khi hút → khoảng cách nhả (chỉ khi có cảm biến khoảng cách) → thời gian kéo tời → profile … |
| Giữ 0.7 s (`MENU_LONG_MS`) | Đổi giá trị mục đang chọn: profile kế tiếp (0 → 1 → 2 → 3 → 0), Cam ↔ Xanh, lọc màu bật ↔ tắt, khoảng cách nhả +5 mm, thời gian kéo +0.25 s. Giữ lâu hơn vẫn chỉ đổi **một** lần. |
| Không bấm 15 s (`MENU_SHOW_MS`) | Menu tự đóng, dòng 4 về trạng thái IMU |

- Đổi profile bằng menu giống hệt START + nút hình: màu mục tiêu và lọc màu lấy theo profile mới. Muốn khác profile thì đổi profile **trước**, rồi mới đổi màu / lọc màu.
- Chỉ chạy **trước trận** (đồng hồ chưa chạy). Khi trận bắt đầu menu đóng và nút bị bỏ qua. Lựa chọn giữ nguyên khi vào trận.
- Bấm menu không làm đồng hồ chạy, và chạy được cả khi chưa kết nối tay cầm.
- Trình mô phỏng: phím <kbd>M</kbd> hoặc nút "Nút SW (menu)".

**Chỉnh tại sân: khoảng cách nhả và thời gian kéo tời.** Hai mục cuối của menu là số **chỉnh thêm** (cộng vào giá trị trong `config.h`), không cần máy tính:

| Mục | Màn hình | Mỗi lần giữ | Phạm vi | Dùng khi |
|---|---|---|---|---|
| Khoảng cách nhả (`dist`) | `> dist 55mm (+5)` = robot nhả ở 55 mm, chỉnh +5 | +5 mm | −25 … +25 mm | Giữ R3 mà bóng rơi **ra ngoài** slot (đứng xa quá: giảm) hoặc rơi **thấp hơn** slot / robot chạm núi (gần quá: tăng). Cộng vào cả 3 khoảng cách (Slot 3, và R3 + ↓ cho Slot 1, 2). Chỉ có khi lắp cảm biến khoảng cách. |
| Thời gian kéo tời (`lift`) | `> lift 2.75s (+0.25)` = tự leo kéo 2.75 s, chỉnh +0.25 | +0.25 s | −1.5 … +1.5 s | Tự leo chưa nhấc bánh khỏi sàn (tăng) hoặc tời kêu / kẹt ở đỉnh (giảm). Giới hạn ↑ bằng tay cũng dịch theo. |

- Giá trị chạy vòng: +5, +10, … +25, rồi −25, −20, … 0. Về **+0** là bỏ chỉnh.
- Số chỉnh được **lưu trong EEPROM**: giữ nguyên khi tắt nguồn, khi khởi động lại giữa trận, và khi đặt lại trận (SELECT + START). Lúc khởi động có chỉnh thì log `menu trims loaded: ...`.
- Chỉnh xong và đã chắc: ghi số mới vào `config.h` (`APPROACH_TARGET_MM` / `AUTO_LIFT_MS` cộng số chỉnh), nạp lại, rồi đưa số chỉnh về +0. Nạp code mới **không** xoá số chỉnh.

## 2. Quy trình một trận

**Trong Pit (trước khi gọi tên):**
1. Pin đã sạc đầy, đo ≥ 8.2 V. Pin còn lại để sạc tiếp, ghi số vào sổ.
2. Bật nguồn, chờ đèn tay cầm PS2 sáng đứng (đã kết nối).
3. Chọn profile: giữ START + bấm △ / ○ / ✕ / □ (xem [quick-config.md](quick-config.md)). Tay cầm rung = đã nhận. Hoặc dùng menu cài đặt bằng nút SW trên board (mục 1e), nhìn màn hình.
4. Kiểm tra nhanh 30 giây: chạy 4 hướng, hút 1 bóng mỗi màu (bóng đúng màu lên hết đường nâng vào phễu; bóng sai màu đi ngược xuống băng và bị nhổ ra, mất khoảng 1.4 s, trong lúc đó robot không hút bóng khác), tay cờ △ ✕ ○.
5. **Reset sau khi kiểm tra:** đồng hồ trận đã chạy từ lần chạm cần đầu tiên. **Giữ SELECT + START 2 giây** (dùng được khi đồng hồ robot đã chạy; trước đó robot chưa có gì để reset và tổ hợp này không làm gì). Chỉ tắt/bật nguồn thì **không** đủ: robot nhớ đồng hồ qua lần khởi động lại và sẽ rung 3 nhịp. Khi đó giữ SELECT + START 2 giây.

**Trên sân:**
1. Đặt robot trong khu xuất phát, kích thước ≤ 300 × 300 × 850 mm, cờ dựng (tay cờ ở △).
2. 10 giây chuẩn bị: **không chạm tay cầm**. Chạm cần là đồng hồ 3:00 của robot bắt đầu chạy.
3. Khi trọng tài cho bắt đầu: đẩy cần, đồng hồ robot chạy cùng đồng hồ trận.
4. Còn 0:30 (rung): đi về thanh leo của đội mình, bắt đầu từ **vùng Đất**.
5. 3:00: robot tự dừng mọi động cơ. Thả tay cầm, không bấm gì.

## 3. Ghi điểm nhanh

Phân tích đầy đủ (điểm mỗi giây, chia vai 4 robot, xử lý sự cố): [strategy.md](strategy.md).

Điểm trận = ⌈điểm nhiệm vụ × (1 + thưởng leo)⌉. Thưởng leo nhân với **mọi** điểm, nên leo được là lời nhất.

| Ưu tiên | Việc | Điểm | Mẹo |
|---|---|---|---|
| 1 | **Leo vùng Nước** | ×1.20 tổng điểm | Tập riêng tự leo (START trong chế độ leo) đến khi thành công 9/10 lần. Đến thanh lúc 0:30, không muộn hơn. |
| 2 | Slot 3 của núi | 15 / bóng xanh | Ít chỗ (6–10 bóng) nhưng điểm gấp 3 Slot 1. Nhả bóng xanh ở Slot 3 trước. |
| 3 | Cờ 40 điểm | 40 thay vì 20 | Cần ≥ 1 bóng xanh ở **cả 3 slot** của cùng một núi. **Cắm cờ sau cùng**, sau khi đã có đủ 3 slot. |
| 4 | Bóng cam ở Fire Zone | 5 / bóng | Dễ nhất, Fire Zone gần chỗ thả bóng. Nhả nhẹ (R2) vì Fire Zone không có tường. |
| 5 | Slot 2, Slot 1 | 10 / 5 mỗi bóng | Lấp sau khi Slot 3 đầy. Riêng núi định cắm cờ: giữ R3 + bấm ↓ để mỗi slot có 1 bóng ngay từ đầu. |

Chiến thuật đề xuất (profile "balanced"):
1. 0:00–1:30: mục tiêu **Cam**, hút có lọc màu, nhả ở Fire Zone. Ghi điểm nhanh, ít rủi ro.
2. 1:30–2:30: bấm SELECT đổi sang **Xanh**, gom và rải lên núi (Slot 3 → 2 → 1), rồi cắm cờ.
3. 2:30: leo.

Muốn gom thật nhanh: bấm D-pad ← (tắt lọc màu), hút hết mọi bóng, rồi phân loại khi nhả: R2 nhả màu mục tiêu, L2 xả màu còn lại ở chỗ không bị trừ điểm (ví dụ khu xuất phát để Human Player nhặt).

## 4. Tránh lỗi mất điểm

| Lỗi | Hậu quả | Cách tránh (robot đã hỗ trợ) |
|---|---|---|
| Bóng cam trên núi / bóng xanh trong Fire Zone | −3 mỗi bóng | Lọc màu khi hút (mặc định bật). R2 chỉ nhả màu mục tiêu. Nhìn chip "Màu mục tiêu" trước khi nhả. |
| Nhả nhầm màu do quên đổi mục tiêu | −3 mỗi bóng | Đổi mục tiêu (SELECT) **trước khi** đến chỗ nhả, không phải lúc đang nhả. |
| Robot còn chạy sau 3:00 | cảnh cáo / phạt (G12) | Robot tự dừng ở 3:00 theo đồng hồ riêng. Đừng chạm cần trong 10 s chuẩn bị, nếu không đồng hồ robot chạy sớm và dừng sớm. |
| Cờ rơi, robot cán qua cờ | cảnh cáo (P10) | Tay cờ chỉ thả cờ ở góc cắm. Khi tay cờ hạ thấp, tốc độ bị giới hạn 50 %. Cờ rơi thì đi vòng. |
| Bám thanh ở vùng Nước ngay từ đầu | không được thưởng leo | Luôn móc thanh ở **vùng Đất**, rồi mới trượt sang Nước. |
| Rơi khỏi thanh sau khi tắt nguồn | mất thưởng leo | Cơ cấu cóc (ratchet) giữ ≥ 5 s sau khi tắt nguồn. Code không bao giờ chạy tời xuống. |
| Kẹt giữa hai núi / ghì vào góc núi | mất thời gian | Khe giữa bậc dưới cùng của hai núi chỉ 316–340 mm (hẹp nhất: giữa hai núi phía dưới). Robot rộng 280 mm khi **đi thẳng**, nhưng tới ≈ 344 mm khi xoay chéo (vát 40 mm; thân vuông ≈ 400 mm): **xoay thẳng trước rồi mới vào khe**. Đáy vát 60 mm rộng tới 322 mm (kẹt được ở khe 316 mm), bát giác đều (303) hay tròn (280) thì lọt mọi khe ở mọi góc ([layout.md](layout.md) mục 6). Ghì mặt trước vào góc núi thì lùi ra một chút, xoay tránh góc rồi mới tiến (mecanum: đi ngang), đừng đẩy tiếp. |
| Mất kết nối PS2 | robot đứng yên | Robot tự dừng sau 100 ms mất tín hiệu và chạy lại khi có tín hiệu. Giữ tay cầm gần, tránh để dây ăng-ten bị che. |
| Kích thước vượt 500 mm khi thi đấu | phạt | Tay cờ ở vị trí cắm vươn ra trước: tính kỹ chiều dài tay cờ (xem [layout.md](layout.md)). |
