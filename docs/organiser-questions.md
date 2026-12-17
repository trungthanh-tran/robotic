Kính gửi Ban tổ chức,

Đội [Tên đội], trường [Tên trường], đang chuẩn bị robot cho cuộc thi theo luật bản V4 (07/11/2026). Có một số điểm luật và thông số sân chúng em chưa tìm thấy, nên xin hỏi để chốt linh kiện và chuẩn bị đúng. Các câu hỏi đã được đánh số để Ban tổ chức trả lời ngắn theo số. Chúng em xin cảm ơn.

## A. Linh kiện được phép lắp

Luật giới hạn số động cơ (4 động cơ TT), servo (5 servo SG90/MG996R), pin (2 × 18650) và tay cầm (PS2), nhưng chưa nói về cảm biến và mạch phụ.

1. **Có được lắp thêm cảm biến và mạch phụ không?** Nếu được, xin cho biết loại nào được phép trong danh sách sau:
   - a. Con quay MPU6050 (giữ hướng robot).
   - b. Cảm biến khoảng cách VL53L0X ở mặt trước: một cái, hoặc hai cái.
   - c. Cảm biến màu TCS34725 ở cổ hút bóng.
   - d. Cảm biến tia hồng ngoại ở miệng phễu (đếm bóng).
   - e. Hai cảm biến dò vạch TCRT5000 dưới gầm.
   - f. Công tắc hành trình: trong móc leo, ở đỉnh cột leo, ở cuối thanh.
   - g. Màn hình OLED nhỏ hiện trạng thái.
   - h. Module mở rộng chân PCF8574 và bộ chia cổng I²C trên ThingBot.
2. **Mạch đo dòng INA219:** để đo dòng, mạch phải mắc nối tiếp trên dây dương của pin (pin → công tắc → INA219 → board). Như vậy có vi phạm yêu cầu "pin nối trực tiếp vào ThingBot" không? Nếu có, mạch chỉ đo điện áp (không cắt dây pin) có được phép không?
3. **Dán vạch lên thanh leo:** đội có được dán một mẩu băng dính màu (khoảng 20 mm) lên thanh leo để robot nhận biết vị trí không? Nếu không, có được dán lên robot rồi gỡ sau trận không?
4. **Nút trên board:** trước khi trận bắt đầu, đội có được bấm nút SW trên ThingBot để chọn chế độ chạy không? Khi trận đã bắt đầu, robot bỏ qua nút này.

## B. Board ThingBot

5. **Thư viện tay cầm:** đội phải dùng bản thư viện PS2X_lib nào, hay được tự chọn?
6. **Nguồn cho động cơ và servo:**
   - a. Driver động cơ chịu được dòng tối đa bao nhiêu?
   - b. Nguồn 5 V cho servo chịu được bao nhiêu ampe? Một servo MG996R bị kẹt kéo khoảng 2,5 A; có thể có hai servo kéo cùng lúc.
   - c. Servo và động cơ TT có chịu được điện áp pin 2S khi sạc đầy (8,4 V) không?
7. **Chân OE của chip PCA9685** có được nối vào một chân điều khiển không? Chúng em cần biết để tắt động cơ an toàn nếu đường truyền I²C bị treo.
8. **Đo pin:** ThingBot có chân nào đọc được điện áp pin không?

## C. Sân thi đấu

Chúng em đã đo sân trên mô hình 3D được dẫn trong luật. Xin xác nhận các điểm sau so với sân thật.

9. **Màu liên minh:** trong mô hình 3D, khu Đỏ và khu Xanh nằm ngược với hình vẽ sân trong luật. Bên nào đúng với sân thi đấu?
10. **Núi:**
    - a. Kích thước thật của từng bậc (độ cao, độ sâu, độ rộng rãnh), nếu khác mô hình 3D.
    - b. Một bóng nằm trên một Slot đã đầy (chưa lọt vào rãnh) có được tính điểm cho Slot đó không?
11. **Vạch trên sàn:**
    - a. Sân có những vạch nào? Vạch màu gì so với màu sàn, và rộng bao nhiêu?
    - b. Mép ô vạch quanh khu núi cách chân núi bao nhiêu mm? Trên mô hình 3D chỉ khoảng 12–30 mm.
    - c. Mặt sàn có bóng (phản chiếu đèn) không?
12. **Thanh leo:** xin xác nhận đường kính thanh (mô hình 3D: khoảng 20 mm), độ cao tâm thanh so với sàn (khoảng 655 mm), và vị trí vạch chia vùng Đất / vùng Nước trên thanh (mô hình: cách kẹp đầu thanh 477 mm).
13. **Tường sân:** cao bao nhiêu (mô hình: khoảng 300 mm)?

## D. Bóng và máy thả bóng

14. **Bóng:** đường kính, khối lượng, chất liệu (nhựa rỗng hay đặc), và có nảy nhiều không?
15. **Máy thả bóng:** trong 10 giây chuẩn bị, bóng được thả ra thế nào? Xin cho biết bóng lăn ra theo hướng nào, nhanh hay chậm, thả một lần hay rải đều.

16. **Kích thước bóng theo màu:** bóng cam và bóng xanh có cùng đường kính không? Nếu khác, xin cho biết đường kính từng loại.

## E. Vòng hackathon (buổi tập huấn ngày 19/12/2026)

Lịch tập huấn có phần mô phỏng mạch trên Tinkercad với Arduino Uno và phần mềm mô phỏng robot của Ban tổ chức.

17. **Hình thức vòng hackathon:** đội nộp gì và chấm thế nào?
    - a. Chỉ làm trên phần mềm mô phỏng (mạch trên Tinkercad, robot trên phần mềm mô phỏng)?
    - b. Hay phải chạy robot thật trên sân?
18. **Board:** vòng hackathon bắt buộc dùng Arduino Uno không? Đội có được dùng Arduino Mega hoặc ThingBot không? Vòng sau dùng board nào?
19. **Luật và sân:** vòng hackathon dùng luật bản V4 và sân như mô hình 3D không, hay có sân, nhiệm vụ riêng?
20. **Phần mềm mô phỏng của Ban tổ chức:**
    - a. Robot trong phần mềm được lập trình bằng gì (khối lệnh, C++ Arduino, Python)?
    - b. Đội có được tự đặt hình dạng và kích thước robot trong phần mềm không?
    - c. Có bản cài đặt hoặc tài liệu để tập trước buổi tập huấn không?
21. **Hình dạng đáy robot:** luật chỉ giới hạn kích thước 300 × 300 × 850 mm lúc xuất phát. Đội làm đáy vát góc hoặc tròn (vẫn nằm gọn trong 300 × 300 mm) có được không?

Kính mong Ban tổ chức phản hồi. Nếu có câu đã được trả lời ở tài liệu khác, xin chỉ giúp chúng em tài liệu đó.

Trân trọng,
[Tên người liên hệ], đội [Tên đội]
[Số điện thoại / email liên hệ]
