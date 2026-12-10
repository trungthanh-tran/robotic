# Tài liệu đội Robot

Đọc theo thứ tự này:

| Tài liệu | Dành cho | Nội dung |
|---|---|---|
| [driver-guide.md](driver-guide.md) | Người lái, cả đội | Tay cầm PS2, quy trình một trận, cách ghi điểm nhanh và tránh lỗi mất điểm |
| [strategy.md](strategy.md) | Cả đội | Điểm mỗi giây của từng việc, chia vai 4 robot, mốc thời gian, xử lý sự cố trong trận, bài tập |
| [quick-config.md](quick-config.md) | Người lái, người chỉnh code | Chọn profile trước trận, chỉnh `config.h`, hiệu chỉnh cảm biến màu |
| [layout.md](layout.md) | Người làm cơ khí | Vị trí từng linh kiện trên robot, góp ý thiết kế |
| [edge-cases.md](edge-cases.md) | Cả đội | Các tình huống đặc biệt trong trận và robot xử lý ra sao |
| [error-handling.md](error-handling.md) | Người chỉnh code, người sửa robot | Lỗi phần cứng/phần mềm, cách robot tự xử lý, cách đội xử lý |
| [sensors.md](sensors.md) | Cả đội, người làm cơ khí | Mọi cảm biến: robot làm gì với từng cái, nên lắp cái nào trước (số đo từ trình mô phỏng), 3 cảm biến đề xuất, đi dây, thử trong trình mô phỏng |
| [build-deploy-test.md](build-deploy-test.md) | Người nạp code, cả đội | Từng bước: build và test trên máy, nạp code lên Mega/ThingBot, kiểm tra sau khi nạp, chạy thử trong trình mô phỏng |
| [../firmware/README.md](../firmware/README.md) | Người nạp code | Cài thư viện, đi dây, nạp code, chạy test, chuyển sang ThingBot |
| [../robot-features.md](../robot-features.md) | Cả đội | Tóm tắt luật, chọn linh kiện, danh sách tính năng (tiếng Anh) |

Trình mô phỏng: mở `sim/index.html` bằng trình duyệt (chạy trên máy, không cần mạng trừ font chữ). Cách dùng: [build-deploy-test.md](build-deploy-test.md#6-chạy-thử-trong-trình-mô-phỏng-bằng-tay).

Quy ước: tên cài đặt (`ARM_PLANT`, `HOPPER_CAP`…) và tên trong code giữ nguyên tiếng Anh, giống `config.h`.

**Luật thi đấu chính thức luôn đúng hơn tài liệu này.** Mã luật (R01, P09, G12…) là mã trong luật chính thức.
