# Bố trí linh kiện trên robot

Kích thước theo luật (bản V4, cập nhật 07/11/2026):
- Lúc xuất phát: ≤ 300 × 300 × 850 mm (không tính cờ), tự giữ kích thước, không dựa vào rào.
- Khi thi đấu: **một** chiều được vươn tới 500 mm, chiều kia ≤ 300 mm, cao ≤ 850 mm.
- Khi leo: vẫn cao ≤ 850 mm, **tính cả cơ cấu bám**. Thanh leo cao 650 mm, nên móc chạm được thanh khi bánh còn trên sàn.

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
| 4 động cơ TT + 4 bánh thường (mặc định, `HAS_MECANUM 0`) | 4 góc, mỗi góc một bánh lốp cao su, cả 4 bánh đều có động cơ (như robot trong video mô phỏng luật). Thứ tự dây: FL, FR, RL, RR | Rẻ, bám sàn tốt, khó bị đẩy ngang, đi qua mép bậc dễ hơn mecanum. Đổi lại: không đi ngang được, xoay tại chỗ làm lốp trượt ngang (tốn pin, xoay chậm hơn trên thảm). Muốn xoay dễ thì để vệt bánh (trái-phải) rộng hơn chiều dài cơ sở (trước-sau). |
| Hoặc: 4 động cơ TT + bánh mecanum 65 mm (`HAS_MECANUM 1`) | 4 góc, bánh lắp theo **hình X** khi nhìn từ trên (con lăn bánh trước-trái và sau-phải song song) | Đúng công thức trộn trong code. Sai hình X thì robot không chạy ngang được. |
| Roller hút (S2) | Ngang đầu robot, cách sàn bằng ~ 1/2 đường kính bóng (≈ 20 mm) | Kẹp bóng Ø40 vào cổ hút. Roller bọc cao su/ống silicon. |
| Cổ hút + cảm biến màu | Ngay sau roller, chính giữa, rộng vừa **một** bóng (≈ 44 mm) | Mọi bóng vào và ra đều đi qua cảm biến: lọc khi hút và chọn màu khi nhả. Cảm biến cách bóng 5–10 mm, có ống che sáng màu đen. |
| Cổng phễu (S3) | Giữa phễu và cổ hút | Đóng: bóng ở yên trong phễu. Mở + roller quay ngược: từng bóng lăn xuống cảm biến rồi ra ngoài. |
| Phễu | Giữa thân, đáy dốc về phía cổ hút | Bóng tự lăn tới cổng. Đáy phẳng là nguyên nhân chính của lỗi "hopper empty" giả. |
| Tay cờ (MG996R 180°, S1) | Trục quay ở giữa, hơi về phía trước, trên phễu | Tay quay ra trước để cắm cờ. Khi cắm, đầu tay vươn ra trước: tổng chiều dài robot phải ≤ 500 mm (chiều kia ≤ 300 mm). |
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
     cao ≤ 850 mm (kể cả móc)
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

**Chiều cao cột leo:** luật V4 cho robot cao tới 850 mm (kể cả móc), thanh leo cao 650 mm: đỉnh móc cần cao hơn 650 mm một chút để móc qua thanh, và không quá 850 mm ở mọi tư thế.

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
8. **Kiểm tra kích thước ở mọi tư thế:** tay cờ ở △, ✕, ○ và khi treo. Dùng khung đo 300 × 300 × 850 mm (lúc xuất phát) và thước 500 mm cho chiều vươn ra.
9. **Đo `APPROACH_TARGET_MM` trên robot thật:** đặt robot sát núi ở chỗ nhả bóng rơi đúng vào slot, đọc khoảng cách (log), ghi vào `config.h`. Làm tương tự cho `APPROACH_SLOT2_MM` và `APPROACH_SLOT1_MM` (nhả theo bậc).
10. **Cửa nhả bóng lên núi phải cao hơn Slot 3 (130 mm) và vươn qua mép núi.** Theo sơ đồ trên, bóng ra ở roller hút sát sàn, nên chỉ tới được sàn hoặc Slot 1. Muốn ghi Slot 2/3 (10/15 điểm) cần máng nhả trên cao: thiết kế đề xuất ở mục 5.
11. Chừa chỗ cho **IMU** ở chính giữa thân (giữ hướng, lái theo sân: đã có code, bật bằng `HAS_IMU`) và **2 cảm biến IR** dưới đầu robot (đã có code: macro R3 xoay vuông góc với vạch và dừng ở vạch, bật bằng `HAS_LINE_SENSORS`; xem bảng trên).

## 5. Máng nhả trên cao (thiết kế thử trong trình mô phỏng)

**Vì sao:** bóng xanh ở Slot 3 / Slot 2 đáng 15 / 10 điểm, ở Slot 1 chỉ 5. Bóng ra ở roller hút sát sàn thì không lên được Slot 2/3.

**Ràng buộc:** robot đã dùng hết 5 servo và 4 động cơ, nên máng **không có động cơ riêng**.

**Đường đi của bóng:** roller hút ở sàn → **đường nâng bóng** (băng tải) → cổ trên có cảm biến màu → phễu đặt cao → cổng phễu + tấm gạt → máng cố định → núi.

```
 nhìn ngang, đầu robot bên phải

                 cảm biến màu (TCS34725, ống che)
                        ▼
    ┌──── PHỄU CAO ────┐ ▄ ┐ puli trên (chạy tự do)
    │ đáy dốc ra trước ├─○─┤═══════════════○  ← máng cố định, mép cao 175 mm
    │  ○ ○ ○ ○ ○        │ ║ │ ↖ cổng phễu S3 + tấm gạt     ↘ bóng bay lên núi
    └──────────────────┘ ║○│ ← băng tải có gờ đẩy, đi lên khi roller hút
    ┌──────────────────┐ ║ │    tấm lưng cố định phía trước băng
    │ thân, pin, board  │ ║○│
    └──◯──────────◯────┘ ◎─┘ puli dưới = trục roller hút (servo S2)
```

**Cơ cấu nâng bóng (băng tải, không có động cơ riêng):**

| | Đề xuất | Ghi chú |
|---|---|---|
| Kéo băng | Puli dưới **gắn chung trục roller hút** (servo SG90 360°, S2) | Robot đã dùng đủ 5 servo, 4 động cơ. Băng chạy cùng chiều và cùng mức ga với roller |
| Băng | 2 dây curoa răng GT2 rộng 6 mm, cách nhau 30 mm, **gờ đẩy** in 3D cách nhau 50 mm | Dùng dây không đàn hồi, **không dùng dây thun** (tránh vướng luật RC04). Gờ đẩy bóng đi đúng tốc độ băng: bóng chỉ kẹp giữa băng và tấm lưng thì lăn chậm còn một nửa |
| Puli | Dưới Ø 40 mm (răng GT2) trên trục roller; trên Ø 40 mm chạy tự do, ngang cổ trên | SG90 360° ≈ 1.6 vòng/s → băng ≈ 200 mm/s (`BALL_LIFT_MM_S`) |
| Ống nâng | Tấm lưng (mica / nhựa in 3D) cách băng 42 mm, hai thành bên cách nhau 44 mm, nghiêng ra sau ≈ 15° | Rộng vừa **một** bóng Ø40, giống cổ hút |
| Chiều dài | ≈ 210 mm, từ miệng hút (tâm bóng cao 20 mm) tới cổ trên (≈ 225 mm) | `BALL_LIFT_MM` |
| Cổ trên | Cảm biến màu nhìn xuống bóng ở đỉnh băng, cách 5–10 mm | Mọi bóng vào và ra đều đi qua đây: lọc khi hút, chọn màu khi nhả |
| Cửa vào phễu | Tấm lật một chiều ở mép phễu: bóng bị gờ đẩy qua thì lật vào, không rơi ngược ra | |
| Cổng phễu + tấm gạt | Cùng trục servo S3. **Đóng** (0°): giữ bóng trong phễu, đường xuống băng mở. **Mở** (70°, `GATE_OPEN`): bóng trong phễu lăn tới cổ trên, tấm gạt che đường xuống băng và mở đường ra máng | |

**Nghiêng máng (tuỳ chọn, `HAS_CHUTE_TILT`): nhắm Slot khi robot đứng yên, không thêm servo.**
- Máng quay quanh **đầu trên** (chỗ bóng bắt đầu lăn, ngay cổng phễu). Một **thanh nối** từ tay servo cổng S3 kéo đầu dưới máng lên/xuống.
- Cổng mở hết từ 45° servo trở lên. Phần cổng nối với servo qua một **rãnh trượt** (khe dài), nên từ 45° trở đi servo quay thêm chỉ làm máng nghiêng, cổng vẫn mở.
- Tỉ lệ thanh nối 2:1: mỗi 1° servo làm máng nghiêng 0,5°. 70° (`GATE_OPEN`) = máng đúng thiết kế (tab **Máng nhả**). 50° (`CHUTE_AIM_MIN`) = thoải hơn 10°, mép cao hơn, bóng bay xa hơn. 140° (`CHUTE_AIM_MAX`) = dốc hơn 35°, mép thấp và lùi vào, bóng rơi gần hơn.
- Cổng đóng (0°): máng tựa trên một điểm chặn ở góc thiết kế.
- Lái: robot **đứng yên** (cần trái thả) thì **cần phải trục Y** đổi góc nhắm (feature `chute`); lúc nhả (R2, L2, START) cổng mở đúng góc đó. Đang chạy thì cần phải chỉ xoay robot. Macro R3 luôn nhả ở `GATE_OPEN` vì các khoảng cách `APPROACH_*` đo cho máng đúng thiết kế.
- Hiệu quả (mô hình `sim/ramp.js`, máng mặc định): đứng cách núi 60 mm, máng thiết kế → Slot 3, dốc thêm 5–30° → Slot 2. Đứng 130 mm (bậc trang trí, 0 điểm), dốc thêm 25° → Slot 1. Điểm rơi xê dịch tối đa khoảng 70 mm, nên vẫn phải đứng gần đúng chỗ.
- Máng dốc làm mép thấp xuống: đứng quá sát thì mép chạm núi (trình mô phỏng đẩy robot lùi ra).
- Trình mô phỏng: ô **Máng** cho biết góc nhắm và bóng sẽ rơi vào đâu nếu nhả bây giờ. Trên sân 3D có vòng tròn ở điểm rơi, màu theo Slot. Bàn phím: **Y** / **H** = cần phải lên / xuống.

**Roller / băng làm gì (firmware giữ nguyên cách điều khiển):**

| Lệnh | Cổng | Bóng đi đâu |
|---|---|---|
| Hút (roller quay tới) | đóng | Bóng lên băng → qua cảm biến → vào phễu |
| Nhả bóng sai màu khi đang hút | đóng | Băng chạy ngược: bóng **đi xuống hết đường nâng** rồi ra miệng hút. Roller chạy ngược trong `REJECT_MS` + thời gian xuống băng (`BALL_LIFT_MM` / `BALL_LIFT_MM_S`), mặc định 300 + 1050 = 1350 ms. Bóng khác đang trên băng cũng xuống theo và ra sàn trước robot (hút lại được) |
| Nhả bóng (R2, L2, R3, START) | mở | Bóng lăn từ phễu tới cảm biến; đúng màu thì băng chạy ngược đẩy nó qua tấm gạt ra máng. Sai màu thì băng chạy tới, kéo nó về phễu |

**Trong code:**
- `config.h`: `BALL_LIFT_MM` (210, `0` = không có đường nâng, cảm biến ở miệng hút) và `BALL_LIFT_MM_S` (200). Cách đo: [quick-config.md](quick-config.md).
- `features/intake`: `intake::sortRejectMs()` tính thời gian chạy ngược khi nhả bóng sai màu. Mọi phần khác (đếm, chọn màu khi nhả, kẹt bóng) vẫn dựa vào cảm biến ở cổ trên như cũ.
- Trình mô phỏng lấy kích thước và tốc độ băng từ chương trình đang chạy. Bóng hút vào nằm trên băng, đi lên tới cảm biến. Bóng sai màu theo băng đi xuống rồi ra miệng hút. Đường nâng hiện trên robot 3D (hai thanh dẫn, băng, puli trên, bóng trên băng).

**Kích thước mặc định** (tab **Máng nhả** của trình mô phỏng):

| | Giá trị | Ghi chú |
|---|---|---|
| Độ cao mép máng | 175 mm | Cao hơn đỉnh núi (160 mm theo luật V4), nên robot áp sát núi được mà máng không chạm |
| Máng thò ra trước mặt robot | 140 mm | Robot dài 280 + 140 = 420 mm ≤ 500. Tay cờ khi cắm cũng vươn ra trước: đo cả hai ở tư thế dài nhất |
| Độ dốc máng | 20° | |
| Bóng lăn từ cao hơn mép | 30 mm | Cổng nhả cao 205 mm. Bóng rời mép máng ≈ 0.6 m/s |
| Dải khoảng cách | Slot 3: 10–61 mm, Slot 2: 62–126 mm, bậc trang trí: 127–172 mm (0 điểm), Slot 1: 173–234 mm | Khớp với `APPROACH_TARGET_MM` 36, `APPROACH_SLOT2_MM` 94, `APPROACH_SLOT1_MM` 204 đang dùng (kể cả ± dung sai) |

**Dùng tab Máng nhả:**
- Kéo 4 thanh trượt: hình nhìn ngang vẽ robot, phễu cao, máng, núi cắt ngang, đường bay của bóng ở khoảng cách đang xem (đậm) và ở ba khoảng cách nhả của chương trình (mờ). Màu đường bay = Slot bóng vào (xanh lá Slot 3, xanh dương Slot 2, cam Slot 1, xám sàn).
- Bảng: dải khoảng cách của từng Slot, **giá trị đề xuất** (giữa dải) và giá trị chương trình đang dùng (đỏ nếu nằm ngoài dải).
- Kiểm tra: chiều dài ≤ 500 mm, chiều cao cổng nhả, máng có chạm núi không, dải Slot 3 có đủ rộng (≥ 40 mm) cho R3 dừng ± 20 mm.
- **Áp dụng khoảng cách nhả vào chương trình**: ghi ba giá trị đề xuất vào chương trình trong trang. Robot thật: ghi vào `config.h`.
- Mọi lần nhả bóng trong trận mô phỏng dùng thiết kế đang chọn (tính đường bay, cả khi robot đứng lệch). Thiết kế lưu trong trình duyệt, không vào repo.

**Giả định của mô hình (`sim/ramp.js`), phải đo trên núi thật:**
- Độ cao các bậc (luật V4): Slot 1 15 mm, bậc trang trí 50 mm, Slot 2 95 mm, Slot 3 130 mm, đỉnh 160 mm. Độ sâu bậc đo trên mô hình 3D sân (Onshape), tính từ mép đế núi vào trong: Slot 1 0–53 mm, bậc trang trí 53–83, Slot 2 83–133, Slot 3 133–180, đỉnh 180–230 (tâm núi).
- Bóng nằm ở bậc chạm đầu tiên; đập vào thành bậc cao hơn thì nằm ở bậc dưới. Bóng nằm lại trên bậc trang trí: luật V4 tính bóng xanh ở đó **0 điểm**, bóng cam **−3**. Đỉnh lăn về Slot 3 (đoán). Chưa kiểm chứng bóng có nảy ra khỏi rãnh không.
- Bóng nhựa rỗng Ø40 lăn không trượt trên máng, không tính ma sát, không tính bóng va nhau trên máng.

**Còn phải làm trên robot thật:**
1. Đường nâng bóng lên ≈ 205 mm bằng servo roller SG90: chưa biết servo có đủ lực kéo cả roller lẫn băng tải không. Làm thử đường nâng trước tiên: 12 bóng liên tiếp phải lên hết, không kẹt ở puli trên. Đo `BALL_LIFT_MM_S` (bấm giờ một bóng từ miệng hút tới cảm biến) và ghi vào `config.h`.
2. Tấm gạt gắn cổng phễu: góc mở 70° (`GATE_OPEN`) phải vừa đủ chặn đường xuống sàn.
3. Đo khoảng cách nhả thật cho từng Slot (cách đo ở [quick-config.md](quick-config.md), mục khoảng cách nhả) và so với tab Máng nhả. Tại sân: chỉnh bằng mục `dist` của menu trên board.


## 6. Đáy robot: không mắc vào bậc dưới cùng và góc núi

**Vấn đề:** thân chữ nhật góc vuông, bánh và mép thân lộ ra. Khi robot đi sát núi:
- góc robot (hoặc bánh góc) chạm góc vuông của bậc dưới cùng (cao 15 mm) và bị ghì lại: đẩy tiếp không đi, phải lùi ra;
- bánh mecanum leo lên mép bậc 15 mm, một bánh hẫng khỏi sàn, robot nghiêng và khó đi.

Cần một hình dạng **lướt qua** chỗ chạm, không phải khí động học: ở tốc độ < 1 m/s, sức cản không khí không đáng kể. Hai thứ quyết định là **hình dạng** chỗ chạm (không có góc vuông để móc vào) và **ma sát** ở chỗ chạm.

| Phần | Kích thước | Tác dụng |
|---|---|---|
| **Vát 4 góc 45°** | Cắt 40 mm mỗi cạnh ở góc (thân 280 × 280 thành hình bát giác, mặt trước còn phẳng 200 mm); vát 60 mm để lọt khe giữa hai núi ở mọi góc, xem bảng dưới | Góc núi gặp mặt vát nghiêng 45° thì đẩy robot trượt sang bên, không chặn đầu. Mặt trước vẫn phẳng 200 mm, đủ cho cảm biến khoảng cách và tì vào núi khi nhả. |
| **Váy chắn thấp** quanh thân | Dải nhựa PC / mica 2–3 mm, mép dưới cách sàn **5 mm**, mép trên ≈ 35 mm; chạy theo đúng đường bát giác, ngoài bánh ≥ 5 mm | Mép dưới thấp hơn mép bậc 15 mm, nên váy luôn chạm mặt đứng của bậc trước, **bánh không bao giờ chạm núi** và không leo lên bậc. Váy che cả bánh khỏi vướng bóng ở góc. |
| **Băng trơn** trên mặt ngoài váy | Băng PTFE (Teflon) hoặc băng UHMW dán kín mặt ngoài | Ma sát trượt dọc mặt núi nhỏ, robot đi men theo núi mà không bị ghì lại. |
| **Con lăn ở 4 góc vát** | Trục đứng M8, vòng bi 608 (Ø 22) bọc ống silicon/PU thành Ø ≈ 26 mm, cao 5–38 mm, nhô ra khỏi mặt vát 2 mm | Chạm đúng góc núi thì con lăn quay, robot lăn qua góc thay vì cọ. Đây là chi tiết **thụ động** (không động cơ, không servo), không tính vào giới hạn 4 động cơ / 5 servo. |
| **Bánh lùi vào trong** | Mỗi bánh lùi vào ≈ 21 mm (vát 40) đến ≈ 31 mm (vát 60), xem bảng dưới, hoặc dùng bánh mecanum hẹp hơn, sao cho bánh nằm trong đường bát giác cách váy ≥ 5 mm | Nhường chỗ cho váy và con lăn ở góc. Đo lại (nửa chiều dài cơ sở + nửa vệt bánh) cho `LINE_PIVOT` và hệ số xoay sau khi đổi. |

**Chọn độ vát: lọt khe giữa hai núi.** Núi trên mô hình 3D (bản 17/12/2026) có hình bo tròn không đều, mỗi núi xoay một kiểu. Khe giữa bậc dưới cùng của hai núi chỉ **316–340 mm** (hẹp nhất 316 mm giữa hai núi phía dưới, 326 mm giữa hai núi bên trái, 333 mm bên phải, 340 mm giữa hai núi phía trên). Luật không bắt đáy phải vuông (chỉ cần nằm gọn trong hộp 300 × 300 mm lúc xuất phát), nên chọn hình theo bảng dưới (thân 280 mm, "rộng nhất" = khi robot xoay ở góc bất kỳ):

| Đáy | Rộng nhất (khi chéo 45°) | Lọt khe hẹp nhất 316 mm ở mọi góc? | Mặt trước phẳng | Diện tích | Bánh lùi vào (để cách váy ≥ 8 mm) |
|---|---|---|---|---|---|
| Chữ nhật (cũ) | 396 mm (396) | Không | 280 mm | 100 % | 0 |
| Vát 40 mm | 344 mm (339) | Không, phải đi thẳng | 200 mm | 96 % | ≈ 21 mm |
| **Vát 60 mm** (đề xuất) | 322 mm (311) | Gần như: chéo 45° thì lọt (311), nhưng ở góc ≈ 30° rộng 322 mm, kẹt ở khe 316 mm; các khe khác (326–340) lọt | 160 mm | 91 % | ≈ 31 mm |
| Bát giác đều (vát 82 mm) | 303 mm (280) | Có (dư 13 mm) | 116 mm | 83 % | ≈ 42 mm |
| Tròn Ø280 | 280 mm (280) | Có | không có | 79 % | ≈ 42 mm |

- **Vát 60 mm** là đề xuất: lọt ba trong bốn khe ở mọi góc và khe hẹp nhất khi gần thẳng hoặc chéo đúng 45°; mặt trước 160 mm vẫn đủ cho hai cảm biến khoảng cách (cách nhau 120 mm) và để tì vào núi khi nhả.
- Bát giác đều và tròn: mặt trước quá hẹp cho cảm biến và roller hút, khó xếp 4 bánh mecanum, mất nhiều chỗ cho phễu.
- Chỉ phần thấp (váy, tới ≈ 35 mm) cần theo hình này. Phần thân cao hơn các bậc núi có thể vẫn vuông 280 mm.
- Bánh lùi vào càng nhiều thì khoảng cách bánh ngắn lại: xoay nhanh hơn, kém vững khi chạy nhanh. Đo lại `LINE_PIVOT` và hệ số xoay.

Lưu ý khi lắp:
- Cảm biến vạch dưới hai góc trước (cách nhau ≈ 200 mm) phải nằm **trong** mặt trước phẳng (không quá ±95 mm tính từ tâm) và trên mép dưới váy, để váy không che mắt cảm biến.
- Mép dưới váy 5 mm: kiểm tra sàn EVA chỗ nối tấm và băng dán vạch. Váy không được cạ sàn; cạ sàn thì nâng lên 7–8 mm (vẫn thấp hơn bậc 15 mm).
- Roller hút ở giữa mặt trước: váy để hở đúng khe roller (≈ 150 mm), hai bên khe vẫn có váy.

**Trình mô phỏng:** tab **Cài đặt trận**, mục **Đáy robot**:
- **Vát 40 mm**, **Vát 60 mm** (mặc định), **Bát giác đều**, **Tròn Ø280**: chân robot theo đúng hình trong bảng trên, có váy dán băng trơn, ma sát với núi nhỏ (hệ số 0,08). Robot 3D đổi hình, có váy, con lăn góc (trừ đáy tròn), bánh lùi vào trong.
- **Chữ nhật (cũ)**: chân robot hình vuông, ma sát lớn (0,9).

Va chạm với bậc dưới cùng tính bằng hình thật của chân robot, không còn là hình tròn. Đây là mô hình gần đúng: không có lực, chỉ có hình dạng và ma sát. Thử ở kịch bản e2e `basecorner`: robot chạy thẳng lên, hơi ép vào góc núi. Thân chữ nhật bị ghì ở góc và đứng yên; mọi đáy có váy trượt khỏi góc rồi đi tiếp dọc cạnh núi. Kịch bản `basegap`: robot xoay 45° chạy thẳng qua khe hẹp nhất (316 mm, giữa hai núi phía dưới). Chữ nhật và vát 40 mm kẹt; vát 60 mm, bát giác đều và tròn đi qua.

**Còn phải làm trên robot thật:** làm váy và con lăn bằng bìa cứng trước, chạy thử quanh một góc núi thật hoặc khối gỗ cao 15 mm, ở nhiều góc chạm. Sau đó mới cắt mica.
