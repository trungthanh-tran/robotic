# Bố trí linh kiện trên robot

Kích thước theo luật:
- Lúc xuất phát: ≤ 300 × 300 × 500 mm (không tính cờ).
- Khi thi đấu: **một** chiều được vươn tới 500 mm, chiều kia ≤ 300 mm, cao ≤ 500 mm **kể cả móc leo**.

Kích thước dưới đây là đề xuất, hãy đo lại trên linh kiện thật.

## 1. Nhìn từ trên xuống

```
                 ĐẦU ROBOT (hướng tiến)
   ┌──────────────────────────────────────────┐  ─┐
   │ ███ ROLLER HÚT (SG90 360°, S2) ███        │   │ 0–50 mm
   │        ┌──────────┐                       │   │
   │  [FL]  │ CỔ HÚT    │ ◄ cảm biến màu        │  [FR]   50–90 mm
   │        │ (1 bóng)  │   TCS34725 + ống che  │
   │        └────┬─────┘                       │
   │        CỔNG PHỄU (SG90 180°, S3)           │
   │   ┌───────────────────────────┐           │   90–220 mm
   │   │ PHỄU 12 bóng, đáy dốc     │           │
   │   │ về phía cổ hút (≥ 10°)    │  ⊕ trục   │
   │   └───────────────────────────┘  tay cờ   │
   │     [PS2 thu]   [BOARD]   [IMU MPU6050]   │
   │  [RL] ═══ PIN 2×18650 (thấp, giữa) ═══ [RR]│   220–300 mm
   │              [CÔNG TẮC NGUỒN]              │
   └──────────────────────────────────────────┘  ─┘
           300 mm                    ĐUÔI
```

| Linh kiện | Vị trí | Lý do |
|---|---|---|
| 4 động cơ TT + bánh mecanum 65 mm | 4 góc, bánh lắp theo **hình X** khi nhìn từ trên (con lăn bánh trước-trái và sau-phải song song) | Đúng công thức trộn trong code. Sai hình X thì robot không chạy ngang được. |
| Roller hút (S2) | Ngang đầu robot, cách sàn bằng ~ 1/2 đường kính bóng (≈ 20 mm) | Kẹp bóng Ø40 vào cổ hút. Roller bọc cao su/ống silicon. |
| Cổ hút + cảm biến màu | Ngay sau roller, chính giữa, rộng vừa **một** bóng (≈ 44 mm) | Mọi bóng vào và ra đều đi qua cảm biến: lọc khi hút và chọn màu khi nhả. Cảm biến cách bóng 5–10 mm, có ống che sáng màu đen. |
| Cổng phễu (S3) | Giữa phễu và cổ hút | Đóng: bóng ở yên trong phễu. Mở + roller quay ngược: từng bóng lăn xuống cảm biến rồi ra ngoài. |
| Phễu | Giữa thân, đáy dốc về phía cổ hút | Bóng tự lăn tới cổng. Đáy phẳng là nguyên nhân chính của lỗi "hopper empty" giả. |
| Tay cờ (MG996R 180°, S1) | Trục quay ở giữa, hơi về phía trước, trên phễu | Tay quay ra trước để cắm cờ. Khi cắm, đầu tay vươn ra trước: tổng chiều dài robot phải ≤ 500 mm. |
| Board (Mega/ThingBot) | Giữa thân, phía trên pin | Dây tới 4 góc ngắn như nhau. Cổng USB quay ra mép để nạp code không cần tháo. |
| Bộ thu PS2 | Cao, xa động cơ, không bị kim loại che | Giảm mất tín hiệu. |
| Màn OLED (tuỳ chọn, `HAS_DISPLAY 1`) | Mặt trên, phía sau, mặt màn quay lên / về phía người lái | Đọc được trong Pit mà không cần máy tính. Không đặt ở chỗ bóng hoặc tay cờ đập vào. Dây I²C chung bus với cảm biến màu. |
| IMU MPU6050 / GY-521 (tuỳ chọn, `HAS_IMU 1`) | **Nằm phẳng**, gần tâm xoay của robot (giữa 4 bánh), cách động cơ TT, servo và dây nguồn ≥ 5 cm. Mặt linh kiện quay lên | Code chỉ dùng góc xoay quanh trục đứng (Z): mạch nghiêng là đo sai. Gần tâm thì ít rung. Xa động cơ để tránh rung và nhiễu từ. Bắt chặt bằng vít (có thể thêm đệm cao su mỏng), không dùng băng dính xốp dày làm mạch lắc. Nếu buộc phải lắp úp ngược: `IMU_INVERT true`. Dây I²C ngắn, chung bus với cảm biến màu. |
| Pin 2×18650 | Thấp nhất, giữa, hộp pin chắc chắn | Trọng tâm thấp và ở giữa: chạy ổn, treo cân. |
| Công tắc nguồn | Mép sau, dễ bấm | Luật bắt buộc có công tắc. Trọng tài phải tắt được nhanh. |
| 2 cảm biến vạch IR TCRT5000 (tuỳ chọn, `HAS_LINE_SENSORS 1`) | **Dưới hai góc trước**, ngay sau roller hút, cách nhau ≈ 200 mm (trái–phải, đối xứng qua tâm), mắt cảm biến hướng thẳng xuống, cách sàn **≈ 10 mm** (module TCRT5000 đọc tốt ở 5–15 mm). Phía trước trục bánh trước. | Hai cảm biến cách xa nhau thì xoay vuông góc chính xác hơn. Đặt trước bánh để robot dừng trước khi bánh lên vạch. Gần sàn hơn thì ít bị ánh sáng sân làm nhiễu. Sau khi lắp: đo (nửa chiều dài cơ sở + nửa vệt bánh) / (nửa khoảng cách hai cảm biến) và ghi vào `LINE_PIVOT`. |
| Cảm biến khoảng cách VL53L0X (tuỳ chọn, `HAS_DISTANCE`) | **Mặt trước, chính giữa**, mặt kính hướng thẳng ra trước, ngay trên roller hút. Độ cao: **trên đỉnh bóng** (> 45 mm từ sàn) nhưng **dưới mép bậc thấp nhất của núi**, để tia đo chạm thành núi chứ không chạm bóng trên sàn hay bóng trong slot. | Macro tự tới núi (giữ R3) đo từ mặt trước robot tới thành núi. Lệch tâm thì đo sai khi robot hơi xoay. Mặt kính ngang bằng mặt trước robot để số đo = khoảng cách mặt trước–núi. |
| Cảm biến khoảng cách thứ hai (đề xuất, `HAS_DISTANCE2`) | Khi có hai cảm biến: đặt **cách tâm 60 mm mỗi bên** (cách nhau 120 mm), cùng độ cao, cùng mặt phẳng, mặt kính song song mặt trước. Cảm biến thứ nhất (`HAS_DISTANCE`) bên **trái**, thứ hai bên **phải** | Độ chênh hai khoảng cách cho biết góc lệch với mặt núi (4 mm chênh ≈ 2°). Hai cảm biến lệch nhau về phía trước/sau thì robot luôn xoay lệch: kiểm tra trên bàn bằng một tấm phẳng, hai số đo phải bằng nhau ± 2 mm. Xa nhau hơn thì đo góc chính xác hơn, nhưng dễ có một cái nhìn ra ngoài mép núi. |
| Mạch đo dòng INA219 (đề xuất, `HAS_POWER_MONITOR`) | Gần công tắc nguồn, trên dây dương **sau** công tắc (pin → công tắc → VIN+ → VIN− → board) | Đo dòng tổng của cả robot và điện áp pin. Dây nguồn to, ngắn. **Hỏi BTC trước:** luật yêu cầu pin nối trực tiếp vào ThingBot. |

## 2. Nhìn từ bên cạnh

```
     cao ≤ 500 mm (kể cả móc)
            ┌─┐ ◄ MÓC LEO + công tắc trong móc
            │ │   bánh trượt (MG996R 360°, S5) chạy trên thanh
            │ │
            │ │ ◄ CỘT LEO, tời kéo (MG996R 360°, S4) + bánh cóc
   tay cờ   │ │
  ◄═══════⊕ │ │
  roller    │ │
  ◎ ┌───────┴─┴──────────┐
    │ phễu ▼  board  pin │
    └──◯──────────────◯──┘
```

| Linh kiện | Vị trí | Lý do |
|---|---|---|
| Cột leo + móc | **Thẳng trên trọng tâm** robot | Khi treo, robot không bị nghiêng, móc không trượt khỏi thanh. |
| Tời (S4) | Chân cột, thấp | Thấp thì trọng tâm thấp. Có **bánh cóc cơ khí**: tời chỉ kéo lên, cóc giữ robot ≥ 5 s sau khi tắt nguồn (P13). Không dùng lò xo, dây thun (RC04). |
| Động cơ trượt (S5) | Trong móc, bánh lăn trên thanh | Trượt từ vùng Đất sang vùng Nước. |
| Công tắc cuối thanh (tuỳ chọn, `HAS_TRAVERSE_END`) | Cần gạt nhô ra trước bánh trượt, phía vùng Nước | Công tắc cần gạt thường mở, nối xuống GND. Đóng khi cần gạt chạm trụ đỡ ở đầu thanh, trước khi bánh trượt chạm. Chỉ một đầu (phía Nước): trượt ← thì người lái tự dừng. Mega: chân 38. ThingBot: chân P3 của module PCF8574. |
| Cảm biến IR trên móc (đề xuất, `HAS_BAR_MARK`) | Trên móc, cạnh bánh trượt, mắt cảm biến hướng vào mặt thanh, cách **5–10 mm**. Trên thanh: dán **băng sáng** (trắng / bạc) rộng ≈ 20 mm ngay **sau** vạch vùng Nước (≈ 50 mm vào trong vùng Nước) | Cảm biến thấy băng khi móc đã qua vạch: robot biết đã ở vùng Nước. Hỏi BTC có được dán băng lên thanh không; không được thì dùng mép một chi tiết có sẵn trên thanh. Mega: chân 40. ThingBot: chân P5 của PCF8574. |
| Công tắc móc | Đáy trong của móc | Chỉ đóng khi thanh nằm đúng trong móc, để code biết khi nào được kéo tời. |
| Công tắc đỉnh (tuỳ chọn, `HAS_LIFT_LIMIT`) | Đầu trên cột leo, cụm móc đè vào khi tới điểm chặn trên | Công tắc hành trình thường mở, nối xuống GND. Đóng **trước** điểm chặn cơ khí vài mm để tời dừng mà không kẹt. Mega: chân 37. ThingBot: chân P2 của module PCF8574 (cổng I²C), **không** dùng IO0 (chân khởi động: nếu công tắc đang đóng lúc board khởi động lại, board không chạy). |

**Chưa giải quyết được:** luật giới hạn cao 500 mm (kể cả móc), nhưng thanh leo cao 650 mm. Robot không thể chạm thanh khi bánh còn trên sàn nếu tuân theo luật viết. **Hỏi BTC trước khi làm cơ cấu leo** (robot-features.md §6).

## 3. Đi dây

| Nhóm | Gợi ý |
|---|---|
| Động cơ | Dây xoắn đôi, ngắn, buộc dọc khung. Đánh dấu FL/FR/RL/RR ở cả hai đầu. |
| Servo | Dây nối dài có khoá. Dán nhãn S1–S5 đúng thứ tự trong code: ARM, INTAKE, GATE, WINCH, TRAVERSE. |
| Cảm biến | Đi xa dây động cơ (nhiễu). I²C ngắn ≤ 30 cm. |
| VL53L0X | SDA 20, SCL 21 (chung bus với TCS34725), VIN 5 V (module có ổn áp), GND. Chân XSHUT để trống. **Trùng địa chỉ 0x29 với TCS34725:** code đổi VL53L0X sang 0x30 lúc khởi động (trước khi bật cảm biến màu). Nếu một trong hai cảm biến báo "not found": nối XSHUT của VL53L0X vào một chân số, hoặc dùng mạch chia I²C TCA9548A. |
| VL53L0X thứ hai (đề xuất) | Chung bus I²C. Chân **XSHUT** của cảm biến thứ hai vào Mega **D39** (ThingBot: P4 của PCF8574). Lúc khởi động code giữ XSHUT thấp (tắt) trong khi đổi cảm biến thứ nhất sang 0x30, rồi bật cảm biến thứ hai và đổi sang 0x31. XSHUT của cảm biến thứ nhất vẫn để trống. |
| INA219 (đề xuất) | Chung bus I²C, VCC 3.3–5 V. Hàn cầu **A0** để địa chỉ là **0x41** (0x40 trùng PCA9685 của ThingBot). VIN+ / VIN− nối tiếp trên dây dương của pin, dây to như dây nguồn. |
| Cảm biến vạch | Chân ra số (DO) của cảm biến trái vào **D34**, phải vào **D35** (Mega). VCC 5 V, GND. Chỉnh biến trở trên module tại sân. ThingBot: qua module mở rộng PCF8574 ở cổng I²C (trái P0, phải P1, VCC 3.3 V), xem firmware/README.md. |
| Nguồn | Dây đỏ/đen to hơn dây tín hiệu. Công tắc nằm trên dây dương, ngay sau pin. |
| Công tắc leo | Công tắc móc: Mega D32, ThingBot cổng cảm biến IO4. Công tắc đỉnh (tuỳ chọn): Mega D37, ThingBot chân P2 của PCF8574. Công tắc cuối thanh (tuỳ chọn): Mega D38, ThingBot chân P3 của PCF8574. Cả ba là loại thường mở, nối xuống GND. Dây chạy dọc cột leo, buộc chặt để không vướng thanh khi trượt. |
| Nút menu | ThingBot: nút **SW** có sẵn trên board (GPIO 3), không cần nối gì. Mega (tuỳ chọn): một nút nhấn từ chân `MENU_PIN` (ví dụ D36, đặt trong `src/hal/boards/mega.cpp`) xuống GND. Đặt nút ở chỗ bấm được khi robot đứng trong khu xuất phát, không bị tay cờ che. |
| ThingBot | Động cơ vào M1–M4 (FL, FR, RL, RR), servo vào S1–S5 (ARM, INTAKE, GATE, WINCH, TRAVERSE), PS2 vào cổng PS2, công tắc móc vào cổng cảm biến IO4, mọi cảm biến I²C vào cổng I²C (công tắc đỉnh / cuối thanh và cảm biến vạch qua module PCF8574 trên cổng I²C) (cần hub/dây chia nếu nhiều cảm biến). Pin 2×18650 cắm vào jack nguồn, công tắc ON/OFF trên Shield. Logic 3.3 V: module cảm biến phải chịu 3.3 V. Chi tiết: firmware/README.md. |

## 4. Góp ý thiết kế

1. **Làm cổ hút trước tiên.** Cả lọc màu khi hút lẫn nhả chọn màu đều dựa vào việc từng bóng một đi qua cảm biến. Cổ hút rộng quá thì hai bóng đi cùng lúc, đếm sai.
2. **Đáy phễu dốc ≥ 10°** về cổng. Thử với 12 bóng: mở cổng, bóng phải tự lăn hết.
3. **Roller bọc mềm, khoảng hở chỉnh được** (lỗ ô-van) để tinh chỉnh độ kẹp bóng.
4. **Tay cờ nhẹ**, dùng nhựa in 3D hoặc mica. Tay nặng làm MG996R rung và tốn điện.
5. **Không để nhiều servo MG996R kẹt cùng lúc** (tay cờ, tời, trượt). Mỗi cái kẹt kéo ~ 2.5 A, đủ làm sụt áp và khởi động lại board giữa trận.
6. **Dễ thay thế:** động cơ và servo bắt bằng vít, không dán keo, để thay trong Pit trong 5 phút.
7. **Trọng tâm thấp:** pin và board thấp nhất có thể. Robot bị đẩy (luật cho phép va chạm) không bị lật.
8. **Kiểm tra kích thước ở mọi tư thế:** tay cờ ở △, ✕, ○ và khi treo. Dùng khung đo 300 × 300 × 500 mm.
9. **Đo `APPROACH_TARGET_MM` trên robot thật:** đặt robot sát núi ở chỗ nhả bóng rơi đúng vào slot, đọc khoảng cách (log), ghi vào `config.h`. Làm tương tự cho `APPROACH_SLOT2_MM` và `APPROACH_SLOT1_MM` (nhả theo bậc).
10. **Cửa nhả bóng lên núi phải cao hơn Slot 3 (130 mm) và vươn qua mép núi ≈ 120 mm.** Theo sơ đồ trên, bóng ra ở roller hút sát sàn, nên chỉ tới được sàn hoặc Slot 1. Muốn ghi Slot 2/3 (10/15 điểm) cần thêm đường ra trên cao (ví dụ máng nghiêng từ phễu lên, hoặc phễu đặt cao và cổng nhả ở mặt trước phía trên). Luật cho một chiều vươn tới 500 mm, nên máng thò ra trước ≈ 150 mm vẫn hợp lệ. Trình mô phỏng giả định đã có máng này (`LAND_REACH`: bóng rơi cách mặt trước 190 mm).
11. Chừa chỗ cho **IMU** ở chính giữa thân (giữ hướng, lái theo sân: đã có code, bật bằng `HAS_IMU`) và **2 cảm biến IR** dưới đầu robot (đã có code: macro R3 xoay vuông góc với vạch và dừng ở vạch, bật bằng `HAS_LINE_SENSORS`; xem bảng trên).
