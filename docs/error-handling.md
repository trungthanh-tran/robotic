# Xử lý lỗi

Robot tự xử lý được gì, báo lỗi ở đâu, và đội phải làm gì. Cách xử lý từng sự cố **ngay trong trận**: xem [strategy.md](strategy.md) §5.

## Robot báo lỗi ở đâu

- **Serial Monitor** (115200 baud, `DEBUG_SERIAL 1`): log sự kiện và một dòng trạng thái mỗi 0.5 s:
  `pad=1 fs=0 t=142 hop=5(or3 gr2) off=0 tgt=OR sort=1 arm=90 climb=1/3 lift=1 P0 imu=1 fo=0 hold=0 ap=0 bat=7.4 menu=0`
  (tay cầm OK, failsafe, giây còn lại, số bóng (`hop=?` = robot không đếm được: không có / mất cảm biến màu và không có cảm biến tia; `hop=4(or? gr?)` = chỉ cảm biến tia đếm tổng), lần kiểm tra số đếm gần nhất lệch bao nhiêu (đếm − thật, 0 = đúng hoặc chưa kiểm tra), màu mục tiêu, lọc màu, góc tay cờ, chế độ leo / bước tự leo (0 không chạy, 1 chờ móc, 2 kéo, 3 chờ hết lắc, 4 trượt, 5 xong), đã treo, profile, IMU chạy, lái theo sân, đang giữ hướng, bước tự tới núi (0 không chạy, 1 đang tới, 2 căn khoảng cách, 3 đang nhả, 4 xong), điện áp pin (`-` = không đo được, `!` = dưới `BATT_WARN_V`), mục menu cài đặt đang mở (0 đóng, 1 profile, 2 màu mục tiêu, 3 lọc màu))
- **Rung tay cầm**: báo đầy phễu, 0:30, 5 giây cuối, pin yếu (nếu có đo pin), nhận profile.
- **Trình mô phỏng**: cùng log trong ô "Serial monitor" ở tab "Mã robot".

## Log và ý nghĩa

| Log | Nghĩa | Đội làm gì |
|---|---|---|
| `robot firmware 0.3.0, board: Arduino Mega 2560` (hoặc `ThingBot`, `custom`) | Khởi động bình thường; số phiên bản là `FW_VERSION` | Kiểm tra đúng phiên bản và đúng board vừa nạp. |
| `RESET CAUSE: brown-out (battery sag!)` | Board khởi động lại do sụt áp | Pin yếu hoặc nhiều MG996R bị kẹt cùng lúc. Sạc pin, kiểm tra cơ cấu kẹt. |
| `RESET CAUSE: watchdog` | Code bị treo (chưa dùng watchdog, nên không mong gặp) | Báo người viết code |
| `RESET CAUSE: reset button` | Bấm nút reset | — |
| `PS2 not found, error N` | Không thấy bộ thu PS2 | Kiểm tra dây DAT/CMD/ATT/CLK, nguồn 3.3 V, bật tay cầm. Robot tự thử lại mỗi 1 s. |
| `TCS34725 not found: no colour sorting, timed release` | Không thấy cảm biến màu lúc khởi động. Ngay sau đó có `colour sensor lost: ...` (robot chuyển sang nhả hết theo thời gian, không cần nạp lại) | Kiểm tra dây I²C (SDA/SCL) và nguồn. Không lọc được màu: đổi chiến thuật. Cắm lại dây thì driver tự bật lại cảm biến (xem dòng `colour sensor back`). |
| `colour sensor lost: no sorting, timed release of everything` | Cảm biến màu không dùng được nữa (`hal_colourOk()` = false): driver TCS34725 hỏi chip mỗi `COLOUR_CHECK_MS` (100 ms) và không được trả lời `COLOUR_FAIL_N` (3) lần liên tiếp, đọc ra số vô lý (lỗi I²C), hoặc số đo thô **giống hệt nhau** suốt `COLOUR_STUCK_MS` (2 s; cảm biến sống luôn rung vài đơn vị). Từ lúc đó robot như `HAS_COLOUR_SENSOR 0`: gom hết, không nhổ, không báo kẹt, R2 / L2 / START / R3 nhả **mọi** bóng theo thời gian; màn hình hiện `hop ?` (không có cảm biến tia). Chỉ log **một lần** | Người lái: chỉ nhả ở chỗ nhận được mọi màu. Sau trận: kiểm tra đầu cắm I²C, dây nguồn cảm biến, nhiễu từ động cơ. |
| `colour sensor back: sorting on` | Cảm biến chạy lại liên tục `COLOUR_RECOVER_MS` (2 s) **và** phễu chắc chắn rỗng (vừa nhả theo thời gian xong, hoặc vừa đặt lại trận, và chưa hút gì từ đó), không đang nhả. Lọc màu và đếm theo màu chạy lại từ 0 | Không cần làm gì. Nếu thấy `lost` / `back` lặp lại nhiều lần trong trận: dây lỏng, sửa sau trận. |
| `MPU6050 not found: field-oriented drive and heading hold off` | `HAS_IMU 1` nhưng không thấy IMU lúc khởi động | Kiểm tra dây SDA/SCL, nguồn, chân AD0 để trống (địa chỉ 0x68). Robot vẫn lái theo robot như bình thường. |
| `IMU lost: robot-oriented drive, heading hold off` | IMU ngừng trả lời giữa trận (driver MPU6050: 5 lần đọc lỗi liên tiếp) | Robot tự về lái theo robot, không giật. Sau trận kiểm tra dây I²C và đầu cắm. |
| `IMU back` | IMU chạy lại và người lái đã bấm D-pad → | — |
| `field-oriented drive ON` / `OFF` | Bấm L3 | — |
| `heading zero: robot faces forward` | Bấm D-pad →: hướng hiện tại là "phía trước" | — |
| `field-oriented drive: plain wheels (HAS_MECANUM 0)` | Bấm L3 trên robot bánh thường: không đi ngang được nên không có lái theo sân | Bỏ qua. Lái theo robot như bình thường. |
| `field-oriented drive: no IMU (HAS_IMU 0)` | Bấm L3 nhưng code không bật IMU | Lắp IMU và đặt `HAS_IMU 1`, hoặc bỏ qua. |
| `field-oriented drive: IMU not working` | Bấm L3 nhưng IMU không trả lời | Như `MPU6050 not found`. |
| `field-oriented drive: IMU was lost, press D-pad RIGHT to re-zero` | Bấm L3 sau khi IMU bị mất rồi chạy lại | Quay robot ra xa người lái, bấm D-pad →, rồi L3. |
| `approach: slot steps, one ball each to Slot 1 and Slot 2, the rest to Slot 3` | Đang giữ R3 thì bấm D-pad ↓: bắt đầu nhả theo bậc | — |
| `approach: Slot 1 done, moving to Slot 2` / `approach: Slot 2 done, moving to Slot 3` | Đã nhả 1 bóng ở bậc đó, robot tiến tới bậc sau | — |
| `intake jam: reversing` | Bóng kẹt ở cổ hút > 1.5 s, roller tự quay ngược | Nếu lặp lại liên tục: kiểm tra khe hở cổ hút, bóng móp. |
| `intake jam: split balls not counted` | Đi kèm `intake jam`: robot đã tưởng đó là nhiều bóng cùng màu dính nhau (thấy cùng một màu quá lâu), nay biết là một bóng kẹt nên trừ lại số đếm | Không cần làm gì. Nếu hay gặp khi không kẹt: tăng `BALL_PASS_MS`. |
| `release: timed release done (no colour sensor)` | `HAS_COLOUR_SENSOR 0` hoặc cảm biến màu đã mất (`colour sensor lost`): nhả theo thời gian đã xong (số đếm của cảm biến tia về 0, hoặc đã nhả đủ thời gian của một phễu đầy), cổng đóng | Bình thường. Phễu vẫn còn bóng: tăng `RELEASE_MS_PER_BALL` hoặc `HOPPER_CAP`, hoặc lắp cảm biến tia. |
| `sort at intake ON` / `sort at intake OFF: collect all` | Bấm D-pad ← (hoặc đổi ở menu cài đặt): bật / tắt lọc màu khi hút | — |
| `release: no ball came but the beam counts some: check the gate` | `HAS_HOPPER_BEAM`: khi nhả, không bóng nào tới cảm biến màu trong `FEED_TIMEOUT_MS` nhưng cảm biến tia vẫn đếm còn bóng. Đi kèm `release: hopper empty` (số đếm về 0) | Cổng phễu không mở (servo, dây) hoặc bóng kẹt trong phễu. Kiểm tra sau trận. |
| `hopper beam blocked: ball stuck at the hopper entrance` | `HAS_HOPPER_BEAM`: tia bị che liên tục > `JAM_MS` | Bóng kẹt ở cửa phễu, hoặc cảm biến tia lệch / bẩn. |
| `hopper beam never triggered: counting with the colour sensor only` | `HAS_HOPPER_BEAM`: cảm biến màu đã thấy 3 bóng vào phễu mà tia chưa lần nào bị che. Robot thôi dùng tia, đếm bằng cảm biến màu đến hết trận | Kiểm tra dây, nguồn và hướng của cảm biến tia sau trận. |
| `release: hopper empty` | Không còn bóng tới cảm biến | Bình thường khi phễu rỗng. Nếu phễu còn bóng: đáy phễu chưa đủ dốc, hoặc tăng `FEED_TIMEOUT_MS`. |
| `count was N off (or+1 gr-2)` | Kiểm tra số đếm. Đi sau `release: hopper empty`: phễu đã rỗng nên số bóng **đã đẩy ra** (theo màu cảm biến đọc) là số thật; so với số đếm lúc bắt đầu nhả. Có cảm biến tia (`HAS_HOPPER_BEAM`): đi sau `ball count corrected by the hopper beam`. `N` = tổng số bóng lệch; `or`/`gr` = đếm − thật cho từng màu (`+` đếm thừa, `−` đếm thiếu; `or+1 gr-1` = một bóng bị đọc nhầm màu). Số đếm đã được sửa. Không lệch thì không có log. | Ghi lại sau mỗi trận tập. Hay thấy `+` (đếm thừa) khi hút bóng chậm: tăng `BALL_PASS_MS`. Hay thấy `−` (đếm thiếu) khi hút bóng cùng màu dính nhau: giảm `BALL_PASS_MS`, đo lại theo [quick-config.md](quick-config.md). Lệch màu: hiệu chỉnh lại cảm biến màu. `N` bằng cả số đếm mà không bóng nào ra: phễu/cổng kẹt, không phải lỗi đếm. |
| `ball pass 124 ms (last 9: median 122 min 110 max 140)` | Chỉ khi `LOG_BALL_PASS 1`: một bóng đơn lẻ vừa đi qua cảm biến vào phễu trong 124 ms; trung vị / nhỏ nhất / lớn nhất của 9 bóng gần nhất | Đặt `BALL_PASS_MS` = median, xem [quick-config.md](quick-config.md) mục 4. Đặt lại `LOG_BALL_PASS 0` khi thi. |
| `colour r412 g203 b95 c702 r/g 2.02 g/r 0.49 orange` | Chỉ khi `LOG_COLOUR_RAW 1`: số đo thô của cảm biến màu mỗi 0.5 s, hai tỉ lệ và kết quả phân loại (`none` / `orange` / `green` / `unknown`) | Hiệu chỉnh theo [quick-config.md](quick-config.md) mục 3. Không thấy dòng nào: cảm biến không tìm thấy lúc khởi động (`TCS34725 not found`), board không có `colourRaw()`, hoặc đang mất tay cầm. Đặt lại `LOG_COLOUR_RAW 0` khi thi. |
| `ball count corrected by the hopper beam` | `HAS_HOPPER_BEAM`: số đếm theo màu không khớp số bóng cảm biến tia đếm, đã sửa theo cảm biến tia (kèm `count was N off`) | Như trên. |
| `OLED not found: no status screen` | `HAS_DISPLAY 1` nhưng không thấy màn ở `DISPLAY_ADDR` | Kiểm tra dây I²C, địa chỉ (0x3C / 0x3D). Robot vẫn chạy bình thường, chỉ không có màn hình. |
| `PCA9685 not found: no motors, no servos` | ThingBot: không thấy chip PCA9685 trên bus I²C | Kiểm tra ThingBot Core cắm chặt vào Shield. Không dùng IO8/IO9 cho việc khác. Một cảm biến I²C chập có thể giữ cả bus: rút từng cảm biến ra thử. |
| `PCA9685 write failed: I2C bus reset` | ThingBot: 3 lệnh ghi liền tới PCA9685 bị lỗi (bus I²C nhiễu, dây lỏng, cảm biến chập). Code khởi động lại bus và chip; động cơ/servo tắt một nhịp rồi chạy lại | Thấy một lần: bỏ qua. Thấy liên tục: kiểm tra dây cổng I²C, rút từng cảm biến I²C ra thử, đi dây động cơ xa dây I²C. |
| `PCA9685 not found after bus reset: no motors, no servos` | ThingBot: sau khi khởi động lại bus vẫn không thấy chip. Code thử lại 5 lần mỗi giây | Tắt nguồn, kiểm tra ThingBot Core cắm chặt vào Shield. |
| `PCF8574 not found: line sensors / climb switches / second distance sensor / bar mark off` | ThingBot: không thấy module mở rộng ở `LINE_EXP_ADDR` (cần khi bật `HAS_LINE_SENSORS`, `HAS_LIFT_LIMIT`, `HAS_TRAVERSE_END`, `HAS_DISTANCE2` hoặc `HAS_BAR_MARK`) | Kiểm tra dây I²C, địa chỉ (0x20 hoặc 0x38 với PCF8574A). Robot vẫn chạy như khi không lắp các linh kiện đó: R3 không xoay vuông góc, tự leo theo thời gian. |
| `second VL53L0X not found: R3 does not square up` | `HAS_DISTANCE2 1` nhưng không thấy cảm biến khoảng cách thứ hai (địa chỉ 0x31) | Kiểm tra dây XSHUT (Mega chân 39, ThingBot P4 của PCF8574), dây I²C, nguồn. R3 vẫn chạy như chỉ có một cảm biến: người lái phải quay thẳng trước. |
| `INA219 not found: no current, no stall stop` (Mega) / `INA219 not found: no battery reading, no stall stop` (ThingBot) | `HAS_POWER_MONITOR 1` nhưng không thấy INA219 ở `POWER_MON_ADDR` | Kiểm tra dây I²C, cầu hàn A0 (0x41). Tời không tự dừng khi kẹt (công tắc đỉnh / giới hạn thời gian vẫn chạy). ThingBot: không có cảnh báo pin yếu. |
| `ServoChannel: install the ESP32Servo library for servos on GPIO pins` | Board ESP32 dùng bảng chân (không phải ThingBot) nhưng chưa cài thư viện ESP32Servo: servo không chạy | Cài **ESP32Servo** trong Library Manager rồi nạp lại. ThingBot không cần (servo qua PCA9685). |
| `RESET CAUSE: firmware crash (panic)` | ThingBot: board khởi động lại vì lỗi chương trình | Ghi lại thao tác vừa làm, cắm USB xem Serial Monitor, báo người viết code. |
| `auto-climb: started` | Bấm START trong chế độ leo | — |
| `auto-climb: hook not on the bar` | Tự leo bị huỷ vì móc không vào thanh trong `AUTO_SEAT_TIMEOUT_MS` (kèm rung mạnh) | Căn lại vị trí, thử lại. Nếu móc đã chạm mà vẫn báo: kiểm tra công tắc móc. |
| `auto-climb: hook seated, lifting` | Công tắc móc đóng đủ lâu, bắt đầu kéo tời | — |
| `climb: top of the lift, winch stopped` | Công tắc đỉnh đóng (`HAS_LIFT_LIMIT`) **khi tời đang chạy**: tời dừng, kể cả khi đang giữ ↑. Công tắc đã đóng sẵn khi tời không chạy (ví dụ board khởi động lại lúc robot treo ở đỉnh) thì không log gì, màn hình vẫn hiện `top` | — |
| `climb: lift time cap, winch stopped (no top switch); press UP again for a short burst` | Không có công tắc đỉnh: tời đã chạy đủ `MANUAL_LIFT_CAP_MS` trong trận, giữ ↑ không kéo nữa (log một lần mỗi trận) | Nhả ↑ rồi bấm lại: mỗi lần kéo thêm `MANUAL_LIFT_BURST_MS`. Nếu robot thật chưa tới đỉnh khi thấy log này: tăng `MANUAL_LIFT_CAP_MS`. |
| `climb: winch stalled (2.6 A), stopped` | `HAS_POWER_MONITOR`: đã treo, tời đang chạy mà dòng > `WINCH_STALL_A` liền `WINCH_STALL_MS` (tời kẹt ở điểm chặn trên). Tời dừng, màn hình `stl` | Bấm ↑ lần nữa nếu robot tụt (thử lại một lần). Thấy log này khi tời chưa tới đỉnh: tăng `WINCH_STALL_A` (đo dòng thật khi tời kéo bình thường). |
| `auto-climb: winch stalled, lift done` | Tự leo: tời kẹt (đo dòng), coi như đã tới đỉnh | — |
| `climb: bar mark, hook in Water` | `HAS_BAR_MARK`: trượt → qua vạch trên thanh, móc đã ở vùng Nước (kèm rung ngắn). Màn hình thêm `W` | Có thể dừng trượt. |
| `climb: bar mark, hook back in Land` | Trượt ← qua vạch: móc về lại vùng Đất, mất `W` | Trượt → lại qua vạch. |
| `auto-climb: done, in Water (bar mark)` | Tự leo: dừng trượt ngay ở vạch (kèm rung ngắn) | — |
| `auto-climb: top switch, lift done` | Tự leo: công tắc đỉnh đóng, xong bước kéo | — |
| `auto-climb: top switch not reached, lift stopped by time` | Tự leo: kéo đủ `AUTO_LIFT_MS` mà công tắc đỉnh không đóng | Sau trận: kiểm tra công tắc đỉnh và dây (trên Mega chân 37; ThingBot chân P2 của PCF8574). Nếu robot thật sự chưa tới đỉnh: tăng `AUTO_LIFT_MS`. |
| `climb: end of the bar, traverse stopped` | Công tắc cuối thanh đóng (`HAS_TRAVERSE_END`) **khi đang trượt về phía cuối**: trượt → dừng, ← vẫn chạy. Đã đóng sẵn khi không trượt (ví dụ sau khi khởi động lại ở cuối thanh): không log, màn hình hiện `end` | — |
| `auto-climb: done, end of the bar` | Tự leo: tới cuối thanh trước khi hết `AUTO_TRAVERSE_MS` (kèm rung ngắn) | — |
| `climb: bar-end switch closed on the floor, ignored (check it)` | Công tắc cuối thanh đóng khi bánh còn trên sàn: kẹt, cần gạt bị cong, hoặc đấu sai. Bị bỏ qua đến khi mở lại; tự leo trượt theo thời gian | Kiểm tra công tắc (thường mở, nối xuống GND; Mega chân 38, ThingBot chân P3 của PCF8574) |
| `climb: top switch closed on the floor, ignored (check it)` | Công tắc đỉnh đóng khi bánh còn trên sàn: kẹt hoặc đấu sai. Bị bỏ qua đến khi nó mở lại; tời chạy theo thời gian như khi không có công tắc | Kiểm tra công tắc (phải là loại thường mở, nối xuống GND) |
| `auto-climb: hook slipped off the bar` | Công tắc móc mở > `AUTO_HOOK_LOST_MS` khi đang kéo, bánh còn trên sàn (kèm rung mạnh) | Căn lại móc, bấm START lại. Nếu lặp lại: móc quá nông, hoặc công tắc lỏng. |
| `auto-climb: hook switch open while hanging` | Đã treo nhưng công tắc móc mở > `AUTO_HOOK_LOST_MS` (kèm rung mạnh) | Trượt tay (← →) sang vùng Nước. Sau trận kiểm tra công tắc / dây. |
| `auto-climb: settled, traversing` | Hết đung đưa (hoặc hết thời gian chờ), bắt đầu trượt | — |
| `auto-climb: done` | Trượt đủ `AUTO_TRAVERSE_MS` (kèm rung ngắn) | Kiểm tra bằng mắt robot đã qua vạch vùng Nước. |
| `auto-climb: cancelled` / `auto-climb: cancelled, manual input` | Thoát chế độ leo, hoặc bấm ↑ / ← → khi đang tự leo | — |
| `auto-climb: stopped` | Mất tay cầm (failsafe) hoặc hết giờ khi đang tự leo | Có lại tín hiệu: bấm START để tiếp. |
| `match over: outputs stopped` | Hết 3:00 | — |
| `match resumed after a restart, N s left` | Board khởi động lại giữa trận, đồng hồ đã khôi phục (kèm 3 nhịp rung) | Lái tiếp. Sau trận tìm nguyên nhân (thường là pin yếu). Nếu thấy log này trong Pit: giữ SELECT + START 2 s. |
| `menu: release 55 mm (+5), lift 2.75 s (+0.25)` | Vừa đổi khoảng cách nhả hoặc thời gian kéo tời trên menu (đã lưu EEPROM): giá trị đang dùng và số chỉnh | — |
| `menu trims loaded: release 55 mm (+5), lift 2.75 s (+0.25)` | Lúc khởi động: có số chỉnh từ menu trong EEPROM (`NV_TUNE_ADDR`) và đang dùng. Không có dòng này = không chỉnh (hoặc bản ghi hỏng, bỏ qua) | Nếu không nhớ đã chỉnh: mở menu, xem mục `dist` / `lift`, đưa về +0 nếu cần. |
| `settings restored: P2 target GR sort off` | Board khởi động lại giữa trận: profile, màu mục tiêu và lọc màu khi hút của trận này được khôi phục từ EEPROM (`NV_SETTINGS_ADDR`) | Lái tiếp. |
| `hopper restored: 7 balls (or4 gr3), intake on` | Board khởi động lại giữa trận: số bóng trong phễu (tổng, cam, xanh) và hút bật/tắt được khôi phục từ EEPROM (`NV_HOPPER_ADDR`) | Lái tiếp, nhả như bình thường. |
| `hopper count lost at the restart: releases run until the hopper is empty` | Board khởi động lại giữa trận nhưng bản ghi phễu hỏng (sụt áp đúng lúc đang ghi) hoặc trước đó robot đã không đếm được (cảm biến màu mất, không có cảm biến chắn tia). Màn hình `hop ?`, hút tắt | Lái tiếp. R2 / R3 / START nhả đúng màu tới khi phễu rỗng (lâu hơn một chút), L2 xả bóng sai màu; `hop ?` mất sau một lần nhả thấy phễu rỗng. Bật lại hút (R1) nếu cần. |
| `climb: still hanging after a restart, drive locked` | Board khởi động lại khi robot đang treo trên thanh: chế độ leo bật lại, bánh vẫn khoá | Lái tiếp trong chế độ leo (← → trượt, START tự leo tiếp). Không có công tắc đỉnh: robot không tự kéo tời thêm, nếu chưa đủ cao thì giữ ↑. Có công tắc đỉnh: START kéo tiếp tới đỉnh. |
| `restart after the match end: outputs stopped` | Khởi động lại khi trận đã hết | — |
| `profile N: tên` | Đã chọn profile | — |
| `VL53L0X not found: approach macro off` | Không thấy cảm biến khoảng cách (`HAS_DISTANCE 1`) | Kiểm tra dây I²C, nguồn, thư viện VL53L0X. Nếu cảm biến màu cũng lỗi: hai cảm biến trùng địa chỉ 0x29 (xem [layout.md](layout.md)). Giữ R3 sẽ không làm gì. |
| `approach: started` | Bắt đầu tự tới núi (giữ R3) | — |
| `approach: at the mountain, releasing` | Đã tới khoảng cách nhả, bắt đầu nhả bóng đúng màu | — |
| `approach: done` | Đã nhả xong (kèm rung ngắn) | Thả R3, lái tiếp |
| `approach: release timeout` | Nhả quá `APPROACH_RELEASE_MS` mà chưa xong | Kiểm tra cổng phễu, bóng kẹt |
| `approach: no distance sensor` | Giữ R3 nhưng không có số đo (chưa lắp, `HAS_DISTANCE 0`, hoặc cảm biến lỗi) | Căn và nhả bằng tay (R2) |
| `approach: nothing in range` | Không thấy gì gần hơn `APPROACH_RANGE_MM` | Lái gần núi hơn, quay mặt trước thẳng vào núi |
| `approach: blocked in climb mode` | Giữ R3 khi đang ở chế độ leo | Thoát chế độ leo trước |
| `approach: started, creeping to the line` | Giữ R3, không có số đo khoảng cách nhưng có cảm biến vạch (`HAS_LINE_SENSORS 1`): robot bò chậm tới vạch | Nếu không muốn: thả R3 |
| `approach: square on the line` | Cả hai cảm biến vạch đã thấy vạch: robot đã vuông góc với vạch | — |
| `approach: at the line, releasing` | Đã đứng ở vạch 0.3 s, bắt đầu nhả bóng đúng màu | — |
| `approach: only one line sensor found the line` | Một cảm biến thấy vạch nhưng cảm biến kia không thấy trong `LINE_SQUARE_MS`: huỷ, không nhả | Vạch ngắn/cong, bóng nằm dưới cảm biến, hoặc một cảm biến chỉnh sai (xem đèn trên module). Căn tay rồi R2. |
| `approach: could not square on the line` | Có cảm biến khoảng cách: chỉ một cảm biến vạch thấy vạch gần núi. Robot vẫn tới khoảng cách nhả, không vuông góc | Như trên. Quay thẳng robot trước khi giữ R3. |
| `approach: slot steps need the distance sensor` | Bấm D-pad ↓ khi đang bò tới vạch (không có cảm biến khoảng cách) | Không có tác dụng; mọi bóng nhả ở vạch. |
| `approach: blocked, arm is lowered` | Tay cờ đang hạ, sẽ chạm núi | Dựng tay cờ (△) rồi thử lại |
| `approach: cancelled, climb mode or arm lowered` | Vào chế độ leo hoặc hạ tay cờ khi macro đang chạy | — |
| `approach: cancelled, R3 released` | Thả R3 giữa chừng | — |
| `approach: driver override` | Người lái đẩy cần mạnh khi macro đang chạy | — |
| `approach: target lost` | Mất số đo hoặc vật ra khỏi tầm > `APPROACH_LOST_MS` khi đang tới | Robot đi lệch khỏi núi hoặc cảm biến lỗi. Căn lại, thử lại. |
| `approach: timeout, target not reached` | Sau `APPROACH_TIMEOUT_MS` vẫn chưa tới | Robot bị chặn (bóng, robot khác) hoặc `APPROACH_MIN` quá nhỏ để nhích |
| `reset` | Đã reset sau trận | — |

## Lỗi robot tự xử lý

| Lỗi | Phát hiện | Robot làm |
|---|---|---|
| Mất tín hiệu PS2 | Không có gói tin > 100 ms | Dừng mọi động cơ, roller, tời. Chạy lại khi có tín hiệu. |
| Bộ thu PS2 chưa sẵn sàng | Lỗi cấu hình khi khởi động | Thử lại mỗi 1 s, robot đứng yên. |
| Mới bật nguồn | 300 ms đầu | Giữ mọi đầu ra ở 0 (tránh giật khi nguồn chưa ổn định). |
| Thiếu cảm biến màu lúc khởi động, hoặc mất giữa trận (`HAS_COLOUR_SENSOR 1`) | `hal_colourOk()` = false: chip không trả lời I²C 3 lần liên tiếp, số đo vô lý, hoặc số đo đứng yên 2 s. Log `colour sensor lost: ...` một lần | Như không có cảm biến màu: gom hết, R2 / L2 / START / R3 nhả **mọi** bóng theo thời gian (3 s, hoặc tới khi cảm biến tia đếm hết). Không cần nạp lại. Driver tự cài lại chip khi nó trả lời lại. Lọc màu chỉ quay lại khi cảm biến chạy tốt 2 s liền **và** phễu chắc chắn rỗng (`colour sensor back`), để cảm biến chập chờn không đổi chế độ giữa lúc nhả và số đếm không lẫn bóng hút lúc mất cảm biến. |
| Bóng kẹt | Bóng ở cổ hút > `JAM_MS` | Quay ngược 0.4 s. |
| Phễu rỗng khi nhả | Không có bóng > `FEED_TIMEOUT_MS` | Dừng nhả, đặt số đếm về 0. |
| Số đếm thiếu | Cảm biến thấy bóng chưa đếm | Tự cộng vào số đếm. |
| Móc chưa chạm thanh | Công tắc móc mở | Không cho chạy tời. |
| Hết giờ | Đồng hồ robot ≥ 3:00 | Dừng tất cả, bỏ qua mọi nút. |
| Tự tới núi: mất số đo khoảng cách | Số đo −1 hoặc ngoài tầm > `APPROACH_LOST_MS` | Huỷ macro, đứng yên, log `approach: target lost`. Khi đang nhả thì chỉ ngừng chỉnh khoảng cách, vẫn nhả tiếp. |
| Tự tới núi không tới được | Quá `APPROACH_TIMEOUT_MS` | Huỷ macro, đứng yên cho đến khi thả R3. |
| Board khởi động lại giữa trận | Có bản ghi đồng hồ trong EEPROM lúc khởi động | Chạy tiếp đồng hồ trận, vẫn dừng đúng 3:00. |
| Mất IMU giữa trận | Đọc góc ra NAN | Về lái theo robot, tắt giữ hướng, log một lần. Không tự bật lại khi IMU chạy lại: chờ người lái bấm D-pad →. |
| Giá trị điều khiển ngoài khoảng | Mọi lệnh | Giới hạn: động cơ −1..1, servo 0–180°. |

## Lỗi robot **không** tự xử lý được

| Lỗi | Hậu quả | Phòng tránh |
|---|---|---|
| Board khởi động lại giữa trận | Mất ≈ 1.5 s điều khiển, tay cờ về △. Đồng hồ được khôi phục (robot vẫn dừng ở 3:00), profile / màu mục tiêu / lọc màu, số bóng trong phễu và hút bật/tắt cũng được khôi phục. Bản ghi phễu hỏng: `hop ?`, hút tắt, lần nhả chạy tới khi phễu rỗng. | Pin đầy mỗi trận. Không cho nhiều servo MG996R kẹt cùng lúc. Dựng tay cờ nếu cần. |
| Một bánh không quay (đứt dây, hỏng hộp số) | Robot chạy lệch | Kiểm tra 4 hướng trước mỗi trận. Mang động cơ dự phòng (R08 cho phép thay cùng loại). |
| Cảm biến màu đọc sai do ánh sáng | Nhả nhầm màu, −3 mỗi bóng | Hiệu chỉnh tại sân (quick-config.md §3), ống che sáng. |
| Công tắc móc hỏng (luôn mở) | Không leo được | Đặt `HAS_HOOK_SWITCH 0` và nạp lại (leo bằng mắt). |
| Công tắc móc hỏng (luôn đóng) | Tời chạy khi móc chưa chạm, có thể kéo hỏng cơ cấu | Kiểm tra công tắc trước trận: bấm tay vào móc, xem log. |
| Số đếm bóng lệch | Chip số bóng sai, cảnh báo đầy sai | Nguyên nhân chính (2 bóng cùng màu dính nhau, cảm biến không thấy khe hở) đã sửa bằng `BALL_PASS_MS`; cần đặt đúng giá trị cho robot thật. Đếm chính xác tuyệt đối: lắp cảm biến IR ở cửa phễu (`HAS_HOPPER_BEAM`). |
| Pin yếu | Robot chậm dần, dễ sụt áp. Có cầu phân áp: màn hình hiện số vôn kèm `!` (dưới `BATT_WARN_V`) và tay cầm rung mỗi 10 s | Đo pin trước trận (≥ 8.2 V). Đo pin trong code chỉ có khi lắp cầu phân áp. |
| Con quay trôi (IMU) | Lái theo sân lệch dần (thường khoảng 1°/phút), lệch nhiều hơn nếu robot bị xê dịch lúc bật nguồn | Để robot đứng yên khi bật nguồn. Lệch thì quay robot ra xa người lái, bấm D-pad →. |

## Kiểm tra trước trận (2 phút)

1. Pin ≥ 8.2 V.
2. Log khởi động không có `RESET CAUSE: brown-out`, `PS2 not found`, `TCS34725 not found`, `VL53L0X not found` (nếu `HAS_DISTANCE 1`), `second VL53L0X not found` (nếu `HAS_DISTANCE2 1`), `INA219 not found` (nếu `HAS_POWER_MONITOR 1`), `MPU6050 not found` (nếu `HAS_IMU 1`).
3. Chạy tiến, lùi, ngang trái, ngang phải, xoay: đúng hướng. Nếu có IMU: log khởi động không có `MPU6050 not found`; bấm L3, quay robot 90° rồi đẩy cần lên: robot phải chạy ra xa người lái; bấm L3 lần nữa để tắt.
4. Hút 1 cam + 1 xanh với mục tiêu Cam: bóng xanh bị nhổ ra, log `hop=1(or1 gr0)`.
5. Giữ R2: bóng cam ra.
6. △ ✕ ○: tay cờ đúng góc.
7. Chế độ leo: bấm tay vào công tắc móc, ↑ thì tời quay. Thả công tắc thì tời không quay.
8. Giữ SELECT + START 2 giây để đồng hồ trận về 3:00 (tắt/bật nguồn **không** đủ), rồi chọn profile.
