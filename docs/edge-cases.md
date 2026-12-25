# Tình huống đặc biệt

Mỗi dòng: tình huống, robot làm gì, và đã được test chưa.

Cột "Kiểm chứng":
- **Test**: có trong `firmware/test/host_test.cpp` và `sim/test/fw_test.js`.
- **Mô phỏng**: đã chạy trong trình mô phỏng.
- **Chưa**: chưa kiểm chứng, cần thử trên robot thật.

## Bóng và phễu

| Tình huống | Robot làm gì | Kiểm chứng |
|---|---|---|
| Hút phải bóng sai màu | Cảm biến ở cổ trên đọc màu khi bóng lên tới đỉnh đường nâng. Roller (và băng) quay ngược với lực `INTAKE_SORT_REJECT` trong `REJECT_MS` + thời gian bóng đi xuống hết băng (`BALL_LIFT_MM` / `BALL_LIFT_MM_S`), mặc định 0.3 + 1.05 = 1.35 s, rồi nhổ bóng ra ở miệng hút. Không đếm. Không có đường nâng (`BALL_LIFT_MM 0`): 0.3 s. | Test, Mô phỏng |
| Đã nghiêng máng (`HAS_CHUTE_TILT`) rồi giữ R3 | Macro vẫn nhả ở `GATE_OPEN` (máng đúng thiết kế), vì các khoảng cách nhả đo cho góc đó. Góc nhắm giữ nguyên cho lần nhả tay sau. | Test |
| Vừa chạy vừa đẩy cần phải lên/xuống | Không đổi góc máng: chỉ khi cần trái thả (robot đứng yên) trục Y mới nhắm máng. | Test, Mô phỏng |
| Máng dốc nhất khi robot đứng sát núi | Mép máng hạ thấp chạm núi trước mặt robot: trình mô phỏng đẩy robot lùi tới chỗ máng vừa chạm. Robot thật: chỉnh `CHUTE_AIM_MAX` để mép không chạm. | Mô phỏng |
| Đang nhả bóng sai màu thì còn bóng khác trên băng (vừa hút, chưa tới cảm biến) | Băng chạy ngược nên các bóng đó cũng đi xuống và ra sàn trước miệng hút. Chúng không được đếm và robot hút lại được. | Mô phỏng |
| Bóng sai màu chưa xuống hết băng thì roller đã hút lại (băng thật chậm hơn `BALL_LIFT_MM_S`) | Bóng đi lên lại, cảm biến đọc lại và nhả lại: mất thời gian nhưng không đếm nhầm. Đo lại `BALL_LIFT_MM_S` (quick-config.md). | Mô phỏng |
| Nhả bóng (cổng mở) trong khi còn bóng trên băng | Tấm gạt che đường xuống băng chỉ ở cổ trên. Bóng đang ở lưng chừng băng đi xuống và ra miệng hút (không lên núi). | Mô phỏng |
| Phễu đầy (`HOPPER_CAP`) | Tự tắt hút, nhổ bóng tiếp theo ra, rung nhẹ báo đầy. | Test |
| Cảm biến đọc ra màu lạ (`UNKNOWN`) | Khi hút có lọc màu: coi là sai màu, nhổ ra. Khi gom hết: đếm như bóng cam. | Test |
| Giữ R2 nhưng phễu không còn bóng đúng màu | Đưa từng bóng qua cảm biến, kéo bóng sai màu vào lại. Sau khi mọi bóng đều bị giữ lại một vòng thì dừng. Không nhả nhầm. | Test |
| Giữ R2 nhưng phễu rỗng | Sau 0.9 s không có bóng (`FEED_TIMEOUT_MS`): đặt số đếm về 0, log "release: hopper empty", đóng cổng. | Test |
| Nhả (R2, L2, START, R3) đến khi phễu rỗng nhưng số đếm sai | Phễu rỗng nghĩa là mọi bóng đã ra, nên số bóng đẩy ra (theo màu) là số thật. Robot so với số đếm lúc bắt đầu nhả, log một lần "count was N off (or+1 gr+0)" (`+` đếm thừa, `−` đếm thiếu), đặt số đếm về 0 và giữ độ lệch tổng trong trạng thái (`countOff`). Đếm đúng thì không log. Nhả bị ngắt giữa chừng (thả nút) thì lần nhả sau so từ số đếm mới. Nhả R2 dừng khi hết bóng màu mục tiêu theo số đếm (phễu chưa rỗng) thì không so được. Có cảm biến tia: mỗi lần số đếm theo màu được sửa theo tia cũng log độ lệch như vậy. | Test |
| Vẫn giữ R2 sau khi đã nhả xong | Đóng cổng và chờ thả nút. Thả rồi bấm lại mới nhả tiếp. | Test |
| Khi bắt đầu nhả đã có sẵn một bóng nằm ở cảm biến (lăn xuống lúc robot đang chạy) | Đọc màu bóng đó như bóng mới: đúng màu thì đẩy ra, sai màu thì kéo vào lại ngay (không bao giờ đẩy nhầm ra). | Test |
| Số đếm sai (robot nghĩ không còn bóng xanh nhưng thật ra còn) | L2 (xả sai màu) **không** dựa vào số đếm, vẫn đưa từng bóng qua cảm biến. Khi cảm biến thấy bóng chưa được đếm, số đếm tự sửa. | Test |
| Bóng kẹt ở cổ hút > 1.5 s (`JAM_MS`) | Roller quay ngược 0.4 s để gỡ, log "intake jam: reversing". | Test |
| Kéo bóng vào lại (pha KEEP) mà roller hút luôn bóng dưới sàn | Roller kéo vào chậm (`INTAKE_KEEP` 0.5), không đủ để hút bóng sàn. | Mô phỏng |
| Hai, ba bóng **cùng màu** dính nhau đi qua cảm biến (cảm biến không thấy khe hở giữa chúng; trước đây là nguyên nhân số đếm thiếu, ví dụ đếm 1+1, thật ra 2+5) | Khi roller đang hút: thấy cùng một màu lâu hơn 1.5 × `BALL_PASS_MS` thì coi bóng trước đã vào phễu và bóng sau đang tới: đếm thêm 1. Không đếm thêm nếu việc đó làm phễu "đầy" (bóng cuối phải được thấy đi vào). | Test, Mô phỏng (8 lần hút thử: 7 lần đúng hoàn toàn, 1 lần thiếu 1 bóng khi phễu gần đầy; trước khi sửa cả 8 lần đều thiếu 1–6 bóng) |
| Một bóng kẹt trước cảm biến trong khi roller hút | Lúc đầu bị đếm như nhiều bóng dính nhau; khi báo kẹt (`JAM_MS`) số bóng đếm thêm được trừ lại, log "intake jam: split balls not counted". | Test |
| Bóng đi qua cảm biến chậm hơn `BALL_PASS_MS` × 1.5 (roller yếu, bóng móp) | Bị đếm thừa. Tăng `BALL_PASS_MS`, hoặc đặt 0 để tắt. | Chưa |
| Cảm biến màu hỏng giữa trận (lỏng dây I²C, chip bị reset do sụt áp) hoặc không thấy lúc khởi động | Driver báo mất (`hal_colourOk()` = false) sau 3 lần chip không trả lời (≈ 0.3 s) hoặc 2 s số đo đứng yên. Robot log "colour sensor lost: no sorting, timed release of everything" **một lần** và từ đó làm như không có cảm biến màu (dòng dưới), kể cả khi đang nhả dở (chuyển sang nhả theo thời gian). Số đếm trước đó giữ nguyên tới lần nhả; bóng hút sau đó không được đếm, màn hình `hop ?`. **Cảm biến chập chờn trở lại:** chỉ bật lọc màu lại khi cảm biến tốt liên tục `COLOUR_RECOVER_MS` (2 s) **và** phễu chắc chắn rỗng (một lần nhả theo thời gian vừa xong, hoặc đặt lại trận, và roller chưa hút từ đó), không lúc đang nhả; log "colour sensor back: sorting on", số đếm bắt đầu từ 0. Trước đây R2 / L2 chỉ mở cổng 0.9 s nên phần lớn bóng còn lại trong phễu. Trình mô phỏng: nút "Hỏng cảm biến màu". | Test |
| Không lắp cảm biến màu (`HAS_COLOUR_SENSOR 0`) | Hút gom hết: không lọc màu, không nhổ bóng, không báo kẹt (SELECT và D-pad ← không có tác dụng). R2, L2, START và R3 đều nhả **mọi** bóng theo thời gian rồi tự đóng cổng, log "release: timed release done (no colour sensor)": có cảm biến tia thì dừng khi số đếm về 0 (thêm `RELEASE_MS_PER_BALL` cho bóng cuối); không có thì robot không biết số bóng (màn hình `hop 0`, không tự tắt hút khi đầy) nên nhả đủ thời gian của một phễu đầy, `HOPPER_CAP` × `RELEASE_MS_PER_BALL` = 12 × 250 ms = 3 s. START vẫn chạy khi số đếm là 0 (trước đây không làm gì), R3 chờ nhả xong mới báo xong (trước đây báo xong ngay, không nhả). | Test |

## Tay cờ

| Tình huống | Robot làm gì | Kiểm chứng |
|---|---|---|
| Bấm ✕ khi đang chạy nhanh | Tay cờ hạ với tốc độ 60°/s. Khi tay dưới 60°, tốc độ chạy bị giới hạn 50 % (`ARM_DOWN_CAP`). | Test |
| Bấm D-pad ↑↓ khi tay không ở vị trí cắm | Bỏ qua (trim chỉ có tác dụng ở vị trí cắm). | Test |
| Cờ rơi ngoài lỗ | Cờ nằm trên sàn. Robot không tự tránh: người lái phải đi vòng (cán qua = cảnh cáo P10). | Mô phỏng |

## Leo thanh

| Tình huống | Robot làm gì | Kiểm chứng |
|---|---|---|
| Bấm L2 + R2 lỡ tay | Chỉ vào chế độ leo, chưa chạy gì. Bấm lại L2 + R2 hoặc SELECT để thoát. | Test |
| Bấm tự leo khi móc chưa chạm thanh | Chờ tối đa 1.5 s cho móc vào (người lái được trượt để căn), tời không chạy. Không vào: huỷ, rung mạnh, log "auto-climb: hook not on the bar". | Test |
| Công tắc móc rung (đóng/mở chớp nhoáng) khi căn móc | Đếm lại từ đầu: phải đóng liền 0.15 s mới kéo tời. | Test |
| Kéo tời bằng tay khi móc chưa chạm | Tời không chạy (khoá theo công tắc móc). | Test |
| Robot đã treo (tời chạy ≥ `LIFT_LOCKOUT_MS`, 0.25 s) | Khoá bánh xe để không tự quay khi treo. Khoá phải đến **trước** lúc bánh rời sàn (mô phỏng: bánh rời sàn ở 20 mm = 0.33 s kéo), nên không có lệnh bánh nào khi bánh đang lơ lửng. | Test, e2e |
| Giữ ↑ (kéo tay) khi tời đã tới đỉnh | Có công tắc đỉnh (`HAS_LIFT_LIMIT`): tời dừng ngay khi công tắc đóng, log "climb: top of the lift, winch stopped" một lần (chỉ khi công tắc dừng tời đang chạy), servo không bị kẹt. Robot tụt khỏi đỉnh (công tắc mở): ↑ kéo lại được. Không có công tắc: giới hạn mềm, tời dừng khi đã chạy tổng cộng `MANUAL_LIFT_CAP_MS` (3.5 s, tính cả tự leo) trong trận, log "climb: lift time cap" một lần, màn hình `cap`; nhả rồi bấm lại ↑ được kéo thêm từng nhịp `MANUAL_LIFT_BURST_MS` (0.3 s). Trước giới hạn đó tời vẫn có thể kẹt ở điểm chặn trên tối đa khoảng 1 s. | Test, mô phỏng |
| Tự leo: công tắc đỉnh không đóng (hỏng, đứt dây) | Bước kéo dừng sau `AUTO_LIFT_MS` như khi không có công tắc, log "top switch not reached". | Test |
| Board khởi động lại khi robot treo **ở đỉnh** (công tắc đỉnh đóng) hoặc **ở cuối thanh** | Công tắc đọc là đóng ngay từ lần đọc đầu, tời / trượt về phía cuối bị chặn như trước, màn hình hiện `top` / `end`. **Không** log "winch stopped" / "traverse stopped" (lúc đó tời và trượt không chạy, log cũ nói sai). Robot tụt xuống rồi ↑ kéo lại tới đỉnh: log như thường. | Test, mô phỏng (e2e `balanced`: sụt áp khi treo ở đỉnh) |
| Giữ → (trượt) tới cuối thanh | Có công tắc cuối thanh (`HAS_TRAVERSE_END`): dừng ở cuối thanh, log "climb: end of the bar, traverse stopped", ← vẫn lùi được. Tự leo đang trượt: xong luôn ("auto-climb: done, end of the bar"). Không có công tắc: servo trượt kẹt ở trụ đỡ (~2.5 A, có thể sụt áp). | Test, mô phỏng |
| Công tắc cuối thanh đóng khi robot còn trên sàn (cần gạt chạm tường lúc vào chế độ leo) | Bị bỏ qua (log một lần) đến khi nó mở lại. Chỉ đọc trong chế độ leo, nên chạm tường khi lái bình thường không làm gì. | Test |
| Công tắc đỉnh đóng khi robot còn trên sàn (kẹt, đấu sai) | Bị bỏ qua (log một lần) đến khi nó mở lại, nên không làm robot treo thấp. | Test |
| Đang tự leo mà người lái bấm ↑ hoặc ← → | Huỷ tự leo, chuyển sang điều khiển tay. | Test |
| Móc chạm thanh rồi trượt ra khi đang kéo (tự leo) | Tời dừng ngay khi công tắc mở. Mở quá 0.25 s: huỷ tự leo, rung mạnh, log "auto-climb: hook slipped off the bar". | Test |
| Móc chạm thanh rồi trượt ra khi kéo tay (↑) | Sau `LIFT_LOCKOUT_MS` (0.25 s) kéo, khoá không còn dựa vào công tắc (để công tắc rung không làm robot rơi). Người lái phải dừng. | Chưa |
| Đang treo mà công tắc móc mở (tự leo) | Dừng trượt. Mở quá 0.25 s: huỷ, log "auto-climb: hook switch open while hanging". Trượt tay (← →) vẫn chạy. | Test |
| Robot đung đưa / xoay lắc trên móc sau khi kéo | Có IMU: chờ hết xoay lắc (tối đa 2 s) rồi mới trượt; xoay mạnh khi đang trượt thì tạm dừng trượt. Không IMU: chờ cố định 0.8 s. IMU chỉ đo xoay quanh trục đứng, không đo lắc trước/sau. | Test, mô phỏng |
| Mất tay cầm khi đang tự leo | Tời và trượt dừng, tự leo bị huỷ (không tự chạy tiếp khi có lại tín hiệu). Bấm START để tiếp. | Test |
| Tời kẹt ở đỉnh, có mạch đo dòng (`HAS_POWER_MONITOR`) | Đã treo, tời chạy mà dòng tổng > `WINCH_STALL_A` (2 A) liền 0.3 s: dừng tời, log "climb: winch stalled", màn hình `stl`. Giữ ↑ không kéo tiếp; nhả rồi bấm lại ↑ thì thử lại (còn kẹt thì lại dừng sau 0.3 s). Tự leo: coi như tới đỉnh, sang bước chờ. Có cả công tắc đỉnh: cái nào tới trước thì dừng. | Test, mô phỏng (e2e `sensors`: dừng trong 0.45 s sau khi tới đỉnh) |
| Dòng cao khi bánh còn trên sàn (chạy nhanh, roller kẹt) | Không tính là tời kẹt: chỉ xét khi tời đang chạy **và** robot đã treo. | Test |
| Mạch đo dòng hỏng / không lắp | Dòng = NAN: không bao giờ báo kẹt, tời dừng theo công tắc đỉnh hoặc giới hạn thời gian như trước. | Test |
| Trượt qua vạch trên thanh (`HAS_BAR_MARK`) | Trượt →: lúc cảm biến trên móc thấy vạch, log "climb: bar mark, hook in Water", rung ngắn, màn hình thêm `W`; tự leo xong luôn. Trượt ← qua vạch: mất `W`. Chỉ tính lúc vạch **bắt đầu** được thấy (cạnh lên), nên đứng yên trên vạch không log lại. | Test, mô phỏng |
| Cảm biến vạch trên thanh không thấy vạch (bẩn, lệch, rơi băng dính) | Tự leo trượt theo `AUTO_TRAVERSE_MS` hoặc tới công tắc cuối thanh như khi không lắp. Không có `W` trên màn hình: người lái nhìn bằng mắt. | Test |
| Board khởi động lại sau khi đã qua vạch | Robot không nhớ đã qua vạch (không lưu EEPROM): `W` mất tới lần qua vạch sau. Móc vẫn ở vùng Nước; trượt thêm → tới công tắc cuối thanh (nếu có) là an toàn. | Chưa |
| Board khởi động lại khi đang treo | Robot nhớ là đang treo (bản ghi EEPROM): chế độ leo bật lại, bánh vẫn khoá. Cóc giữ robot. Xem dòng "Board khởi động lại khi robot đang treo" ở mục Trận đấu. | Test |
| Hết 3:00 khi đang treo | Tắt tời và động cơ trượt. Cóc cơ khí giữ robot. | Test (phần code) |

## Chạy sát núi (đáy robot)

| Tình huống | Robot làm gì | Kiểm chứng |
|---|---|---|
| Góc robot chạm góc vuông của bậc dưới cùng khi đi men theo núi | Đáy vát góc (hoặc tròn) + váy chắn + con lăn góc ([layout.md](layout.md) mục 6): mặt vát / con lăn đẩy robot trượt khỏi góc, robot đi tiếp. Thân chữ nhật cũ thì bị ghì lại, phải lùi ra. | Mô phỏng (`basecorner`); robot thật: chưa |
| Đi qua khe giữa hai núi (316–340 mm, núi hình bo tròn không đều) khi đang xoay chéo | Đáy vát 40 mm rộng tới ≈ 344 mm khi chéo (thân vuông ≈ 396 mm) nên bị kẹt giữa hai núi. Tự chơi giữ robot thẳng theo làn khi đi giữa các núi; người lái phải xoay thẳng trước khi vào khe. Đáy vát 60 mm (322 mm) lọt khi chéo đúng 45° (311) nhưng có thể kẹt ở khe hẹp nhất 316 mm; bát giác đều (303 mm) hay tròn (280 mm) lọt mọi khe ở mọi góc. | Mô phỏng (Tự chơi, `basegap`) |
| Bánh chạm mép bậc 15 mm | Không xảy ra với váy chắn: mép dưới váy (5 mm) chạm mặt đứng của bậc trước bánh, robot không leo lên bậc. | Chưa (robot thật) |

## Tự tới núi (giữ R3, `HAS_DISTANCE`)

| Tình huống | Robot làm gì | Kiểm chứng |
|---|---|---|
| Giữ R3, núi cách 50 cm | Chạy thẳng tới, tối đa 45 %, chậm dần khi gần, dừng ở ≈ 5 cm, đứng 0.3 s, nhả bóng đúng màu, rung ngắn, đứng yên. | Test, mô phỏng (2 bóng xanh lên Slot 3) |
| Đứng quá gần núi (< 3 cm) | Lùi chậm về khoảng cách nhả. | Test |
| Thả R3 giữa chừng | Dừng macro ngay, ngừng nhả, cần trái điều khiển lại. | Test |
| Đẩy cần mạnh khi đang giữ R3 | Người lái giành quyền lái ngay. Macro không chạy lại cho đến khi thả R3. | Test |
| Vẫn giữ R3 sau khi nhả xong | Đứng yên (theo cần trái), không nhả lại. Thả R3 rồi giữ lại để nhả lần nữa. | Test |
| Không có cảm biến / `HAS_DISTANCE 0` | Không làm gì, log "approach: no distance sensor". | Test |
| Không thấy gì trong 60 cm | Không làm gì, log "approach: nothing in range". | Test |
| Mất số đo khi đang tới | Đứng yên; sau 0.2 s huỷ, log "approach: target lost". | Test |
| Bị chặn, không tới được (bóng, robot khác) | Sau 4 s huỷ, log "approach: timeout, target not reached". | Test |
| Đang ở chế độ leo / đã treo | Không chạy, log "approach: blocked in climb mode". | Test |
| Tay cờ đang hạ (cắm cờ) | Không chạy (tay cờ sẽ chạm núi), log "approach: blocked, arm is lowered". | Test |
| Hết 3:00 hoặc mất PS2 khi đang chạy | Dừng như mọi tính năng. Có tín hiệu lại mà vẫn giữ R3: không tự chạy tiếp, phải thả R3 rồi giữ lại. | Test (phần code) |
| Robot không vuông góc với thành núi, có **hai** cảm biến khoảng cách (`HAS_DISTANCE2 1`) | Lấy độ chênh hai khoảng cách (trái − phải): vừa tiến vừa xoay cho tới khi chênh ≤ `DIST2_TOL_MM` (≈ 2°); tới đúng khoảng cách mà còn lệch thì xoay tại chỗ, chỉ nhả khi đã vuông góc. Khoảng cách dùng là trung bình hai số. Không cần vạch trên sân. | Test, mô phỏng (bench: 100 % bóng đúng Slot; e2e `sensors`: lệch 8° → 180 ± 3°, mọi bóng xanh vào Slot 3) |
| Một trong hai cảm biến khoảng cách nhìn ra ngoài mép núi (robot đứng lệch ngang) | Chênh > `DIST2_MAX_SKEW_MM` (60 mm) hoặc một số đo hỏng: không xoay theo chênh, dùng số **gần hơn** (cảm biến đang nhìn vào núi), chạy như chỉ có một cảm biến. | Test |
| Cảm biến khoảng cách thứ hai không tìm thấy / hỏng | Số đo -1: R3 chạy như chỉ có cảm biến thứ nhất, log lúc khởi động "second VL53L0X not found". | Test |
| Robot không vuông góc với thành núi | Không có cảm biến vạch: cảm biến đo xiên, robot vẫn dừng ở khoảng cách đo được; bóng có thể rơi cạnh núi hoặc slot thấp hơn. Người lái phải quay thẳng trước khi giữ R3. Có cảm biến vạch (`HAS_LINE_SENSORS 1`): khi qua vạch quanh khu núi, robot xoay quanh góc đã thấy vạch cho tới khi góc kia cũng thấy, rồi mới tiến tiếp. | Test, mô phỏng (lệch 22° → còn < 1°, 4 bóng xanh vào Slot 3; không có cảm biến vạch: vào Slot 1) |
| Giữ R3, không có cảm biến khoảng cách, có cảm biến vạch | Bò thẳng 20 %, dừng ở vạch đầu tiên cả hai cảm biến thấy, xoay vuông góc, đứng 0.3 s, nhả. | Test, mô phỏng |
| Bò tới vạch nhưng vạch trước mặt không phải vạch khu núi (vạch khu xuất phát, khu nạp, Fire Zone) | Vẫn dừng và nhả ở vạch đó: robot không biết đó là vạch nào. Chỉ giữ R3 khi trước mặt là vạch mình muốn. | Chưa |
| Chỉ một cảm biến vạch thấy vạch (vạch ngắn, cong, bóng dưới cảm biến) | Sau `LINE_SQUARE_MS` (1.5 s): không có cảm biến khoảng cách thì huỷ, không nhả; có thì bỏ qua bước xoay, vẫn tới khoảng cách nhả. | Test |
| Không có vạch nào trước mặt | Bò tới khi hết `APPROACH_TIMEOUT_MS` (4 s, ≈ 50 cm) rồi huỷ, log "approach: timeout, target not reached". | Test |
| Robot bị nhấc lên khi đang bò tới vạch | Cảm biến không thấy vạch (mô phỏng: trả 0), robot bò tới hết thời gian rồi dừng. | Mô phỏng |
| Giữ R3 rồi bấm D-pad ↓ (nhả theo bậc) | Lùi/tiến tới `APPROACH_SLOT1_MM`, nhả 1 bóng; tiến tới `APPROACH_SLOT2_MM`, nhả 1 bóng; tiến tới `APPROACH_TARGET_MM`, nhả hết số còn lại. Bóng sai màu vẫn được giữ lại. | Test, mô phỏng (núi nhận 1 / 1 / 2 bóng ở Slot 1 / 2 / 3) |
| Nhả theo bậc khi phễu chỉ còn 1 bóng đúng màu | Nhả nó ở bậc Slot 1 rồi kết thúc (rung, log "approach: done"). | Test |
| Bấm D-pad ↓ khi robot đã bắt đầu nhả | Không đổi gì: mọi bóng vẫn vào Slot 3. | Test |
| Slot đã đầy | Bóng lăn ra slot thấp hơn kế tiếp (Slot 3 → 2 → 1), Slot 1 đầy thì rơi xuống sàn. (Mô hình của trình mô phỏng, chưa thử trên núi thật.) | Mô phỏng |
| Bóng rơi lên bậc trang trí (giữa Slot 1 và Slot 2) | Luật V4: bóng xanh ở đó 0 điểm, bóng cam −3. Robot không biết bóng nằm đâu; `APPROACH_SLOT1_MM` đặt xa hơn dải bậc trang trí (máng mặc định: 127–172 mm) để bóng "Slot 1" qua khỏi bậc này. Tab **Máng nhả** cho dải bậc trang trí của mỗi thiết kế máng. Bậc trang trí đầy thì bóng lăn xuống Slot 1. | Test, mô phỏng |
| Cảm biến thấy tường sân / robot khác thay vì núi | Macro không phân biệt được: vẫn chạy tới và nhả. Chỉ giữ R3 khi mặt trước nhìn thẳng vào núi. | Chưa |

## Lái theo sân và giữ hướng (IMU)

| Tình huống | Robot làm gì | Kiểm chứng |
|---|---|---|
| Không có IMU (`HAS_IMU 0`) hoặc IMU hỏng từ lúc bật nguồn | Bấm L3 chỉ ghi log, robot lái theo robot như bình thường, không giữ hướng. | Test |
| Bắt đầu trận | Hướng "phía trước" = hướng robot ở lần chạm tay cầm đầu tiên. Đặt robot quay mặt ra xa người lái trong khu xuất phát. | Test |
| Robot bị đẩy lệch hướng khi đang chạy (không xoay) | Giữ hướng xoay robot về hướng cũ, lực bù tối đa `HOLD_MAX_W`. 20° về lại trong khoảng 1 s (mô phỏng). | Test, Mô phỏng |
| Người lái vừa xoay xong rồi chạy tiếp | Chờ `HOLD_SETTLE_MS` (0.3 s) rồi mới chốt hướng mới: không giật ngược về hướng trước khi xoay. | Test |
| Người lái xoay (cần phải) | Thôi giữ hướng ngay, không chống lại người lái. | Test |
| Thả hết cần khi robot đang lệch hướng | Không xoay, không bò: bánh đứng yên. | Test |
| Chế độ leo, đang treo, hoặc đang giữ R3 | Không giữ hướng. | Test (chế độ leo) |
| Mất IMU giữa trận | Về lái theo robot, tắt giữ hướng, log một lần. IMU chạy lại: vẫn lái theo robot cho đến khi người lái bấm D-pad →. | Test |
| Board khởi động lại giữa trận (có IMU) | Đo lại sai số con quay 0.5 s (`IMU_CAL_MS`, đã cộng vào `RESUME_GAP_MS`). Lái theo sân tắt; "phía trước" chốt lại ở lần chạm cần đầu tiên: bấm D-pad → khi robot quay ra xa người lái rồi mới bật L3. | Chưa |
| Robot bị xê dịch lúc bật nguồn | Sai số con quay đo sai, hướng trôi nhanh. Tắt/bật lại khi robot đứng yên. | Chưa |
| Thử trong trình mô phỏng | `HAS_IMU: false` mặc định như `config.h`; đặt `true` trong `cfg` (tab "Mã robot") rồi nạp để thử. IMU mô phỏng không trôi. Chip "Tay cầm" hiện "lái theo sân" khi đang bật. | Mô phỏng |

## Chỉnh tại sân (menu trên board)

| Tình huống | Robot làm gì | Kiểm chứng |
|---|---|---|
| Chỉnh khoảng cách nhả / thời gian kéo trên menu rồi tắt nguồn, khởi động lại giữa trận, hoặc đặt lại trận | Số chỉnh giữ nguyên (EEPROM `NV_TUNE_ADDR`, đọc mỗi lần khởi động, không bị xoá khi đặt lại trận), log "menu trims loaded". | Test |
| Bấm nút menu trong trận | Không làm gì: số chỉnh chỉ đổi trước trận. | Test |
| Bản ghi số chỉnh hỏng (sụt áp đúng lúc ghi) hoặc ngoài phạm vi (đổi `MENU_*` trong `config.h`) | Bỏ qua: không chỉnh, dùng đúng `config.h`. | Test |
| Không có cảm biến khoảng cách | Menu bỏ qua mục `dist` (profile → … → lọc màu → `lift`). | Test |
| Tự leo / giới hạn ↑ bằng tay có số chỉnh thời gian kéo | Tự leo kéo `AUTO_LIFT_MS` + chỉnh; giới hạn mềm khi không có công tắc đỉnh là `MANUAL_LIFT_CAP_MS` + chỉnh. Có công tắc đỉnh: công tắc vẫn dừng tời trước. | Test |
| Giữ R3 có số chỉnh khoảng cách | Mọi khoảng cách nhả (Slot 3 và R3 + ↓ cho Slot 1, 2) dịch cùng một lượng. | Test |

## Trận đấu và tay cầm

| Tình huống | Robot làm gì | Kiểm chứng |
|---|---|---|
| Chạm cần trong 10 s chuẩn bị | Đồng hồ robot **bắt đầu chạy** và sẽ dừng sớm. Không được chạm. | Test |
| Chọn profile (START + nút hình) trước trận | Đồng hồ không chạy. | Test |
| Hết 3:00 | Dừng mọi động cơ và roller. Tay cờ giữ góc hiện tại. Mọi nút bị bỏ qua. | Test |
| Muốn chơi lại (sau trận, hoặc sau khi thử robot trong Pit) | Giữ SELECT + START 2 s **khi đồng hồ robot đã chạy** (trong trận, sau 3:00, sau khi khôi phục đồng hồ): reset tất cả, xoá đồng hồ đã lưu, giữ profile, log "reset". | Test |
| Giữ SELECT + START **trước khi đồng hồ chạy** (`WAIT`) | Không làm gì, không log "reset": đang giữ START là chế độ chọn profile. Không cần reset: trước trận robot chưa chạy gì và không có đồng hồ lưu (có thì robot đã chạy tiếp đồng hồ đó). Nếu bấm SELECT trước rồi mới START: SELECT làm đồng hồ chạy, giữ đủ 2 s thì reset về `WAIT` như bình thường. | Test |
| Mất tín hiệu PS2 > 100 ms | Dừng tất cả. Khi có tín hiệu lại thì chạy tiếp, đồng hồ trận vẫn chạy. | Test |
| Tay cầm chưa kết nối lúc bật nguồn | Thử kết nối lại mỗi 1 s. Robot đứng yên cho đến khi có tín hiệu. | Chưa (cần phần cứng) |
| Board khởi động lại giữa trận (sụt áp) | Đọc số giây đã chạy từ EEPROM (lưu mỗi giây), cộng thêm 1 s (phần lẻ của giây cuối không biết: tính đủ) và `RESUME_GAP_MS` cho thời gian board tắt, chạy tiếp đồng hồ. Rung 3 nhịp, log "match resumed after a restart". Robot dừng **sớm** hơn 3:00 thật 0–1 s, không bao giờ muộn (nếu `RESUME_GAP_MS` không nhỏ hơn thời gian khởi động lại thật). Trình mô phỏng: nút "Sụt áp" tắt board 1 s. Profile, màu mục tiêu và lọc màu khi hút cũng được khôi phục (bản ghi `NV_SETTINGS_ADDR`, ghi khi trận bắt đầu và mỗi lần đổi, log "settings restored"); trước đây robot quay về profile 0 (gom cam, lọc màu), nên robot "gieo mầm" sau sụt áp lại nhả bóng cam lên núi. Không khôi phục: hút bật/tắt (tắt, bấm R1) và số bóng trong phễu (về 0). | Test, mô phỏng (nút "Sụt áp"), e2e `sim/test/e2e` |
| Board khởi động lại khi **đang chở bóng** | Robot ghi bản ghi phễu (`NV_HOPPER_ADDR`, 6 byte: cam, xanh, tổng, hút bật, "không biết số", byte kiểm tra) khi trận chạy và mỗi lần số đếm hoặc hút bật/tắt đổi (`HOPPER_SAVE_MS` = 0: ghi ngay, khoảng vài chục lần ghi 2 byte mỗi trận, ít hơn đồng hồ). Khi đồng hồ được khôi phục: số bóng và hút bật/tắt được khôi phục, log "hopper restored: 7 balls (or4 gr3), intake on"; R2 / R3 / START / L2 làm như trước. Bản ghi hỏng (sụt áp đúng lúc đang ghi) hoặc trước đó robot đã không đếm được: **số bóng không biết** (`hop ?`, log "hopper count lost at the restart: releases run until the hopper is empty"), hút tắt; lần nhả không bao giờ dừng sớm vì "còn 0 bóng": nhả đúng màu tới khi phễu rỗng (`FEED_TIMEOUT_MS`) hoặc đã giữ lại `HOPPER_CAP` + 1 bóng sai màu liên tiếp; không có cảm biến màu thì nhả theo giờ đủ một phễu đầy (cả khi có cảm biến chắn tia, vì số của nó cũng mất); cảm biến chắn tia không sửa số màu; START vẫn chạy. Robot biết lại số bóng (= 0) khi một lần nhả thấy phễu rỗng, hoặc khi reset. Trước đây số bóng về 0: R2 / R3 dừng ngay, START không làm gì, bóng đúng màu nằm lại trong phễu (e2e "sower": 3 bóng xanh còn lại ở núi thứ hai). | Test, e2e `sower` |
| Board khởi động lại khi robot **đang treo** trên thanh | Lần đầu robot treo (tời chạy đủ `LIFT_LOCKOUT_MS`) ghi một bản ghi nhỏ vào EEPROM (`NV_CLIMB_ADDR`, ghi 1 lần mỗi trận). Khi đồng hồ được khôi phục, robot khôi phục luôn "đang treo": bật chế độ leo, **khoá bánh**, coi như đã kéo tời xong (tự leo không kéo tời thêm vào điểm chặn trên; ↑ vẫn kéo tay được). Có công tắc đỉnh (`HAS_LIFT_LIMIT`): tự leo kéo tiếp đến khi công tắc đỉnh đóng (đã ở đỉnh thì dừng ngay), nên robot sụt áp lúc đang kéo dở vẫn lên tới đỉnh. Độ cao không được lưu. Log "climb: still hanging after a restart, drive locked". Bản ghi bị xoá cùng đồng hồ (hết trận, SELECT + START). | Test, mô phỏng (nút "Sụt áp" khi đang treo) |
| Pin xuống dưới `BATT_WARN_V` (chỉ khi đo được pin) | Rung 0.2 s mỗi 10 s trong trận; màn hình trạng thái hiện số vôn kèm `!`. Robot vẫn chạy bình thường (không tự giảm tốc). |
| Pin sụt nhất thời khi tải nặng (4 động cơ tăng tốc, tời kéo, servo kẹt) | Số vôn được làm mượt (`BATT_FILTER_MS` 3 s): số trên màn gần như đứng yên, không báo pin yếu oan. Pin yếu thật (sụt kéo dài) được báo sau vài giây. Quanh ngưỡng: đã báo thì chỉ hết báo khi lên trên `BATT_WARN_V` + `BATT_HYST_V`, nên `!` không nhấp nháy. | Test (cả bản C++ và JS) | Test, mô phỏng (bảng mạch mô phỏng có đo pin) |
| Bấm nút menu (SW) trong trận | Bị bỏ qua, menu đóng. Nút đang giữ khi trận kết thúc / reset phải nhả ra rồi bấm lại mới tính. | Test, mô phỏng |
| Nút menu bị rung (bounce) | Chỉ tính khi trạng thái giữ nguyên `MENU_DEBOUNCE_MS` (40 ms). Giữ lâu chỉ đổi giá trị một lần. | Test |
| Chỉnh menu khi chưa kết nối tay cầm | Vẫn chạy (chỉ đổi cài đặt, không có gì chuyển động). Đồng hồ không chạy. | Test |
| Khởi động lại khi trận đáng lẽ đã hết | Dừng luôn, log "restart after the match end". | Test |
| Tắt/bật nguồn trong Pit sau khi thử robot | Robot coi như khởi động lại giữa trận và **chạy tiếp đồng hồ cũ**. Phải giữ SELECT + START 2 s trước khi ra sân. | Test |
| Hai đội dùng tay cầm cùng kênh, nhiễu | Gói tin hỏng bị bỏ qua. Nếu mất > 100 ms: dừng. | Chưa |
