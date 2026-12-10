# Dò số cho chế độ Tự chơi (chạy trận trong Node, không cần trình duyệt)

Thư mục này chạy trang mô phỏng (`sim/index.html`) bằng Node thuần, không mở Edge, để chơi hàng trăm trận Tự chơi và tìm bộ số kế hoạch tốt nhất cho autopilot (`AUTO_TUNE` trong `sim/simulator.html`).

| File | Việc |
|---|---|
| `headless.js` | Nạp trang trong Node với DOM giả: phần tử giữ giá trị được ghi vào, canvas không vẽ, không có vòng khung hình, `Math.random` có seed như trình chạy e2e (cùng seed = cùng cách xếp bóng), nút bấm qua tay cầm giả. |
| `match.js` | Một trận Tự chơi: chọn profile bằng quick config, chờ 10 s dọn sân, rồi autopilot lái cả 3:00. Trả về điểm. `node sim/test/tune/match.js 11 1` = seed 11, P1. |
| `tune.js` | Dò các số kế hoạch qua nhiều trận, chạy song song. |
| `smoke.js` | Kiểm tra nhanh (~5 s), nằm trong `run_all.sh`: trang chạy được trong Node, một trận P2 có điểm và leo được, cùng seed cho cùng kết quả. |

Một trận mất khoảng 3 s (Edge: 13–40 s). Trên máy 20 nhân, 1000 trận mất khoảng 3 phút.

## Chạy

```sh
node sim/test/tune/tune.js                                # P1, 16 cách xếp bóng, 24 bộ số, kiểm tra trên 16 cách xếp mới
node sim/test/tune/tune.js --profile 2 --seeds 24 --budget 40 --check 24
node sim/test/tune/tune.js --profile 1 --eval climbAt=150,load=8   # chỉ chấm một bộ số so với mặc định
```

`--jobs N`: số trận chạy cùng lúc (mặc định: số nhân CPU − 1).

## Các số được dò

| Số | Ý nghĩa | Khoảng dò |
|---|---|---|
| `climbAt` | Giây thứ mấy trong 3:00 thì đi tới thanh leo | 110–165 |
| `unloadS` | Số giây chừa trước `climbAt` để nhả bóng còn trong phễu | 5–25 |
| `roundS` | Một lượt gom dài nhất (giây) | 15–70 |
| `load` | Số bóng mỗi chuyến | 4–12 |
| `flag` | 1: cắm cờ khi hết bóng để gom, 0: không cắm | 0 / 1 |

## Cách dò, và cách đọc kết quả

- **Cùng cách xếp bóng cho mọi bộ số.** Mỗi bộ số chơi cùng các seed 1..N và được so với bộ mặc định **trên từng cách xếp** (so cặp). Riêng một trận dao động ±50 điểm chỉ vì cách xếp bóng; hiệu số trên cùng cách xếp dao động ít hơn nhiều.
- **Nửa đầu ngân sách:** bộ số ngẫu nhiên trong khoảng dò. **Nửa sau:** thay đổi nhỏ quanh bộ tốt nhất (mỗi số dịch khoảng 15 % khoảng dò).
- **Kiểm tra trên cách xếp mới** (seed 1001..): bộ tốt nhất được chơi lại trên những cách xếp nó chưa gặp, so với mặc định. Bộ số chỉ "hợp" với các cách xếp lúc dò sẽ lộ ra ở đây. Chỉ tin kết quả có dòng `-> better (more than 2 standard errors)`.
- **Điểm một trận** = điểm sân × hệ số leo (không chặn ở 0). Điểm sân lúc bắt đầu giống nhau với mọi bộ số trên cùng cách xếp, nên hiệu số là phần của robot.

## Giới hạn

- Node và Edge chạy cùng mã nhưng là hai bản V8 khác nhau: vài giây đầu giống hệt, sau đó lệch vài mm (sai số dấu phẩy động) và vật lý bóng khuếch đại lên. Một seed vì vậy cho điểm khác nhau giữa `match.js` và `node sim/test/e2e/run.js auto`; trung bình trên nhiều cách xếp thì tương đương.
- Đây là dò số cho **autopilot của trang mô phỏng**, không phải chương trình robot. Kết quả dùng để rút ra kế hoạch cho người lái (bao nhiêu bóng mỗi chuyến, khi nào đi leo), ghi vào `docs/strategy.md` sau khi thử trên sân thật.
- Vật lý bóng của trang (bóng đẩy nhau, tốc độ nhổ bóng) là ước lượng: số tốt trong mô phỏng cần được xác nhận trên robot.
