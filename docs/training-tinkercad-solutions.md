# Lời giải TinkerCAD cho các topic luyện Task 1 (Buổi 1)

Lời giải mẫu cho 9 topic luyện tập ở [kế hoạch Buổi 1](#). Mỗi bài gồm: **linh kiện → nối dây → code → mở rộng**.
Code viết bằng C++ (Arduino) — trên TinkerCAD có thể chuyển qua lại với Blocks (`Code → Blocks + Text`).

> **Lưu ý chung khi chạy mô phỏng (bắt buộc đọc):**
> - Các **ngưỡng Analog** (ánh sáng, độ ẩm, nhiệt) ở đây là giá trị mẫu. Sau khi `Start Simulation`, hãy kéo thanh trượt của cảm biến, đọc số in ra **Serial Monitor** rồi **chỉnh lại ngưỡng** cho đúng.
> - **Mọi LED phải mắc nối tiếp điện trở 220Ω–330Ω.** Nút nhấn mắc kèm điện trở kéo xuống 10kΩ về GND. Quang trở/soil mắc cầu phân áp với điện trở 10kΩ.
> - **Động cơ DC (máy bơm, quạt) KHÔNG nối thẳng vào chân Arduino** (dòng quá lớn). Dùng **transistor NPN** (ví dụ 2N2222): chân Arduino → điện trở 1kΩ → **Base**; **Collector** → cực âm động cơ; **Emitter** → GND; cực dương động cơ → 5V; mắc **diode** song song động cơ (chống dòng ngược). Servo thì nối thẳng được (GND/5V/signal).
> - Cú pháp đặt tên khi thi: `[Số hiệu đội]_[Tên đội]_[Tên sản phẩm]`.

---

## A. Topic bám chủ đề "Thanh Hỏa" (phòng chống cháy rừng & phục hồi sinh thái)

### Topic 1 — Trạm cảnh báo cháy rừng sớm

**Linh kiện:** cảm biến nhiệt TMP36, quang trở (LDR) + điện trở 10kΩ, LED đỏ + 220Ω, buzzer.

**Nối dây:**
- TMP36: chân trái → 5V, chân phải → GND, chân giữa (Vout) → **A0**.
- LDR + 10kΩ thành cầu phân áp: điểm giữa → **A1**.
- LED đỏ: **chân 13** → 220Ω → Anode, Cathode → GND.
- Buzzer: chân dương → **chân 8**, chân âm → GND.

```cpp
const int PIN_TEMP = A0;
const int PIN_LDR  = A1;
const int PIN_LED  = 13;
const int PIN_BUZZ = 8;

void setup() {
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BUZZ, OUTPUT);
  Serial.begin(9600);
}

void loop() {
  int raw = analogRead(PIN_TEMP);
  float volt = raw * 5.0 / 1023.0;
  float tempC = (volt - 0.5) * 100.0;   // TMP36: 10mV/C, 500mV at 0C
  int light = analogRead(PIN_LDR);

  bool fire = (tempC > 50) || (light > 800);  // tune thresholds in the sim
  if (fire) {
    digitalWrite(PIN_LED, HIGH);
    tone(PIN_BUZZ, 2000);
  } else {
    digitalWrite(PIN_LED, LOW);
    noTone(PIN_BUZZ);
  }
  Serial.print("T="); Serial.print(tempC);
  Serial.print("C L="); Serial.println(light);
  delay(200);
}
```

**Mở rộng:** thêm servo mở "van nước" khi `fire`; 3 mức cảnh báo (an toàn / cảnh giác / cháy) bằng LED xanh–vàng–đỏ; hiện nhiệt độ ra LCD.

---

### Topic 2 — Hệ tưới phục hồi rừng tự động

**Linh kiện:** cảm biến độ ẩm đất, động cơ DC (máy bơm) qua transistor NPN, LED báo.

**Nối dây:**
- Soil sensor: VCC → 5V, GND → GND, SIG → **A0**.
- Máy bơm (DC motor) qua transistor: **chân 9** → 1kΩ → Base (xem lưu ý chung).
- LED: **chân 13** → 220Ω → Anode, Cathode → GND.

```cpp
const int PIN_SOIL = A0;
const int PIN_PUMP = 9;    // NPN transistor base via 1k resistor
const int PIN_LED  = 13;
const int DRY = 400;       // below this = too dry; tune in the sim

void setup() {
  pinMode(PIN_PUMP, OUTPUT);
  pinMode(PIN_LED, OUTPUT);
  Serial.begin(9600);
}

void loop() {
  int moist = analogRead(PIN_SOIL);
  if (moist < DRY) {            // soil too dry -> water
    digitalWrite(PIN_PUMP, HIGH);
    digitalWrite(PIN_LED, HIGH);
  } else {                      // moist enough -> stop
    digitalWrite(PIN_PUMP, LOW);
    digitalWrite(PIN_LED, LOW);
  }
  Serial.println(moist);
  delay(300);
}
```

**Mở rộng:** dùng servo làm van điều tiết thay máy bơm; hiện % ẩm ra LCD; 2 ngưỡng (bật khi rất khô, tắt khi đủ ẩm) để bơm không rung liên tục.

---

### Topic 3 — Barrier chặn lối vào vùng rừng nguy hiểm

**Linh kiện:** cảm biến siêu âm (PING 3 chân), servo SG90, buzzer.

**Nối dây:**
- Siêu âm PING: GND → GND, 5V → 5V, SIG → **chân 7**.
- Servo: nâu→GND, đỏ→5V, cam→**chân 9**.
- Buzzer: dương → **chân 8**, âm → GND.

```cpp
#include <Servo.h>
const int PIN_SIG  = 7;
const int PIN_BUZZ = 8;
Servo gate;

long readDistanceCm() {
  pinMode(PIN_SIG, OUTPUT);
  digitalWrite(PIN_SIG, LOW);  delayMicroseconds(2);
  digitalWrite(PIN_SIG, HIGH); delayMicroseconds(10);
  digitalWrite(PIN_SIG, LOW);
  pinMode(PIN_SIG, INPUT);
  long us = pulseIn(PIN_SIG, HIGH);
  return us / 58;              // microseconds -> cm
}

void setup() {
  gate.attach(9);
  pinMode(PIN_BUZZ, OUTPUT);
  gate.write(0);               // barrier closed
  Serial.begin(9600);
}

void loop() {
  long d = readDistanceCm();
  if (d > 0 && d < 20) {       // something near -> open + beep
    gate.write(90);
    tone(PIN_BUZZ, 1500, 200);
  } else {
    gate.write(0);
  }
  Serial.println(d);
  delay(200);
}
```

**Mở rộng:** chỉ mở khi bấm đúng "mã" (nút nhấn); đếm số lượt ra vào và in Serial.

---

### Topic 4 — Đèn tín hiệu khẩn cấp theo ánh sáng

**Linh kiện:** quang trở (LDR) + 10kΩ, LED + 220Ω (nối chân PWM).

**Nối dây:**
- LDR + 10kΩ cầu phân áp: điểm giữa → **A0**.
- LED: **chân 9** (PWM `~`) → 220Ω → Anode, Cathode → GND.

```cpp
const int PIN_LDR = A0;
const int PIN_LED = 9;     // PWM pin

void setup() {
  pinMode(PIN_LED, OUTPUT);
  Serial.begin(9600);
}

void loop() {
  int light = analogRead(PIN_LDR);           // 0..1023
  int bright = map(light, 0, 1023, 255, 0);  // darker -> brighter (flip if reversed)
  analogWrite(PIN_LED, bright);
  Serial.println(light);
  delay(100);
}
```

**Mở rộng:** thêm nhiều LED dẫn đường bật tuần tự; kết hợp PIR chỉ sáng mạnh khi có người.

> Nếu quan sát thấy LED sáng khi trời sáng (ngược), đảo lại: `map(light, 0, 1023, 0, 255)` hoặc đổi vị trí LDR/điện trở trong cầu phân áp.

---

### Topic 5 — Cảnh báo chuyển động trong vùng cấm

**Linh kiện:** cảm biến PIR, buzzer, LED + 220Ω.

**Nối dây:**
- PIR: VCC → 5V, GND → GND, OUT → **chân 2**.
- LED: **chân 13** → 220Ω → Anode, Cathode → GND.
- Buzzer: dương → **chân 8**, âm → GND.

```cpp
const int PIN_PIR  = 2;
const int PIN_LED  = 13;
const int PIN_BUZZ = 8;
int count = 0;
int last  = LOW;

void setup() {
  pinMode(PIN_PIR, INPUT);
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BUZZ, OUTPUT);
  Serial.begin(9600);
}

void loop() {
  int motion = digitalRead(PIN_PIR);
  if (motion == HIGH) {
    digitalWrite(PIN_LED, HIGH);
    tone(PIN_BUZZ, 2000);
    if (last == LOW) {                 // count only on a new entry
      count++;
      Serial.print("Intrusions="); Serial.println(count);
    }
  } else {
    digitalWrite(PIN_LED, LOW);
    noTone(PIN_BUZZ);
  }
  last = motion;
  delay(100);
}
```

**Mở rộng:** hiện số lần lên LCD; chỉ cảnh báo ban đêm (thêm LDR); gửi "tin nhắn" ra Serial Monitor như log.

---

## B. Topic đời thường (luyện phản xạ, sát đề ví dụ của BTC)

### Topic 6 — Nút giao kẹt xe giờ tan trường (đèn giao thông)

**Linh kiện:** 3 LED (đỏ/vàng/xanh) + 3 điện trở 220Ω, breadboard.

**Nối dây:** LED đỏ → **chân 13**, vàng → **chân 12**, xanh → **chân 11** (mỗi LED qua 220Ω), các Cathode nối chung đường GND trên breadboard.

```cpp
const int R = 13, Y = 12, G = 11;

void setup() {
  pinMode(R, OUTPUT);
  pinMode(Y, OUTPUT);
  pinMode(G, OUTPUT);
}

void loop() {
  digitalWrite(G, HIGH); delay(5000); digitalWrite(G, LOW);  // go
  digitalWrite(Y, HIGH); delay(2000); digitalWrite(Y, LOW);  // slow
  digitalWrite(R, HIGH); delay(5000); digitalWrite(R, LOW);  // stop
}
```

**Mở rộng:** thêm siêu âm đếm xe để kéo dài đèn xanh khi đông; đèn vàng nhấp nháy chế độ ban đêm.

---

### Topic 7 — Bãi đỗ xe báo chỗ trống

**Linh kiện:** siêu âm (PING 3 chân), LED xanh + LED đỏ (mỗi LED 220Ω).

**Nối dây:** SIG → **chân 7**; LED xanh (trống) → **chân 12**; LED đỏ (có xe) → **chân 13**.

```cpp
const int PIN_SIG = 7, LED_FREE = 12, LED_BUSY = 13;

long readCm() {
  pinMode(PIN_SIG, OUTPUT);
  digitalWrite(PIN_SIG, LOW);  delayMicroseconds(2);
  digitalWrite(PIN_SIG, HIGH); delayMicroseconds(10);
  digitalWrite(PIN_SIG, LOW);
  pinMode(PIN_SIG, INPUT);
  return pulseIn(PIN_SIG, HIGH) / 58;
}

void setup() {
  pinMode(LED_FREE, OUTPUT);
  pinMode(LED_BUSY, OUTPUT);
  Serial.begin(9600);
}

void loop() {
  long d = readCm();
  if (d > 0 && d < 10) {               // a car is parked
    digitalWrite(LED_BUSY, HIGH);
    digitalWrite(LED_FREE, LOW);
  } else {                             // slot free
    digitalWrite(LED_FREE, HIGH);
    digitalWrite(LED_BUSY, LOW);
  }
  Serial.println(d);
  delay(200);
}
```

**Mở rộng:** nhiều chỗ đỗ (nhiều cảm biến); đếm tổng số chỗ trống hiện ra LCD.

---

### Topic 8 — Chuông cửa thông minh

**Linh kiện:** nút nhấn + điện trở 10kΩ, buzzer, LED + 220Ω.

**Nối dây:** nút: 1 chân → 5V, chân còn lại → **chân 2** đồng thời qua 10kΩ về GND. Buzzer → **chân 8**. LED → **chân 13**.

```cpp
const int BTN = 2, BUZ = 8, LED = 13;
int melody[] = {262, 330, 392, 523};   // C D-mi G C

void setup() {
  pinMode(BTN, INPUT);
  pinMode(BUZ, OUTPUT);
  pinMode(LED, OUTPUT);
}

void loop() {
  if (digitalRead(BTN) == HIGH) {       // button pressed
    digitalWrite(LED, HIGH);
    for (int i = 0; i < 4; i++) {
      tone(BUZ, melody[i], 250);
      delay(300);
    }
    noTone(BUZ);
    digitalWrite(LED, LOW);
  }
}
```

**Mở rộng:** thêm PIR báo "có khách" trước khi bấm; đổi giai điệu; đếm số lần bấm.

---

### Topic 9 — Đèn đường thông minh (LDR + PIR)

**Linh kiện:** quang trở (LDR) + 10kΩ, PIR, LED + 220Ω (chân PWM).

**Nối dây:** LDR cầu phân áp → **A0**; PIR OUT → **chân 2**; LED → **chân 9** (PWM) → 220Ω.

```cpp
const int PIN_LDR = A0, PIN_PIR = 2, PIN_LED = 9;
const int DARK = 600;      // above this = dark; tune in the sim

void setup() {
  pinMode(PIN_PIR, INPUT);
  pinMode(PIN_LED, OUTPUT);
  Serial.begin(9600);
}

void loop() {
  int light  = analogRead(PIN_LDR);
  int motion = digitalRead(PIN_PIR);

  if (light > DARK && motion == HIGH) {
    analogWrite(PIN_LED, 255);   // dark + person -> full brightness
  } else if (light > DARK) {
    analogWrite(PIN_LED, 40);    // dark only -> dim standby
  } else {
    analogWrite(PIN_LED, 0);     // daytime -> off
  }
  delay(100);
}
```

**Mở rộng:** nhiều cột đèn nối tiếp; giữ sáng thêm vài giây sau khi hết chuyển động.

---

## Ví dụ hoàn chỉnh: từ bản bắt buộc đến bản mở rộng

Đây là cách làm bài thi đúng chuẩn: **làm xong phần bắt buộc cho chạy được trước (ăn điểm chắc), còn giờ mới mở rộng để ăn thêm điểm.** Dưới đây lấy **Topic 1 – Trạm cảnh báo cháy rừng** làm mẫu.

### Bước 1 — Bản bắt buộc (v1): phát hiện → báo động

Chính là code ở [Topic 1](#topic-1--trạm-cảnh-báo-cháy-rừng-sớm): đọc nhiệt + ánh sáng, vượt ngưỡng thì bật LED đỏ + còi. **Chạy được `Start Simulation` là đã có điểm.** Đừng làm gì thêm cho tới khi bản này chạy ổn.

### Bước 2 — Bản mở rộng (v2): 3 mức cảnh báo + tự mở van nước

Thêm: LED xanh/vàng/đỏ cho 3 mức (an toàn / cảnh giác / cháy), và **servo mở van nước** khi cháy.

**Thêm linh kiện:** LED xanh → chân 11, LED vàng → chân 12 (mỗi LED 220Ω); servo "van nước" → chân 9. (LED đỏ chuyển sang chân 13.)

```cpp
#include <Servo.h>
const int PIN_TEMP = A0, PIN_LDR = A1;
const int LED_OK = 11, LED_WARN = 12, LED_FIRE = 13;
const int PIN_BUZZ = 8;
Servo valve;

void allLedsOff() {
  digitalWrite(LED_OK, LOW);
  digitalWrite(LED_WARN, LOW);
  digitalWrite(LED_FIRE, LOW);
}

void setup() {
  pinMode(LED_OK, OUTPUT);
  pinMode(LED_WARN, OUTPUT);
  pinMode(LED_FIRE, OUTPUT);
  pinMode(PIN_BUZZ, OUTPUT);
  valve.attach(9);
  valve.write(0);                 // water valve closed
  Serial.begin(9600);
}

void loop() {
  float volt  = analogRead(PIN_TEMP) * 5.0 / 1023.0;
  float tempC = (volt - 0.5) * 100.0;
  int   light = analogRead(PIN_LDR);

  allLedsOff();
  if (tempC > 50 || light > 800) {          // level 2: FIRE
    digitalWrite(LED_FIRE, HIGH);
    tone(PIN_BUZZ, 2500);
    valve.write(90);                        // open water valve
  } else if (tempC > 40 || light > 600) {   // level 1: WARNING
    digitalWrite(LED_WARN, HIGH);
    noTone(PIN_BUZZ);
    valve.write(0);
  } else {                                  // level 0: SAFE
    digitalWrite(LED_OK, HIGH);
    noTone(PIN_BUZZ);
    valve.write(0);
  }
  Serial.print("T="); Serial.print(tempC);
  Serial.print(" L="); Serial.println(light);
  delay(200);
}
```

So với v1 chỉ thêm: 1 cấu trúc `if / else if / else` (3 mức) và vài dòng điều khiển servo — **ít rủi ro, thêm nhiều điểm**. Nếu còn giờ nữa thì thêm LCD hiện nhiệt độ (cần chân trống, dùng thư viện `LiquidCrystal`).

### Công thức mở rộng (áp dụng cho MỌI đề)

Khi xong phần bắt buộc, chọn 1–2 hướng dưới đây để nâng cấp. Mỗi hướng chỉ thêm vài dòng:

| # | Hướng mở rộng | Kỹ thuật thêm vào | Hợp với topic nào |
|---|---|---|---|
| 1 | **Nhiều mức** thay vì bật/tắt | 1 cảm biến → nhiều ngưỡng → `if / else if / else` | 1, 2, 4 |
| 2 | **Thêm cơ cấu chấp hành** (không chỉ báo mà "làm") | servo mở van / barrier, motor bơm/quạt | 1, 2, 3 |
| 3 | **Kết hợp 2 cảm biến** cho chính xác | điều kiện `&&` (AND) hoặc `\|\|` (OR) | 5, 9 |
| 4 | **Thêm hiển thị** | từ `Serial.print` → màn hình LCD 16×2 | mọi topic |
| 5 | **Đếm / nhớ trạng thái** | biến đếm + biến `last` để bắt sự kiện mới | 5, 7, 8 |
| 6 | **Cho người dùng chỉnh ngưỡng** | biến trở → `analogRead` làm ngưỡng động | 1, 2, 4 |
| 7 | **Lọc nhiễu / giữ trạng thái** | giữ cảnh báo thêm vài giây, lấy trung bình nhiều lần đọc | 3, 5, 9 |

**Khuôn mẫu các kỹ thuật trên:**

```cpp
// (1) Nhiều mức
if      (v > 800) { /* mức cao  */ }
else if (v > 500) { /* mức vừa  */ }
else              { /* an toàn  */ }

// (3) Kết hợp 2 cảm biến
if (light > DARK && motion == HIGH) { /* tối VÀ có người */ }

// (5) Đếm sự kiện mới (chỉ +1 mỗi lần chuyển trạng thái)
if (state == HIGH && last == LOW) count++;
last = state;

// (6) Biến trở làm núm ngưỡng
int threshold = analogRead(A1);          // vặn núm để đổi ngưỡng
if (analogRead(A0) > threshold) { /* báo động */ }

// (7) Giữ cảnh báo thêm 3 giây sau khi hết tín hiệu
if (triggered) lastSeen = millis();
bool active = (millis() - lastSeen < 3000);
```

> **Quy tắc an toàn khi mở rộng:** mỗi lần chỉ thêm **một** hướng, nhấn `Start Simulation` kiểm tra ngay rồi mới thêm hướng tiếp theo. Mở rộng làm hỏng bản đang chạy thì **xóa phần vừa thêm**, nộp bản chạy được — điểm phần bắt buộc quan trọng hơn.

---

## Điều chỉnh thông số lúc đang chạy (không cần Start lại)

**Vấn đề:** ngưỡng để trong code (ví dụ `const int DRY = 400;`). Muốn đổi phải **Stop → sửa số → Start lại** — mỗi lần mất chục giây, thi 60 phút rất phí.

**Cách sửa:** đưa thông số ra **linh kiện chỉnh được khi mô phỏng đang chạy**. Trong TinkerCAD, lúc `Start Simulation` bạn **vẫn tương tác được**: vặn biến trở, bấm nút, kéo thanh trượt cảm biến — giá trị đổi ngay, **không cần Start lại**.

> **Chỉnh được lúc chạy:** biến trở (vặn núm), nút nhấn, công tắc gạt (slide switch), thanh trượt của cảm biến.
> **KHÔNG đổi được lúc chạy:** số trong code (`const`), thuộc tính linh kiện (giá trị điện trở, màu LED) → bắt buộc Stop. Vì vậy mọi thông số cần dò nên đưa ra biến trở/nút.

### Cách 1 — Biến trở làm "núm chỉnh ngưỡng" (hay dùng nhất)

Thay con số cố định bằng `analogRead` của biến trở. Vừa chạy vừa vặn núm đến khi vừa ý, đọc số trên Serial Monitor.

**Nối dây:** biến trở 3 chân: 2 chân ngoài → 5V và GND, chân giữa → **A1**. Cảm biến chính → **A0**.

```cpp
const int PIN_SENSOR = A0;   // sensor to watch (gas, light, soil...)
const int PIN_POT    = A1;   // potentiometer = live threshold
const int PIN_LED    = 13;
const int PIN_BUZZ   = 8;

void setup() {
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BUZZ, OUTPUT);
  Serial.begin(9600);
}

void loop() {
  int value     = analogRead(PIN_SENSOR);
  int threshold = analogRead(PIN_POT);   // turn the knob -> changes live, no restart
  if (value > threshold) {
    digitalWrite(PIN_LED, HIGH);
    tone(PIN_BUZZ, 2500);
  } else {
    digitalWrite(PIN_LED, LOW);
    noTone(PIN_BUZZ);
  }
  Serial.print("value=");     Serial.print(value);
  Serial.print(" threshold="); Serial.println(threshold);
  delay(200);
}
```

### Cách 2 — Hai nút nhấn Tăng/Giảm ngưỡng theo bước

Cho ngưỡng là một **biến** (không phải `const`), 2 nút cộng/trừ 50 mỗi lần bấm. Chỉnh chính xác hơn núm vặn.

**Nối dây:** nút UP → chân 3, nút DOWN → chân 4 (mỗi nút kèm điện trở kéo xuống 10kΩ về GND). Cảm biến → A0.

```cpp
const int BTN_UP = 3, BTN_DN = 4, PIN_SENSOR = A0, PIN_LED = 13;
int threshold = 500;         // a variable, so it can change while running
int lastUp = LOW, lastDn = LOW;

void setup() {
  pinMode(BTN_UP, INPUT);
  pinMode(BTN_DN, INPUT);
  pinMode(PIN_LED, OUTPUT);
  Serial.begin(9600);
}

void loop() {
  int up = digitalRead(BTN_UP);
  int dn = digitalRead(BTN_DN);
  if (up == HIGH && lastUp == LOW) threshold += 50;   // +50 once per press
  if (dn == HIGH && lastDn == LOW) threshold -= 50;   // -50 once per press
  lastUp = up;
  lastDn = dn;

  int value = analogRead(PIN_SENSOR);
  if (value > threshold) digitalWrite(PIN_LED, HIGH);
  else                   digitalWrite(PIN_LED, LOW);

  Serial.print("threshold="); Serial.println(threshold);
  delay(50);
}
```

### Cách 3 — Nút đổi chế độ (mode) lúc đang chạy

Dùng 1 nút để đổi qua lại các chế độ (ví dụ: tắt / tự động / báo động liên tục) mà không cần Start lại.

```cpp
const int BTN_MODE = 3, PIN_LED = 13;
int mode = 0, lastBtn = LOW;

void setup() {
  pinMode(BTN_MODE, INPUT);
  pinMode(PIN_LED, OUTPUT);
  Serial.begin(9600);
}

void loop() {
  int btn = digitalRead(BTN_MODE);
  if (btn == HIGH && lastBtn == LOW) mode = (mode + 1) % 3;  // cycle 0 -> 1 -> 2 -> 0
  lastBtn = btn;

  if (mode == 0) digitalWrite(PIN_LED, LOW);        // off
  else if (mode == 1) digitalWrite(PIN_LED, HIGH);  // on
  else { digitalWrite(PIN_LED, HIGH); delay(100); digitalWrite(PIN_LED, LOW); delay(100); } // blink

  Serial.print("mode="); Serial.println(mode);
}
```

### Cách 4 — Dãy LED hiển thị mức thông số hiện tại

Để **thấy ngay** ngưỡng (hoặc giá trị cảm biến) đang ở mức nào mà không cần nhìn Serial Monitor: dùng một **dãy LED làm thanh mức (level bar)** — giá trị càng cao thì càng nhiều LED sáng. Vừa vặn biến trở vừa thấy số LED tăng/giảm.

**Nối dây:** 4 LED trên breadboard nối chân **10, 11, 12, 13** (mỗi LED qua 220Ω), Cathode chung về GND. Biến trở chân giữa → **A1**.

```cpp
const int BAR[] = {10, 11, 12, 13};   // 4 LEDs used as a level bar
const int N = 4;
const int PIN_POT = A1;

void setup() {
  for (int i = 0; i < N; i++) pinMode(BAR[i], OUTPUT);
  Serial.begin(9600);
}

void loop() {
  int threshold = analogRead(PIN_POT);          // 0..1023, turn the knob
  int level = map(threshold, 0, 1023, 0, N);    // how many LEDs to light (0..4)
  for (int i = 0; i < N; i++) {
    if (i < level) digitalWrite(BAR[i], HIGH);
    else           digitalWrite(BAR[i], LOW);
  }
  Serial.println(threshold);
  delay(100);
}
```

**Ghép với Cách 1:** cho dãy LED hiện **ngưỡng** đang chỉnh, còn LED đỏ + còi vẫn báo động theo cảm biến — vừa chỉnh vừa thấy mức, không cần Start lại.

**Gọn hơn bằng 1 LED (PWM):** nếu thiếu chân, dùng **một LED ở chân PWM (`~`)**, sáng mờ → tỏ theo mức:

```cpp
int level = analogRead(A1);                 // 0..1023
analogWrite(9, map(level, 0, 1023, 0, 255)); // one LED: brighter = higher value
```

> **Mẹo trình diễn trước giám khảo:** đưa ngưỡng ra biến trở rồi vặn cho báo động bật/tắt ngay tại chỗ — chứng minh sản phẩm "điều chỉnh được", không phải số cứng. Công tắc gạt (slide switch) nối vào 1 chân Digital cũng là công tắc bật/tắt chế độ rất trực quan.

---

## Phụ lục: Thư viện cảm biến TinkerCAD (tra nhanh khi gặp đề lạ)

Mỗi cảm biến dưới đây đều có sẵn trong thư viện TinkerCAD Circuits. Khi gặp đề bất ngờ, chọn cảm biến hợp bối cảnh rồi ghép với kỹ năng đã học. **Quy tắc vàng:** cảm biến trả về **số (Analog 0–1023)** thì đọc bằng `analogRead`, trả về **bật/tắt (Digital 0/1)** thì đọc bằng `digitalRead`.

### Nhóm Analog (đọc bằng `analogRead`, giá trị 0–1023)

| Cảm biến | Chân tín hiệu | Giá trị tăng khi... | Ứng dụng chủ đề Thanh Hỏa |
|---|---|---|---|
| Quang trở (LDR) | A0 (cầu phân áp 10kΩ) | nhiều/ít sáng (tùy cầu phân áp) | đèn khẩn tự bật, phát hiện ánh lửa |
| Độ ẩm đất (Soil) | A0 | đất ẩm hơn | tưới cây phục hồi rừng |
| Nhiệt độ TMP36 | A0 | nóng hơn | cảnh báo cháy theo nhiệt |
| **Cảm biến khí/khói (Gas)** | A0 | khói/khí nhiều hơn | **phát hiện khói cháy rừng** |
| Biến trở (Potentiometer) | A0 | vặn núm | cho người dùng tự chỉnh ngưỡng |
| **Cảm biến lực (Force/FSR)** | A0 | ấn mạnh hơn | nút khẩn cấp, phát hiện vật đè |
| **Cảm biến uốn cong (Flex)** | A0 | uốn cong nhiều hơn | đo rung/đổ của cây, cành gãy |

**Mẫu đọc chung cho mọi cảm biến Analog** (đổi tên/ngưỡng là xong):

```cpp
const int PIN_SENSOR = A0;
const int PIN_LED    = 13;
const int THRESHOLD  = 500;   // tune in the sim via Serial Monitor

void setup() {
  pinMode(PIN_LED, OUTPUT);
  Serial.begin(9600);
}

void loop() {
  int value = analogRead(PIN_SENSOR);   // 0..1023
  Serial.println(value);                // read this to pick THRESHOLD
  if (value > THRESHOLD) digitalWrite(PIN_LED, HIGH);
  else                   digitalWrite(PIN_LED, LOW);
  delay(200);
}
```

**Cảm biến khói/khí (Gas) — bài cảnh báo cháy rừng hoàn chỉnh:** VCC → 5V, GND → GND, SIG → A0. Khói càng dày giá trị càng lớn → vượt ngưỡng thì báo động.

```cpp
const int PIN_GAS  = A0;
const int PIN_LED  = 13;
const int PIN_BUZZ = 8;
const int SMOKE = 600;        // tune in the sim

void setup() {
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BUZZ, OUTPUT);
  Serial.begin(9600);
}

void loop() {
  int gas = analogRead(PIN_GAS);
  if (gas > SMOKE) {           // smoke detected
    digitalWrite(PIN_LED, HIGH);
    tone(PIN_BUZZ, 2500);
  } else {
    digitalWrite(PIN_LED, LOW);
    noTone(PIN_BUZZ);
  }
  Serial.println(gas);
  delay(200);
}
```

**Biến trở làm "núm chỉnh ngưỡng"** (mẹo hay cho đề cần người dùng tinh chỉnh): đọc biến trở ra ngưỡng, rồi so với cảm biến khác.

```cpp
int threshold = analogRead(A1);          // potentiometer sets the threshold
int reading   = analogRead(A0);          // another sensor
bool alarm = (reading > threshold);
```

### Nhóm Digital (đọc bằng `digitalRead`, chỉ 0 hoặc 1)

| Cảm biến | Chân | Trả về HIGH (1) khi... | Ứng dụng chủ đề |
|---|---|---|---|
| PIR (chuyển động) | chân 2 | có vật phát nhiệt di chuyển | phát hiện người/thú vùng cấm |
| **Cảm biến nghiêng (Tilt)** | chân 2 (kéo lên/xuống) | bị nghiêng/lật | báo đổ cây, lật thiết bị |
| **Cảm biến hồng ngoại (IR)** | chân 2 | có vật chắn ở gần | phát hiện vật cản, dò vạch |

**Mẫu đọc chung cho cảm biến Digital:**

```cpp
const int PIN_SENSOR = 2;
const int PIN_LED    = 13;

void setup() {
  pinMode(PIN_SENSOR, INPUT);
  pinMode(PIN_LED, OUTPUT);
  Serial.begin(9600);
}

void loop() {
  int state = digitalRead(PIN_SENSOR);   // 0 or 1
  digitalWrite(PIN_LED, state);          // mirror the sensor
  Serial.println(state);
  delay(100);
}
```

### Nhóm đặc biệt (có cách đọc riêng)

| Cảm biến | Chân | Cách đọc | Dùng ở topic |
|---|---|---|---|
| Siêu âm (Ultrasonic PING) | chân 7 (SIG) | `pulseIn` → đổi ra cm (hàm `readDistanceCm`) | Topic 3, 7 |

> **Gặp cảm biến mới mà không rõ loại?** Nối SIG của nó vào **A0**, nạp "mẫu đọc Analog" ở trên rồi `Start Simulation`, kéo thanh trượt của cảm biến và nhìn số trên **Serial Monitor**:
> - Số nhảy mượt 0–1023 → là **Analog**, giữ nguyên `analogRead`.
> - Số chỉ nhảy giữa 0 và 1023 (hai mức) → thực ra là **Digital**, chuyển sang `digitalRead` ở một chân số.

---

## Làm ý tưởng poster giới thiệu sản phẩm (Task 1)

Poster là sản phẩm **bắt buộc** nộp cùng mạch. Theo thể lệ: **khổ A3 dọc, xuất PDF hoặc PNG**, tên file `[Số hiệu đội]_[Tên đội]_Poster`, làm trên **Laptop 2** (không đăng nhập TinkerCAD). Vì có 2 laptop → **1 bạn làm mạch, 1 bạn làm poster song song** ngay từ phút đầu, đừng để cuối giờ mới làm.

### Dựng canvas A3 dọc

Dùng công cụ thiết kế canvas quen thuộc (Canva, Google Slides, PowerPoint...). Đặt đúng khổ:

- **Canva:** `Create a design → Custom size → 29.7 × 42 cm` (hoặc gõ A3, chọn hướng **Portrait/Dọc**).
- **Google Slides / PowerPoint:** `File → Page setup / Thiết lập trang → Custom`, nhập **29.7 cm (rộng) × 42 cm (cao)**.
- Xuất cuối: **Download → PDF** (nét chữ sắc) hoặc **PNG** (độ phân giải cao).

### Bố cục gợi ý (đọc được từ xa, ít chữ nhiều hình)

```
┌─────────────────────────────────────┐
│  TÊN SẢN PHẨM (chữ lớn nhất)         │  ← 1 dòng tagline ngắn
│  Số hiệu đội · Tên đội               │
├──────────────────┬──────────────────┤
│  VẤN ĐỀ / BỐI    │  GIẢI PHÁP        │
│  CẢNH (1 hình +  │  (ý tưởng của     │
│  2–3 dòng)       │  đội, 2–3 dòng)   │
├──────────────────┴──────────────────┤
│  CÁCH HOẠT ĐỘNG  (sơ đồ khối)        │
│   Cảm biến → Arduino → Cơ cấu/Báo    │
│  + ẢNH MẠCH chụp từ TinkerCAD        │
├──────────────────┬──────────────────┤
│  TÍNH NĂNG NỔI   │  ỨNG DỤNG THỰC    │
│  BẬT (gạch đầu   │  TẾ (1 hình minh  │
│  dòng)           │  họa)             │
└──────────────────┴──────────────────┘
```

### 6 khối nội dung nên có

1. **Tên sản phẩm + đội:** tên gợi đúng chức năng, kèm số hiệu + tên đội (khớp với cú pháp đặt tên thiết kế TinkerCAD).
2. **Vấn đề / bối cảnh:** tóm tắt đề bài BTC đưa, 2–3 dòng — cho thấy đội **hiểu đề**.
3. **Giải pháp / ý tưởng:** sản phẩm giải quyết vấn đề ra sao (điểm ăn ý tưởng).
4. **Cách hoạt động:** **sơ đồ khối** đơn giản `Cảm biến → Arduino → Cơ cấu chấp hành / Báo động` + nêu dùng cảm biến gì, xử lý thế nào.
5. **Tính năng nổi bật:** gạch đầu dòng các điểm mạnh (ví dụ: 3 mức cảnh báo, tự mở van, chỉnh ngưỡng bằng biến trở...).
6. **Ứng dụng thực tế:** hình minh họa đặt sản phẩm vào bối cảnh chủ đề (rừng, trạm quan trắc...).

### Lấy ảnh mạch từ TinkerCAD đưa vào poster

- Trong dự án Circuits, nhấn **Send To** (góc trên bên phải) để **xuất ảnh sơ đồ mạch**; hoặc chụp màn hình vùng Canvas.
- Có thể xuất thêm **sơ đồ nguyên lý (Schematic)** cho đẹp và chuyên nghiệp hơn ảnh lắp ráp.
- Đưa ảnh vào poster ở khối "Cách hoạt động", chú thích ngắn các chân/cảm biến chính.

### Mẹo thiết kế nhanh (hợp chủ đề "Thanh Hỏa")

- **Màu:** tông cam/đỏ (lửa) + xanh lá/xanh dương (sinh thái, phục hồi) → bắt chủ đề ngay từ cái nhìn đầu.
- **Chữ:** tiêu đề ≥ 60pt, nội dung ≥ 24pt; mỗi khối tối đa ~3 dòng. Ưu tiên **icon + sơ đồ** thay cho đoạn văn.
- **Tagline mẫu:** "Phát hiện cháy sớm — Giữ rừng xanh", "Tưới đúng lúc — Rừng hồi sinh".
- Dùng icon miễn phí có sẵn trong công cụ; **không chép logo/ảnh có bản quyền** và **không ghi tên/logo giải** lên poster — tập trung vào sản phẩm.

### Checklist trước khi nộp poster

- [ ] Khổ **A3 dọc**, xuất **PDF hoặc PNG**.
- [ ] Tên file đúng: `[Số hiệu đội]_[Tên đội]_Poster`.
- [ ] Có đủ 6 khối, **có ảnh mạch** từ TinkerCAD.
- [ ] Chữ đọc được khi thu nhỏ còn 30% (test đọc từ xa).
- [ ] Tên sản phẩm trên poster **khớp** với tên thiết kế đã lưu trên TinkerCAD.

---

## Ghi chú cho HLV

- Dạy theo thứ tự 6 kỹ năng (Blink → 3 LED → nút nhấn → PIR → siêu âm → Analog). Mỗi topic ở trên chỉ là **ghép các kỹ năng đó lại**.
- Khi thi: làm **phần bắt buộc chạy được trước**, có dư giờ mới làm phần mở rộng. Mạch không chạy `Start Simulation` thì mất điểm nhóm lập trình (nhóm C).
- Luôn in giá trị cảm biến ra **Serial Monitor** để dò ngưỡng — đây là kỹ năng quan trọng nhất khi gặp đề lạ.
