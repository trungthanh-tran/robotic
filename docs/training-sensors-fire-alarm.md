# Bài 4 — Cảm biến & Dự án cảnh báo cháy rừng (TinkerCAD)

Bài tiếp nối sau [Buổi 1](training-session-1.md) (Blink, đèn giao thông, nút nhấn). Ở đây học sinh chuyển từ **đọc tín hiệu số** (`digitalRead`, chỉ 0/1) sang **đọc tín hiệu analog** (`analogRead`, 0–1023) — nền tảng để dùng **mọi cảm biến**, rồi ghép thành một **sản phẩm phòng cháy rừng hoàn chỉnh** đúng chủ đề.

## Mục tiêu
- Hiểu `analogRead(A0)` trả giá trị **0–1023** và khái niệm **ngưỡng (threshold)**.
- Dùng được **Serial Monitor** để xem giá trị thật và chỉnh ngưỡng.
- Làm xong **3 mạch tăng dần**: cảm biến ánh sáng → cảm biến nhiệt → hệ cảnh báo cháy nhiều mức (đèn + còi + servo).

## Khái niệm cốt lõi: cảm biến → ngưỡng → hành động
Mọi bài dưới đây đều chung một khung tư duy:
```
đọc cảm biến  →  so sánh với NGƯỠNG  →  quyết định bật/tắt thiết bị
```
Nút nhấn ở Buổi 1 cũng là khung này, chỉ khác: nút cho **2 trạng thái** (0/1), còn cảm biến cho **dải giá trị liên tục** nên phải **tự chọn ngưỡng**.

---

## Bài 4A — Cảm biến ánh sáng (LDR)

Mục đích: học `analogRead` + chỉnh ngưỡng. Ví dụ "đèn tự bật khi trời tối".

### Linh kiện
- 1 **Photoresistor (LDR)**.
- 1 **điện trở 10 kΩ** (tạo mạch chia áp).
- 1 **LED + điện trở 220 Ω** (đèn báo, như Bài 1).

### Nối dây — mạch "chia áp"
LDR và điện trở 10 kΩ nối **nối tiếp**, Arduino đọc **điểm giữa** bằng `A0`:
```
5V ──→ LDR ──┬──→ A0
             └──[10kΩ]──→ GND
```
- Một chân LDR → **5V**.
- Chân kia LDR → **điểm giữa**: vừa nối **A0**, vừa qua **10 kΩ → GND**.
- Đèn: `chân 13 → 220 Ω → LED(+) → LED(−) → GND`.

> **Vì sao cần điện trở 10 kΩ?** Nếu chỉ có LDR, A0 không đo được "độ sáng". Mạch chia áp biến thay đổi điện trở của LDR thành thay đổi **điện áp** ở điểm giữa — thứ A0 đọc được.

### Code (Blocks)
Tạo biến `giatri`, xếp trong `forever`:
```
forever:
  set [giatri] to ( read analog pin [A0] )
  print [giatri] to Serial Monitor
  if ( [giatri] < [500] ) then
      set pin [13] to [HIGH]      // tối → bật đèn
  else
      set pin [13] to [LOW]
  wait [0.1] seconds
```
Bản C++ tương đương:
```cpp
int sensorPin = A0;
int ledPin = 13;
int threshold = 500;        // adjust after reading real values

void setup() {
  pinMode(ledPin, OUTPUT);
  Serial.begin(9600);
}

void loop() {
  int value = analogRead(sensorPin);   // 0..1023
  Serial.println(value);
  if (value < threshold) digitalWrite(ledPin, HIGH);   // dark -> on
  else                   digitalWrite(ledPin, LOW);
  delay(100);
}
```

### Chạy & chỉnh ngưỡng (bước quan trọng nhất)
1. **Start Simulation** → mở **Serial Monitor** (nút dưới vùng code) → thấy số chạy liên tục.
2. **Bấm vào LDR** lúc đang chạy → hiện thanh trượt độ sáng → kéo → số đổi theo (sáng = số lớn, tối = số nhỏ).
3. Chọn `threshold` nằm **giữa** giá trị lúc sáng và lúc tối, sửa lại trong code.

---

## Bài 4B — Cảm biến nhiệt độ (TMP36)

Sát chủ đề cháy rừng: *nhiệt vượt ngưỡng → báo cháy*. TMP36 **không cần** điện trở chia áp (nó tự xuất điện áp theo nhiệt).

### Linh kiện
- 1 **Temperature Sensor [TMP36]**.
- 1 **LED đỏ + 220 Ω** (đèn báo cháy).

### Nối dây — 3 chân, đúng thứ tự
Nhìn **mặt phẳng (có chữ)** của cảm biến, 3 chân chĩa xuống, thứ tự **trái → giữa → phải**:
- **Chân trái → 5V**
- **Chân GIỮA → A0** (chân tín hiệu — quan trọng nhất)
- **Chân phải → GND**

> ⚠️ **Hai lỗi chết người với TMP36:**
> - **Thiếu/sai chân giữa:** A0 bị "lửng" → đọc số rác → báo nhiệt ~400°C giả → đèn sáng mãi. (Luôn kiểm chân giữa → A0, cùng cột.)
> - **Cắm ngược +/−:** TinkerCAD báo "bốc khói" (hỏng). Rê chuột lên chân để xem tên trước khi nối.

### Code (Blocks) — có khối đọc nhiệt độ sẵn
TinkerCAD có khối **`read temperature sensor on pin [A0] in [°C]`** (nhóm **Input**) trả **thẳng ra độ C**, khỏi phải tự đổi điện áp:
```
forever:
  set [nhietdo] to ( read temperature sensor on pin [A0] in [°C] )
  print [nhietdo] to Serial Monitor
  if ( [nhietdo] > [40] ) then
      set pin [13] to [HIGH]      // nóng → báo cháy
  else
      set pin [13] to [LOW]
  wait [0.5] seconds
```

> **Cạm bẫy:** nếu dùng nhầm khối `read analog pin A0` (giá trị thô 0–1023) rồi so với `> 40`, thì ở nhiệt phòng giá trị thô đã ~150 > 40 → **đèn sáng suốt**. Phải dùng đúng khối **đọc nhiệt độ** để `40` mang nghĩa **40°C**.

Bản C++ (nếu tự đổi từ chân analog):
```cpp
int tempPin = A0, ledPin = 13;

void setup() { pinMode(ledPin, OUTPUT); Serial.begin(9600); }

void loop() {
  float v = analogRead(tempPin) * 5.0 / 1024.0;   // ADC -> volt
  float tempC = (v - 0.5) * 100;                   // TMP36 formula
  Serial.println(tempC);
  if (tempC > 40) digitalWrite(ledPin, HIGH);
  else            digitalWrite(ledPin, LOW);
  delay(500);
}
```

### Chạy
Bấm vào TMP36 → kéo thanh nhiệt độ: dưới 40°C đèn **tắt**, trên 40°C đèn **bật** = báo cháy.

---

## Dự án hoàn chỉnh — Hệ cảnh báo cháy 3 mức

Ghép tất cả: cảm biến nhiệt + **3 đèn** (xanh/vàng/đỏ) + **còi** + **servo** (van nước). Đây là một sản phẩm dạng Task 1 hoàn chỉnh.

### Bảng chân
| Thiết bị | Chân | Nguồn | Vai trò |
|---|---|---|---|
| LED xanh | 11 (qua 220 Ω) | − GND | an toàn |
| LED vàng | 12 (qua 220 Ω) | − GND | cảnh báo |
| LED đỏ | 13 (qua 220 Ω) | − GND | nguy hiểm |
| Còi (Piezo) | 8 | − GND | kêu khi cháy |
| Servo (van) | 9 (tín hiệu) | +5V, −GND | lắc khi cháy |
| TMP36 | A0 (chân giữa) | +5V, −GND | đọc nhiệt |

**Cách đi dây gọn:** nuôi **2 thanh nguồn trước** — `5V → thanh + (đỏ)`, `GND → thanh − (xanh)`. Sau đó mọi chân nguồn của thiết bị bám vào 2 thanh này (chỉ cần 1 dây 5V và 1 dây GND về Arduino).

### Logic 3 mức
```
nhiệt < 40°C        → đèn XANH,  van đóng,     còi tắt
40 ≤ nhiệt < 60°C   → đèn VÀNG,  van đóng,     còi tắt
nhiệt ≥ 60°C        → đèn ĐỎ,   servo lắc 0↔180, CÒI kêu
```

### Code (C++)
```cpp
#include <Servo.h>
Servo valve;

int tempPin = A0;
int ledGreen = 11, ledYellow = 12, ledRed = 13, buzzer = 8;

void setup() {
  pinMode(ledGreen, OUTPUT);
  pinMode(ledYellow, OUTPUT);
  pinMode(ledRed, OUTPUT);
  pinMode(buzzer, OUTPUT);
  valve.attach(9);
  Serial.begin(9600);
}

float readTempC() {
  float v = analogRead(tempPin) * 5.0 / 1024.0;
  return (v - 0.5) * 100;
}

void loop() {
  float t = readTempC();
  Serial.println(t);

  // reset all outputs first
  digitalWrite(ledGreen, LOW);
  digitalWrite(ledYellow, LOW);
  digitalWrite(ledRed, LOW);
  noTone(buzzer);

  if (t < 40) {                      // safe
    digitalWrite(ledGreen, HIGH);
    valve.write(0);
  } else if (t < 60) {               // warning
    digitalWrite(ledYellow, HIGH);
    valve.write(0);
  } else {                           // danger
    digitalWrite(ledRed, HIGH);
    valve.write(0);   delay(300);    // sweep valve 0 <-> 180
    valve.write(180); delay(300);
    tone(buzzer, 1000, 300);         // alarm sound
  }
  delay(50);
}
```

### Hướng dẫn tương ứng cho Blocks
- Đọc nhiệt: khối **`read temperature sensor on pin [A0] in [°C]`**.
- 3 mức: dùng khối **if / else**, bấm **bánh răng** trong khối `if` để thêm nhánh **`else if`**.
- Còi: **`play speaker on pin [8] with tone [1000] for [0.3] sec`** và **`turn off speaker on pin [8]`** (nhóm Output).
- Servo: **`rotate servo on pin [9] to [0]/[180] degrees`** + khối **`wait 0.3 secs`** giữa hai lệnh để thấy nó lắc.

> Servo SG90 là loại **quét góc 0–180°** (không quay tròn vô tận). Muốn "quét" thì đổi góc 0↔180 lặp lại, có `wait` giữa mỗi lần. Muốn quay tròn đều một chiều thì phải dùng **động cơ DC** (cần thêm transistor + diode).

### Lắp & test từng phần (đừng lắp hết một lúc)
1. Nuôi 2 thanh nguồn (5V, GND).
2. **3 LED** trước → test sáng lần lượt.
3. Thêm **còi** → test kêu.
4. Thêm **servo** → test lắc.
5. Thêm **TMP36** → kéo nhiệt thử 3 mức.

Mỗi lần thêm 1 thiết bị thì chạy thử rồi mới thêm tiếp — dễ dò lỗi hơn nhiều.

---

## Xử lý lỗi cảm biến (Troubleshooting)

### Serial Monitor không hiện số
- Chưa **Start Simulation**, hoặc chưa bấm mở khung **"Serial Monitor"** (ở dưới vùng code). Số chỉ hiện khi đang chạy.
- Code chưa có `Serial.begin(9600)` / chưa có khối *print to Serial Monitor*.

### Giá trị analog "đứng im" ở 0 hoặc 1023
- Mạch chia áp sai: thiếu **5V**, thiếu **GND**, hoặc thiếu **điện trở** (LDR), hoặc **chân giữa TMP36 chưa nối A0**.
- Dây A0 **lệch cột** so với chân tín hiệu của cảm biến.

### Đèn báo sáng mãi / không phản ứng với cảm biến
- **TMP36:** dùng nhầm khối `read analog pin` thay vì `read temperature sensor` → ngưỡng sai đơn vị. Hoặc chân giữa chưa nối A0 → nhiệt độ giả rất cao.
- Ngưỡng đặt quá thấp/cao so với dải giá trị thật → mở Serial Monitor xem số rồi chọn lại.

### Servo chỉ quay một lần, không lắc liên tục
- Khối `rotate servo` chỉ đưa về **một vị trí rồi đứng im**. Phải lặp đổi góc 0↔180 (có `wait`) trong vòng lặp.

---

## Bài 5 — Động cơ DC (điều khiển bánh xe robot)

Robot di chuyển bằng **động cơ DC**. Điểm mấu chốt: **không bao giờ nối motor thẳng vào chân Arduino**.

> **Vì sao?** Chân Arduino chỉ cấp được ~40 mA, còn motor "ngốn" hàng trăm mA và sinh **dòng dội ngược (back-EMF)** khi dừng/đảo chiều → cắm thẳng là **cháy chân**. Phải dùng **transistor** (bật/tắt + tốc độ, một chiều) hoặc **mạch cầu H / L293D** (đổi chiều tiến–lùi).

### Bài 5A — Một motor: bật/tắt + chỉnh tốc độ (transistor)
Linh kiện: 1 **DC Motor**, 1 **NPN transistor** (2N2222), 1 **điện trở 1 kΩ**, 1 **điôt** (1N4007).

Nối dây:
```
chân ~9 ──[1kΩ]──► Base (B) của NPN
5V ──► motor ──► Collector (C);   Emitter (E) ──► GND
điôt song song motor, vạch (cực −) hướng về +5V   // chống dội
```
Code (PWM chỉnh tốc độ):
```cpp
int motorPin = 9;             // ~PWM, qua transistor
void setup() { pinMode(motorPin, OUTPUT); }
void loop() {
  analogWrite(motorPin, 200); // speed 0..255
  delay(2000);
  analogWrite(motorPin, 0);   // stop
  delay(1000);
}
```
- `analogWrite(9, 0..255)` → **tốc độ** (0 = dừng, 255 = nhanh nhất).
- Transistor kiểu này **chỉ quay một chiều** (không lùi được).

### Bài 5B — Đổi chiều tiến/lùi (mạch cầu H — L293D)
Muốn robot **tiến, lùi, rẽ** thì cần đảo chiều dòng qua motor → dùng **cầu H**. IC **L293D** lái được **2 motor** và đảo chiều.

Nối (một motor):
```
EN1 → chân ~5 (PWM, tốc độ)
IN1 → chân 4,  IN2 → chân 3   (quyết định chiều)
OUT1, OUT2 → 2 đầu motor
VCC1 → 5V (logic),  VCC2 → nguồn motor,  GND → GND chung
```
Bảng điều khiển chiều:

| IN1 | IN2 | Kết quả |
|---|---|---|
| HIGH | LOW | TIẾN (quay thuận) |
| LOW | HIGH | LÙI (quay ngược) |
| giống nhau | giống nhau | DỪNG |

`EN1 = analogWrite(0..255)` → chỉnh **tốc độ**.

Code (một motor, L293D):
```cpp
int EN1 = 5, IN1 = 4, IN2 = 3;
void setup() {
  pinMode(EN1, OUTPUT); pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
}
void forward(int s)  { digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);  analogWrite(EN1, s); }
void backward(int s) { digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH); analogWrite(EN1, s); }
void stopMotor()     { analogWrite(EN1, 0); }
void loop() {
  forward(200);  delay(2000);
  backward(200); delay(2000);
  stopMotor();   delay(1000);
}
```

### Bài 5C — Liên hệ robot 4 bánh
- 4 bánh = **4 motor** → cần **4 kênh cầu H**: dùng **2 IC L293D** (mỗi IC 2 motor) hoặc **module L298N** (mỗi module 2 motor → 2 module).
- Điều khiển cơ bản: **tiến** = 4 motor cùng tiến; **lùi** = 4 cùng lùi; **rẽ** = hai bên khác tốc độ hoặc khác chiều.
- Trên robot thật: motor dùng **nguồn pin riêng** (2×18650), nhưng phải **chung GND** với Arduino; luôn có **điôt/cầu H** bảo vệ. (Dự án này điều khiển bằng PS2 + bánh mecanum — xem tài liệu phần cứng của robot.)

> **Lỗi motor hay gặp:** cắm motor thẳng vào chân (không chạy / nóng chân); quên **điôt chống dội**; quên **GND chung** giữa nguồn motor và Arduino (motor không chạy dù code đúng); dùng chân **không phải PWM** cho tốc độ (chỉ bật/tắt được, không chỉnh tốc độ) — chân PWM có dấu `~`.

---

## Bài toán thực tế STEM (luyện tập theo chủ đề phòng cháy rừng)

Phần này biến các mạch đã học thành **thử thách có bối cảnh** cho học sinh THCS. Mỗi bài theo đúng chuẩn STEM: **tình huống thật → yêu cầu kỹ thuật → tiêu chí "đạt" đo được → mở rộng**. Học sinh không chỉ "làm cho chạy" mà phải **chọn ngưỡng, giải thích vì sao**, và **kiểm chứng** bằng Serial Monitor.

> Cách dùng cho HLV: cho mỗi nhóm 1–2 bài theo sức. Chấm theo **tiêu chí đạt** (có thể bấm giờ, đo bằng Serial Monitor), không chấm theo "đẹp". Khuyến khích nhóm **ghi lại số liệu ngưỡng** để thuyết minh khi làm poster.

### ⭐ Mức 1 — Khởi động (dùng Bài 1–3)

**Bài 1. Đèn báo lối thoát hiểm**
- *Bối cảnh:* Khi có cháy, hành lang mất điện, cần đèn chỉ lối thoát **tự nhấp nháy** để người ta nhìn thấy trong khói.
- *Dùng:* 1 LED + 220 Ω (Bài 1 Blink).
- *Yêu cầu:* Đèn nhấp nháy đều; HS **tự đổi** thời gian sáng/tối.
- *Đạt khi:* đèn nháy đúng nhịp HS đặt (ví dụ sáng 0,2 s – tối 0,2 s = nháy nhanh gây chú ý).
- *Mở rộng:* thêm 2 LED nháy **so le** như đèn báo động thật.

**Bài 2. Đèn tín hiệu cấp độ nguy cơ cháy rừng**
- *Bối cảnh:* Trạm kiểm lâm treo bảng 3 màu: **xanh = an toàn, vàng = cảnh giác, đỏ = cấm vào rừng**.
- *Dùng:* 3 LED (xanh/vàng/đỏ) + 3 điện trở (Bài 2 đèn giao thông).
- *Yêu cầu:* 3 đèn sáng **lần lượt** theo chu kỳ, mỗi màu có thời gian riêng.
- *Đạt khi:* chỉ **một** đèn sáng tại mỗi thời điểm, đúng thứ tự xanh→vàng→đỏ.
- *Mở rộng:* đỏ sáng lâu gấp đôi để nhấn mạnh mức nguy hiểm.

**Bài 3. Nút báo cháy khẩn cấp**
- *Bối cảnh:* Người phát hiện cháy **ấn nút** → còi/đèn báo động bật.
- *Dùng:* 1 nút nhấn + 1 LED (Bài 3). Có buzzer thì thêm còi.
- *Yêu cầu:* Nhấn → báo động; nhả → tắt.
- *Đạt khi:* báo động **chỉ** khi đang nhấn (dùng đúng `mạch nào code nấy`).
- *Mở rộng (khó):* nhấn **một lần** là báo động **kêu mãi** tới khi reset — cần biến "đã kích hoạt" (chốt trạng thái).

### ⭐⭐ Mức 2 — Cảm biến & ngưỡng (dùng Bài 4A/4B)

**Bài 4. Đèn đường tự bật khi trời tối**
- *Bối cảnh:* Đường trong khu rừng/công viên bật đèn khi hoàng hôn, tắt khi sáng → tiết kiệm điện.
- *Dùng:* LDR + 10 kΩ + LED (Bài 4A).
- *Yêu cầu:* Trời tối → đèn bật; trời sáng → đèn tắt.
- *Đạt khi:* HS **đọc Serial Monitor**, tự tìm ngưỡng của phòng mình (che tay vào LDR để thử), ghi lại con số đó.
- *Mở rộng:* thêm 1 LED thứ 2 báo "trời mờ" (2 ngưỡng → sáng / chạng vạng / tối).

**Bài 5. Nhiệt kế cảnh báo quá nóng**
- *Bối cảnh:* Trong rừng/nhà kho, nhiệt độ vượt mức an toàn là dấu hiệu nguy cơ cháy.
- *Dùng:* TMP36 + LED (Bài 4B).
- *Yêu cầu:* Nhiệt độ vượt ngưỡng (ví dụ > 40 °C) → đèn đỏ bật.
- *Đạt khi:* dùng khối **đọc nhiệt độ °C**, chứng minh bằng Serial Monitor khi hơ ấm cảm biến (TinkerCAD có thể kéo thanh nhiệt độ).
- *Mở rộng:* so sánh hai mốc — "ấm bất thường" (vàng) và "nguy hiểm" (đỏ).

### ⭐⭐⭐ Mức 3 — Hệ thống nhiều cảm biến (ghép Bài 4C + Bài 5)

**Bài 6. Hệ cảnh báo cháy rừng 3 mức (sản phẩm chính)**
- *Bối cảnh:* Trạm cảnh báo tự động: càng nóng, phản ứng càng mạnh.
- *Dùng:* TMP36 + 3 LED + buzzer + servo (Dự án hoàn chỉnh).
- *Yêu cầu:* An toàn → xanh; ấm → vàng + còi ngắt quãng; nguy hiểm → đỏ + còi liên tục + servo lắc (mô phỏng mở van/quạt).
- *Đạt khi:* chuyển đúng **3 mức** theo nhiệt độ, mỗi mức có hành động riêng; ghi 3 ngưỡng vào báo cáo.
- *Mở rộng:* thêm **nút "tắt chuông"** (còi im nhưng đèn đỏ vẫn sáng) — kết hợp Bài 3.

**Bài 7. "Mắt khói" — cảnh báo khi vừa nóng vừa tối do khói**
- *Bối cảnh:* Khói làm **tối** đi và đám cháy làm **nóng** lên → báo động chỉ khi **cả hai** cùng xảy ra (giảm báo nhầm).
- *Dùng:* LDR + TMP36 + LED + buzzer.
- *Yêu cầu:* Báo động khi `(tối hơn ngưỡng) VÀ (nóng hơn ngưỡng)`.
- *Đạt khi:* che LDR **một mình** → không báo; hơ nóng **một mình** → không báo; **cả hai** → báo. (Dạy phép **AND** logic.)
- *Mở rộng:* đổi thành **HOẶC** và cho HS giải thích khác nhau thế nào, cái nào an toàn hơn.

**Bài 8. Quạt/bơm hạ nhiệt tự động**
- *Bối cảnh:* Nóng quá thì **bật quạt hút khói / bơm nước**, nguội thì tắt.
- *Dùng:* TMP36 + motor DC (transistor, Bài 5A).
- *Yêu cầu:* Nhiệt độ cao → motor chạy; **càng nóng càng nhanh** (map nhiệt độ → tốc độ PWM 0–255).
- *Đạt khi:* motor đứng yên khi mát, quay nhanh dần khi hơ nóng (xem được bằng Serial Monitor + mắt).
- *Mở rộng (nâng cao):* dùng cầu H (Bài 5B) cho "quạt thổi" vs "quạt hút" (đảo chiều).

> **Gợi ý chấm điểm STEM:** 40% chạy đúng tiêu chí · 30% giải thích được **vì sao chọn ngưỡng đó** (có số liệu Serial Monitor) · 20% lắp mạch gọn/đúng màu dây · 10% ý tưởng mở rộng. Thưởng điểm nhóm biết **test từng phần** trước khi ghép.

---

## Liên hệ chủ đề & hướng mở rộng
Khung "cảm biến → ngưỡng → hành động" dùng lại được cho mọi đề phòng cháy rừng:
- Thay TMP36 bằng **cảm biến khí/khói** → phát hiện khói.
- Thêm **nhiều mức ngưỡng** (xanh/vàng/đỏ) để phân loại nguy cơ.
- Thêm **servo/động cơ** mô phỏng van phun, quạt hút khói.
- Dùng **Serial Monitor** như "nhật ký" để thuyết minh số liệu khi làm poster.
