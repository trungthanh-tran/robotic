# Bài giảng mẫu — Buổi 1: Nhập môn TinkerCAD & Arduino (Task 1)

Giáo án mẫu cho buổi tập huấn đầu tiên, dạy đội học sinh THCS **từ số 0**. Lời giải các topic luyện tập ở [training-tinkercad-solutions.md](training-tinkercad-solutions.md).

## Thông tin buổi

- **Mục tiêu đầu ra:** mỗi học sinh tự đăng nhập TinkerCAD, hiểu breadboard + Arduino, **tự tay làm xong Blink và đèn giao thông 3 LED**, nắm quy trình 60 phút của Task 1.
- **Đối tượng:** học sinh THCS mới bắt đầu (người mới kèm người mới).
- **Thời lượng:** ~2h30 (khung 8h30–11h00).
- **Chuẩn bị:** mỗi em 1 máy có trình duyệt; HLV phát **mã lớp (Class code)** TinkerCAD; máy chiếu; bảng.

## Khung giờ

| Thời gian | Nội dung | Cách làm |
|---|---|---|
| 8h30–8h45 (15′) | Giới thiệu giải & Task 1 | Nói luật Task 1 trong 5 câu + cho xem 1 sản phẩm mẫu chạy |
| 8h45–9h00 (15′) | Lập tài khoản & giao diện | Đăng nhập bằng mã lớp → `+ Create → Circuits` |
| 9h00–9h20 (20′) | Phần cứng cơ bản | Breadboard + Arduino Uno (vẽ bảng) |
| 9h20–9h45 (25′) | **Demo 1: Blink** | Làm mẫu cùng cả lớp |
| 9h45–9h55 (10′) | Nghỉ | |
| 9h55–10h25 (30′) | **Demo 2: Đèn giao thông 3 LED** | |
| 10h25–10h50 (25′) | **Demo 3: Nút nhấn điều khiển LED** | |
| 10h50–11h00 (10′) | Chốt & giao bài | Nhắc quy định đặt tên + poster |

---

# Demo kịch bản bài giảng

Ký hiệu: **[NÓI]** = lời dẫn cho HLV; **[LÀM]** = thao tác chiếu màn hình; **[HỎI]** = câu hỏi tương tác; **[HS LÀM]** = học sinh tự làm.

## Phần mở đầu (8h30–8h45)

**[NÓI]** "Hôm nay chúng ta học cách làm mạch điện thông minh trên máy tính — không cần linh kiện thật. Ở Task 1 cuộc thi, các em sẽ nhận **một đề thực tế**, có **10 phút đọc đề** (chỉ bàn, chưa chạm máy), rồi **60 phút** để: nghĩ giải pháp → lắp mạch Arduino → lập trình kéo thả khối → làm poster. Mạch **phải bấm Start Simulation chạy được** mới có điểm."

**[LÀM]** Mở sẵn 1 sản phẩm mẫu (ví dụ đèn giao thông hoặc cảnh báo cháy), bấm **Start Simulation** cho cả lớp thấy nó chạy. "Cuối buổi hôm nay, em nào cũng tự làm được cái đầu tiên."

## Đăng nhập & giao diện (8h45–9h00)

**[LÀM]** Chiếu màn hình, vừa làm vừa đọc to:
1. Mở `tinkercad.com` → **Log In** → *Students with class code* → nhập **mã lớp** → chọn tên mình.
2. Nhấn **+ Create → Circuits**.

**[NÓI]** Chỉ 6 vùng cần nhớ: ① tên dự án (góc trái), ② thanh công cụ, ③ nút **Code**, ④ nút **Start Simulation**, ⑤ vùng làm việc Canvas (giữa), ⑥ **thư viện linh kiện** (cột phải — có ô Search).

**[HS LÀM]** Mỗi em tự đăng nhập và tạo một Circuits mới. HLV đi vòng hỗ trợ.

## Phần cứng cơ bản (9h00–9h20)

**[LÀM]** Vẽ nhanh trên bảng:
- **Breadboard:** mỗi **cột 5 lỗ dọc thông nhau**; 2 **đường nguồn** chạy ngang (+ đỏ, − xanh/đen); **rãnh giữa** ngăn đôi.
- **Arduino Uno:** chân **Digital 0–13** (bật/tắt), 6 chân có dấu **`~` (PWM)**: 3, 5, 6, 9, 10, 11; chân **Analog A0–A5** (đọc 0–1023); chân **5V** và **GND**.

**[HỎI]** "Muốn bật/tắt một đèn thì dùng nhóm chân nào?" → Digital. "Muốn đọc độ sáng/độ ẩm (giá trị thay đổi dần)?" → Analog.

---

## Demo 1 — Blink: đèn LED nhấp nháy (9h20–9h45)

**[NÓI]** "Bài đầu tiên của mọi người học Arduino: làm 1 đèn LED tự nháy. Qua bài này ta học 2 thứ: xuất tín hiệu ra chân Digital, và lệnh chờ (wait)."

**[LÀM] Lắp mạch** (vừa làm vừa giải thích):
1. Kéo **Arduino Uno R3** từ thư viện ra Canvas.
2. Kéo **1 LED** và **1 điện trở (Resistor)** ra cạnh đó. Nhấp điện trở, đặt **220 Ω**.
3. Nối dây:
   - **Chân 13** của Arduino → một đầu **điện trở**.
   - Đầu kia điện trở → **chân dài (Anode +)** của LED.
   - **Chân ngắn (Cathode −)** của LED → **GND** của Arduino.

**[NÓI]** 2 quy tắc vàng: **LED luôn có điện trở** (không thì cháy LED), và **cắm đúng chiều** (chân dài về phía tín hiệu, chân ngắn về GND).

**[LÀM] Lập trình** — nhấn **Code**, dùng khối **Blocks**:
```
[on] khi bắt đầu
  lặp lại mãi:
    set pin 13 to HIGH
    wait 1 second
    set pin 13 to LOW
    wait 1 second
```
Chuyển sang **Blocks + Text** cho HS thấy mã C++ tương ứng:
```cpp
void setup() {
  pinMode(13, OUTPUT);
}

void loop() {
  digitalWrite(13, HIGH);   // turn LED on
  delay(1000);              // wait 1 second
  digitalWrite(13, LOW);    // turn LED off
  delay(1000);
}
```

**[LÀM]** Bấm **Start Simulation** → LED nháy. "Đổi `wait` thành 0.2 giây xem sao."

**[HS LÀM]** Cả lớp tự lắp + lập trình lại. Mục tiêu: LED nháy được.

**Lỗi thường gặp (HLV để ý):**
- LED không sáng → cắm **ngược chiều** LED, hoặc **quên GND**, hoặc chưa có điện trở nối đúng.
- Sáng mãi không nháy → thiếu khối **wait** hoặc đặt sai chân.

---

## Demo 2 — Đèn giao thông 3 LED (9h55–10h25)

**[NÓI]** "Giờ làm 3 đèn đỏ–vàng–xanh như ngã tư — đây chính là kiểu đề *kẹt xe nút giao* mà BTC từng cho làm ví dụ."

**[LÀM] Lắp mạch:**
1. Đặt 3 LED (đỏ, vàng, xanh) trên **breadboard**, mỗi LED một điện trở 220 Ω.
2. Anode (qua điện trở): đỏ → **chân 13**, vàng → **chân 12**, xanh → **chân 11**.
3. Cathode cả 3 → **chung đường GND** (−) của breadboard → nối 1 dây về **GND** Arduino.

**[NÓI]** Chỉ cho HS thấy **đi dây nguồn chung trên breadboard** — không cần kéo 3 dây GND riêng.

**[LÀM] Lập trình:**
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

**[HS LÀM]** Làm lại; ai xong sớm thì **đổi thời gian đèn** cho hợp lý (xanh lâu hơn vàng).

---

## Demo 3 — Nút nhấn điều khiển LED (10h25–10h50)

**[NÓI]** "Tới giờ mạch tự chạy. Giờ ta cho **con người điều khiển** — bấm nút thì đèn sáng. Đây là bước quan trọng nhất: đọc tín hiệu vào và dùng **điều kiện If/Else**."

**[LÀM] Lắp mạch:**
1. Kéo **Pushbutton** lên breadboard (cắm qua rãnh giữa).
2. Một bên nút → **5V**. Bên còn lại → **chân 2** của Arduino, đồng thời qua **điện trở 10kΩ** về **GND** (điện trở kéo xuống, chống nhiễu).
3. 1 LED + điện trở 220 Ω: chân **13** → LED → GND.

**[NÓI]** "Điện trở 10kΩ giữ chân 2 ở mức 0 khi **thả** nút; bấm nút mới nối 5V cho chân 2 lên mức 1."

**💡 Hai cách nối nút — nhớ "mạch nào thì code nấy":**

| | Pull-down (dùng trong demo này) | INPUT_PULLUP (gọn hơn) |
|---|---|---|
| Nút nối | **5V**, thêm điện trở 10kΩ về **GND** | nối thẳng **GND**, không cần điện trở ngoài |
| Khai báo | `pinMode(BTN, INPUT)` | `pinMode(BTN, INPUT_PULLUP)` |
| Thả nút | chân 2 = LOW | chân 2 = HIGH (điện trở trong chip kéo lên) |
| Nhấn nút | chân 2 = HIGH → điều kiện `== HIGH` | chân 2 = LOW → điều kiện `== LOW` |

Hai kiểu **tuyệt đối không lẫn nhau**: nút nối GND mà code để `== HIGH` thì logic ngược (đèn luôn sáng lúc chưa nhấn). Với HS mới nên **khuyên dùng INPUT_PULLUP** vì ít dây nhất, không phải cắm điện trở ngoài:
```cpp
void setup() {
  pinMode(13, OUTPUT);
  pinMode(2, INPUT_PULLUP);   // điện trở kéo-lên nằm sẵn trong Arduino
}
void loop() {
  if (digitalRead(2) == LOW)  // nhấn kéo chân 2 xuống GND = LOW
    digitalWrite(13, HIGH);
  else
    digitalWrite(13, LOW);
}
```

**[LÀM] Lập trình:**
```cpp
const int BTN = 2, LED = 13;

void setup() {
  pinMode(BTN, INPUT);
  pinMode(LED, OUTPUT);
}

void loop() {
  if (digitalRead(BTN) == HIGH) {   // button pressed
    digitalWrite(LED, HIGH);
  } else {                          // released
    digitalWrite(LED, LOW);
  }
}
```

**[LÀM]** Start Simulation → **bấm chuột vào nút** trên màn hình → đèn sáng. "Nút nhấn, cảm biến đều bấm/kéo được **khi đang chạy**."

**[HS LÀM]** Làm lại; mở rộng: bấm nút thì **đổi trạng thái** đèn (toggle) — HLV gợi ý.

---

## Xử lý lỗi thường gặp (Troubleshooting cho HLV)

Tổng hợp các lỗi hay gặp nhất khi HS tự lắp, kèm cách dò nhanh. In mục này ra để cạnh máy.

### A. Đèn LED không sáng
1. **Cắm ngược cực LED** — chân dài (anode +) phải về phía điện trở/tín hiệu, chân ngắn (cathode −) về GND. Sửa: chọn LED → phím `R` xoay 180°. *(Rê chuột lên chân sẽ hiện "anode"/"cathode".)*
2. **Thiếu đường GND** — LED phải có đường về GND mới kín mạch.
3. **Nhầm thanh nguồn** — LED(−) cắm vào thanh **+ (đỏ)** thay vì **− (GND)**.
4. **Thanh nguồn trên và dưới KHÔNG tự nối nhau** — GND ở thanh dưới mà LED(−) ở thanh trên → hở. Phải cùng một thanh, hoặc nối thẳng về chân GND Arduino.
5. **Sai cột breadboard** — hai đầu dây tưởng chung cột nhưng lệch một cột → không thông.

### B. Nút nhấn không tác dụng (nhấn không đổi / luôn sáng / luôn tối)
1. **Nút không cưỡi qua rãnh giữa** — nút phải vắt ngang rãnh giữa (2 chân ở nửa trên, 2 chân ở nửa dưới). Nằm hẳn một nửa → 4 chân không tách đúng cực.
2. **Chọn sai 2 chân nút** — 4 chân nút nối đôi sẵn: 2 chân cùng một bên **luôn dính nhau**. Phải dùng **2 chân CHÉO góc** (chỉ nối khi nhấn). Dấu hiệu dùng sai: đèn **luôn sáng** (2 chân đã dính 5V sẵn).
3. **Mạch và code lệch kiểu** — xem bảng "mạch nào code nấy" ở Demo 3. Nút về GND mà code `== HIGH` (hoặc ngược lại) → logic ngược.
4. **Chân 2 bị "lơ lửng" (floating)** — dùng `INPUT` thường mà quên điện trở kéo → đọc lung tung. Cách chắc: dùng `INPUT_PULLUP` + nút về GND.
5. **Quên bấm giữ nút** — trong mô phỏng phải **bấm giữ chuột** lên nút lúc đang chạy mới tính là "nhấn".

### C. Quy tắc breadboard (dán bảng)
- **5 lỗ cùng một cột, cùng một nửa** → nối dọc với nhau.
- **Rãnh giữa** chia breadboard làm 2 nửa (trên `f–j`, dưới `a–e`), **không thông** qua rãnh.
- **2 thanh nguồn** ở mép (+ đỏ / − xanh) chạy **ngang**, tách biệt với vùng lỗ giữa; thanh trên ≠ thanh dưới (trừ khi nối dây).

### D. Mẹo gỡ rối vàng
- **Rối quá thì nối thẳng vào chân Arduino**, bỏ bớt thanh nguồn — ít dây, ít chỗ sai. Arduino có **3 chân GND** (1 cạnh pin 13, 2 ở khối POWER).
- **Test từng phần:** cho đèn sáng trước (chỉ LED), chạy OK rồi mới thêm nút.
- **Chia để trị:** nếu nối thẳng nút vào LED mà bật/tắt được → nút & LED đều tốt, lỗi nằm ở đoạn qua Arduino (sai chân đọc hoặc code lệch kiểu).

---

## Chốt & giao bài (10h50–11h00)

**[NÓI]** Nhắc 3 điều cho ngày thi:
1. Luôn **làm phần bắt buộc chạy được trước**, dư giờ mới mở rộng.
2. Cú pháp đặt tên thiết kế: `[Số hiệu đội]_[Tên đội]_[Tên sản phẩm]`.
3. **Poster A3 dọc** làm song song trên laptop thứ 2.

**Bài tập về nhà:**
- Làm lại 3 bài hôm nay **không nhìn mẫu**, rồi **giải thích lại cho một bạn** (dạy được là đã hiểu).
- Hoàn thành bài **Project 0: Introduction** trong mục *Tutorials → Circuits* của TinkerCAD.

---

## Mẹo điều hành buổi học (cho HLV)

- Ghép cặp **1 em khá kèm 1 em mới**; HLV đi vòng sửa lỗi dây, không giảng lý thuyết quá 15 phút liền.
- Áp dụng **I do → We do → You do**: HLV làm mẫu → làm cùng → học sinh tự làm.
- **Checklist trước khi bấm Start Simulation** (dán lên bảng): ① có GND chung? ② LED có điện trở? ③ đúng cột breadboard? ④ đúng chân trong code? ⑤ nút cưỡi rãnh giữa + dùng 2 chân chéo? ⑥ mạch nút khớp kiểu code (5V↔`INPUT`+`==HIGH`, GND↔`INPUT_PULLUP`+`==LOW`)? ⑦ đã đặt tên đúng cú pháp?
- Buổi 2 mới sang **F3Sim + tay cầm** (Task 2) — buổi 1 dồn hết cho nền tảng Task 1.
- Nối tiếp nền tảng này: [Bài 4 — Cảm biến & dự án cảnh báo cháy rừng](training-sensors-fire-alarm.md) (analogRead, LDR, nhiệt độ, hệ 3 mức đèn + còi + servo).
