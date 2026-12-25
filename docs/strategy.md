# Chiến thuật ghi điểm nhanh và xử lý sự cố trong trận

Phân tích dựa trên luật thi đấu, tốc độ robot (≈ 0.68 m/s) và mô hình sân trong trình mô phỏng.
**Các con số thời gian là ước tính**: hãy đo lại bằng trình mô phỏng và robot thật (mục 6).

## 1. Ba điều quyết định điểm số

1. **Điểm của cả 4 đội là một.** 2 liên minh (Đỏ, Xanh), mỗi bên 2 đội, cùng chung một điểm trận. Quả bóng cam của đội bạn ghi cũng là 5 điểm của bạn. Phải **chia vai** trước trận.
2. **Leo nhân toàn bộ điểm.** Điểm trận = ⌈điểm nhiệm vụ × (1 + tổng thưởng leo)⌉. Mỗi robot treo ở vùng Nước cộng 0.20, cả 4 robot là ×1.80. Hoà điểm thì xếp hạng theo **tổng hệ số leo**.
3. **Chạy không tốn thời gian, hút và nhả mới tốn.** Mọi khu trên sân cách nhau 1–4 s. Thời gian nằm ở việc hút đủ 12 bóng và nhả từng quả qua cảm biến.

## 2. Mỗi việc đáng bao nhiêu điểm mỗi giây

| Việc | Điểm | Thời gian ước tính | Điểm/giây | Giới hạn |
|---|---|---|---|---|
| Treo vùng Nước | +0.20 × điểm nhiệm vụ | 15–20 s (căn, móc, kéo, trượt) | Với điểm nhiệm vụ 500: **100 điểm**, ≈ 5–6 đ/s. Càng nhiều điểm càng lời. | 2 robot mỗi thanh |
| 12 bóng xanh vào Slot 3 + 2 | 8 × 15 + 4 × 10 = 160 | ≈ 25 s / chuyến | **≈ 6 đ/s** | Slot 3 chỉ 6–10 bóng mỗi núi |
| Cờ 40 (đủ 3 slot) | 40 | ≈ 10 s | ≈ 4 đ/s | 1 cờ mỗi robot, 4 núi |
| 12 bóng cam vào Fire Zone | 60 | ≈ 20 s / chuyến | ≈ 3 đ/s | 100 bóng cam cả sân |
| 12 bóng xanh vào Slot 1 | 60 | ≈ 25 s / chuyến | ≈ 2.4 đ/s | 20–25 bóng mỗi núi |
| Cờ 20 (thiếu slot) | 20 | ≈ 10 s | ≈ 2 đ/s | — |

Một chuyến (≈ 20–25 s):
- Hút 12 bóng: 12–18 s (nhanh khi bóng còn dày gần máy thả bóng, chậm dần về cuối).
- Chạy tới chỗ nhả: 1–4 s.
- Nhả chọn màu: 0.4–0.6 s mỗi quả.

Kết luận:
- **Mọi robot đều phải leo.** Leo là việc lời nhất khi điểm nhiệm vụ đã > 300.
- **Slot 3 và Slot 2 trước, Slot 1 sau.** Lấp đủ 3 slot của một núi rồi mới cắm cờ (40 thay vì 20).
- **Bóng cam** đáng làm ngay đầu trận: Fire Zone gần máy thả bóng, bóng cam đông, không cần chính xác.

**Bóng vào slot nào** chỉ phụ thuộc chỗ bóng rơi xuống: slot là các rãnh vòng quanh núi, Slot 3 (cao 130 mm) gần tâm nhất, Slot 1 (15 mm) ở mép ngoài. Robot chọn slot bằng **khoảng cách tới núi**: cửa nhả ở trên Slot 3, đứng càng xa thì bóng rơi càng xa tâm (Slot 2, rồi Slot 1). Macro R3 làm việc này: giữ R3 = mọi bóng vào Slot 3; giữ R3 + bấm D-pad ↓ = 1 bóng Slot 1, 1 bóng Slot 2, còn lại Slot 3 (đủ điều kiện cờ 40).

**Điều kiện:** cửa nhả phải **cao hơn Slot 3 và vươn qua mép núi** (thiết kế đề xuất và cách thử: [layout.md](layout.md) mục 5, tab **Máng nhả** của trình mô phỏng). Nếu bóng ra ở roller hút sát sàn (như sơ đồ hiện tại trong [layout.md](layout.md)), bóng chỉ nằm ở sàn hoặc cùng lắm Slot 1, và bóng xanh chỉ còn đáng ≈ 2.4 đ/s: khi đó nên dồn sức cho bóng cam.

**Cần thử trên núi thật:** bóng rơi trúng rãnh có nằm yên không, slot đầy thì bóng có lăn xuống slot thấp hơn không, và dải khoảng cách của từng slot.

## 3. Chia vai cho 4 robot

Thống nhất với 3 đội còn lại trong lúc chờ trận (2–3 phút là đủ).

| Vai | Robot | Profile | 0:00–1:30 | 1:30–2:25 | 2:25–3:00 |
|---|---|---|---|---|---|
| Chạy Fire Zone | 1 robot mỗi liên minh (mỗi bên một Fire Zone) | `fire runner` | Hút có lọc màu cam, nhả Fire Zone gần nhất | Khi bóng cam hết: đổi sang xanh, tiếp tế núi | Leo **trước** (vào sâu vùng Nước) |
| Rải núi | 1 robot mỗi liên minh | `mountain sower` | Gom hết (không lọc), R2 nhả xanh lên Slot 3/2 của núi gần nhất | L2 xả bóng cam ở **khu xuất phát** (Human Player nạp lại cho đội bạn). Đủ 3 slot thì cắm cờ. | Leo **sau** |
| Human Player | 1 người mỗi liên minh | — | Phân loại bóng ở khu xuất phát | Nạp đúng màu mục tiêu cho robot đứng ở khu nạp | — |

Quy tắc chung:
- **Mỗi núi một chủ.** Hai robot không rải cùng một núi (va nhau, cờ đổ).
- **Bóng sai màu không vứt bừa:** xả ở khu xuất phát để Human Player tái sử dụng, không xả gần Fire Zone hoặc núi (−3 nếu lăn vào).
- **Hai robot cùng thanh:** robot leo trước phải trượt sâu vào vùng Nước để chừa chỗ (vùng Nước ≈ 870 mm, đủ cho 2 robot 300 mm). Robot sau chờ robot trước rời vùng Đất rồi mới móc.

## 4. Mốc thời gian trong trận

| Đồng hồ còn | Việc | Tín hiệu |
|---|---|---|
| 3:00–2:00 | Bóng còn dày: hút nhanh, nhả gần. Không cắm cờ sớm. | — |
| 2:00–1:00 | Đổi mục tiêu theo vai, lấp slot, cắm cờ khi đủ 3 slot | — |
| **0:35** | Dừng chuyến đang làm (nhả nốt nếu đang ở chỗ nhả), chạy về thanh | — |
| 0:30 | Đang ở vùng Đất, móc thanh, L2 + R2, START tự leo | Rung dài |
| 0:15 | Nếu tự leo hỏng 2 lần: giữ móc chạm thanh, bánh trên sàn (+0.05) | — |
| 0:05 | Không bấm gì nữa. Robot tự dừng ở 3:00. | Rung ngắt quãng |

Tự leo cần ≈ 7 s (móc vào 0.15 s + 2.5 s kéo + 0.8–2 s chờ hết lắc + 3 s trượt), cộng căn chỉnh ≈ 10 s. Bắt đầu từ 0:35 để còn thời gian **thử lại một lần**.

## 5. Xử lý sự cố trong trận

Nguyên tắc: **còn chạy được thì không bỏ cuộc, và không bao giờ để robot chạy quá 3:00.** Trước trận, hỏi BTC đội được làm gì với robot trong trận (thường là không được chạm).

| Sự cố | Nhận biết | Làm ngay | Đổi chiến thuật |
|---|---|---|---|
| Robot đứng yên, đèn tay cầm nhấp nháy | Mất kết nối PS2 (failsafe) | Đưa tay cầm lại gần, bỏ vật chắn. Robot tự chạy lại khi có tín hiệu. | Nếu mất > 10 s: báo đồng đội gánh phần leo |
| Robot khởi động lại giữa trận (sụt áp) | Mọi thứ dừng ≈ 1.5 s, tay cờ về △, tay cầm rung 3 nhịp | Lái tiếp ngay: đồng hồ trận, profile, số bóng trong phễu và hút bật/tắt đã được khôi phục, robot vẫn tự dừng ở 3:00. Màn hình `hop ?`: robot không biết số bóng, nhả vẫn được (chạy tới khi phễu rỗng). Đang treo thì robot nhớ là đang treo (bánh vẫn khoá, chế độ leo bật). | Bớt dùng nhiều servo cùng lúc (không vừa hút vừa nâng tay cờ) |
| Một bánh không quay | Robot chạy lệch, xoay vòng | Dùng L1 (chậm 30 %) để còn điều khiển được | Chuyển sang leo sớm hoặc đứng chắn ở vị trí có ích |
| Bóng kẹt cổ hút | Log `intake jam`, roller quay ngược lặp lại | Giữ □ để nhổ hết, rồi hút lại | — |
| Phễu toàn bóng sai màu | Chip màu, bóng không ra khi giữ R2 | Chạy về khu xuất phát, giữ L2 xả | — |
| Cảm biến màu chết (`TCS34725 not found` hoặc `colour sensor lost` giữa trận) | Không lọc, không đếm | Mục tiêu bằng mắt: chỉ hút ở chỗ toàn một màu, nhả bằng R2 (nhả theo thời gian) | Làm vai chạy Fire Zone hoặc chỉ leo |
| Nhả nhầm bóng cam lên núi | −3 mỗi bóng | Bỏ qua nếu 1–2 quả. Lấy ra chỉ đáng khi ≥ 4 quả và còn > 1:00. | Kiểm tra màu mục tiêu trước mỗi lần nhả |
| Cờ rơi | Cờ nằm trên sàn | **Đi vòng**, cán qua cờ bị cảnh cáo | Mất 20–40 điểm, dồn sức vào leo |
| Kẹt trên mép núi | Robot nghiêng, bánh quay không đi | Lùi thẳng, chậm (L1). Không xoay tại chỗ. | — |
| Tự leo báo `hook not on the bar` | Tời không chạy | Căn lại cho móc vào thanh (bánh thường: lùi, xoay một chút rồi tiến; mecanum: trượt ngang), thử lại | Lần 2 hỏng: leo tay (↑ rồi → ) |
| Đã treo nhưng tự leo dừng trước vạch | Robot còn ở vùng Đất | Giữ D-pad → (trượt tay) đến khi qua vạch | — |
| Robot bị đẩy lệch khi đang móc | Móc trượt khỏi thanh | Nếu chưa treo: căn lại. Đã treo: giữ yên, cóc giữ robot. | — |

## 6. Luyện tập và đo đạc

Mục tiêu trước giải (đo bằng đồng hồ bấm giờ, ghi sổ):

| Bài tập | Mục tiêu |
|---|---|
| Hút 12 bóng từ đống bóng | ≤ 15 s |
| Nhả 12 bóng cam vào Fire Zone, không quả nào ra ngoài | ≤ 8 s |
| Tự leo từ khi chạm thanh đến khi qua vạch vùng Nước | ≤ 12 s, thành công 9/10 lần |
| Cắm cờ vào lỗ đỉnh núi | ≤ 8 s, thành công 8/10 lần |
| Trận đầy đủ trên trình mô phỏng, một mình | ≥ 250 điểm |

Trình mô phỏng (`sim/index.html`) chơi được như trận thật: dùng để luyện lái, thử chiến thuật và đo thời gian từng chuyến trước khi có robot.

## 7. Tính năng nên làm tiếp (theo thứ tự lợi ích)

| # | Tính năng | Lợi ích | Cần thêm |
|---|---|---|---|
| 1 | ~~Nhớ đồng hồ trận qua lần khởi động lại~~ **Đã làm (0.2.0)** | Robot vẫn dừng đúng 3:00 sau sụt áp, tránh phạt G12 | — |
| 2 | **Đếm bóng bằng cảm biến IR trong phễu** | Sửa lỗi số đếm lệch, cảnh báo đầy chính xác | 1 cảm biến IR |
| 3 | **Macro nhả lên núi** (giữ R3): tự chạy tới khoảng cách cố định rồi nhả bóng đúng màu. R3 + D-pad ↓: 1 bóng Slot 1, 1 bóng Slot 2, còn lại Slot 3. **Đã làm (firmware + mô phỏng), chưa thử trên robot thật.** Tự xoay vuông góc với núi: có, nếu lắp cảm biến vạch (mục 5). | Nhả nhanh, không cần người lái căn khoảng cách; cờ 40 ngay từ chuyến đầu | Cảm biến khoảng cách (VL53L0X), `HAS_DISTANCE 1`; cửa nhả cao hơn Slot 3 |
| 4 | **Lái theo sân** (IMU): đẩy cần lên là robot đi lên sân, bất kể đang quay hướng nào | Người lái mới lái nhanh hơn rõ rệt, ít nhầm hướng khi robot quay ngược | IMU (MPU6050) |
| 5 | **Dừng ở vạch** (giữ R3): bò tới vạch, xoay vuông góc, nhả. Có cảm biến khoảng cách thì chỉ dùng vạch để xoay vuông góc trước núi. **Đã làm (firmware + mô phỏng), chưa thử trên robot thật.** | Nhả thẳng vào slot dù robot tới xiên; macro R3 dùng được khi không có VL53L0X | 2 cảm biến IR dưới đầu robot, `HAS_LINE_SENSORS 1`; sân phải có vạch quanh núi |
| 6 | **Tự căn thanh trước khi leo** | Leo nhanh và chắc hơn | Công tắc móc đã có. Thêm cảm biến khoảng cách nếu cần. |

Mỗi cảm biến mới phải báo BTC duyệt (RE05). Theo luật, số cảm biến không giới hạn và không tốn suất động cơ/servo.
