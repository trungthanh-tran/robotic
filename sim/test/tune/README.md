# Dò số cho chế độ Tự chơi (chạy trận trong Node, không cần trình duyệt)

Thư mục này chạy trang mô phỏng (`sim/index.html`) bằng Node thuần, không mở Edge, để chơi hàng trăm trận Tự chơi và tìm bộ số kế hoạch tốt nhất cho autopilot (`AUTO_TUNE` trong `sim/simulator.html`).

| File | Việc |
|---|---|
| `headless.js` | Nạp trang trong Node với DOM giả: phần tử giữ giá trị được ghi vào, canvas không vẽ, không có vòng khung hình, `Math.random` có seed như trình chạy e2e (cùng seed = cùng cách xếp bóng), nút bấm qua tay cầm giả. |
| `match.js` | Một trận Tự chơi: chọn profile bằng quick config, chờ 10 s dọn sân, rồi autopilot lái cả 3:00. Trả về điểm. `node sim/test/tune/match.js 11 1` = seed 11, P1. |
| `tune.js` | Dò các số kế hoạch qua nhiều trận, chạy song song. `--plan rate`: dò số của kế hoạch điểm/giây và so với kế hoạch mặc định. |
| `timelog.js` | Nhật ký thời gian: 3:00 của Tự chơi đi vào việc gì (gom, nhả, cắm cờ, leo, treo chờ), trung bình qua nhiều cách xếp bóng. |
| `smoke.js` | Kiểm tra nhanh (~10 s), nằm trong `run_all.sh`: trang chạy được trong Node, bóng trên bậc trang trí tính đúng luật V4, một trận P2 có điểm và leo được, nhật ký thời gian phủ đủ 3:00, kế hoạch điểm/giây chơi hết trận, cùng seed cho cùng kết quả. |

Một trận mất khoảng 3 s (Edge: 13–40 s). Trên máy 20 nhân, 1000 trận mất khoảng 3 phút.

## Chạy

```sh
node sim/test/tune/tune.js                                # P1, 16 cách xếp bóng, 24 bộ số, kiểm tra trên 16 cách xếp mới
node sim/test/tune/tune.js --profile 2 --seeds 24 --budget 40 --check 24
node sim/test/tune/tune.js --profile 1 --eval climbAt=150,load=8   # chỉ chấm một bộ số so với mặc định
```

`--jobs N`: số trận chạy cùng lúc (mặc định: số nhân CPU − 1).

```sh
node sim/test/tune/timelog.js --profile 1 --seeds 12              # 3:00 của P1 đi vào đâu
node sim/test/tune/timelog.js --profile 2 --plan rate             # kế hoạch điểm/giây
node sim/test/tune/tune.js --plan rate --profile 2 --seeds 24 --budget 24 --check 24
```

## Nhật ký thời gian (`timelog.js`)

Mỗi trận Tự chơi ghi một đoạn cho mỗi việc (`__sim.autoLog()`; cuối trận trang ghi một dòng `auto time: ...` vào log): `collect` (đi gom bóng), `fire` (tới Fire Zone, nhả R2, lùi ra), `purge` (xả bóng sai màu bằng L2), `mountain` (tới núi, giữ R3), `flag`, `climb` (tới thanh leo, móc, START), `lift` (từ START tới khi treo ở vùng Nước), `hang` (treo chờ hết giờ). Mỗi đoạn có: số giây, điểm sân tăng/giảm, số bóng vào phễu, số bóng cam / xanh thêm vào Fire Zone.

Kết quả (12 cách xếp, 2026-12-15, kế hoạch mặc định):

| | P1 (gom cam, lọc màu) | P2 (gom mọi màu) |
|---|---|---|
| Gom bóng | 118 s (66 %), 2,2 s mỗi bóng | 47 s (26 %), 0,6 s mỗi bóng |
| Nhả bóng | 40 s, 5 chuyến | 100 s, 14 chuyến (núi + Fire Zone) |
| Treo chờ cuối trận | 12–17 s | 13–26 s |
| Leo (tới thanh + START → vùng Nước) | ≈ 5 + 4,4 s | ≈ 7 + 4,4 s |

Phát hiện: khi gom bóng cam ở P1, robot đẩy trung bình **49 bóng xanh vào Fire Zone mỗi trận (−147 điểm)** (bóng sai màu bị nhổ ra phía trước rồi bị thân robot đẩy tiếp, bóng bị đẩy lăn ≈ 0,5 m), nhưng cũng đẩy cả bóng cam vào (+). Điểm của Tự chơi vì vậy phụ thuộc nhiều vào việc đẩy bóng ngẫu nhiên trong đống bóng.

## Kế hoạch điểm/giây (`plan: 'rate'`)

Trước mỗi quả bóng, kế hoạch tính lại: quả nào cho nhiều điểm nhất mỗi giây (trừ 3 điểm cho mỗi bóng xanh sẽ bị đẩy vào Fire Zone), gom thêm hay đi nhả (quy tắc "giá trị biên": gom thêm khi điểm/giây của quả tiếp theo ≥ điểm/giây của cả chuyến tính cả lúc nhả), khi nào cắm cờ, và giờ đi leo tính ngược từ 3:00 (thời gian tới thanh + 4,5 s leo + `margin`). Thời gian ước lượng theo số đo ở nhật ký thời gian.

**Kết quả: không tốt hơn kế hoạch số cố định**, nên mặc định vẫn là `plan: 'fixed'`. Trên 24 cách xếp mới: P1 −28 ± 14 điểm mỗi trận (kém hơn), P2 −4 ± 38 (không khác rõ). Lý do: điểm phụ thuộc chủ yếu vào vật lý đẩy bóng và lượng bóng cam ít, không phải vào thứ tự quyết định; phạt "đẩy bóng vào Fire Zone" (`pushK`) làm robot bỏ gần hết bóng trong đống và còn kém hơn. Bật để thử: `__sim.autoTune({ plan: 'rate' })` hoặc `--plan rate`.

## Tiếp cận đẩy ra xa (`away: 1`)

Với quả bóng cách Fire Zone dưới 650 mm mà đường thẳng tới nó hướng vào Fire Zone (trong 60°), robot (mecanum) đi ngang/lùi tới một điểm phía Fire Zone của quả bóng, quay mặt **ra xa** Fire Zone, rồi tiến qua quả bóng: bóng sai màu bị nhổ ra phía trước và bóng bị thân robot đẩy đi ra xa Fire Zone. Dùng được với cả hai kế hoạch.

**Kết quả: không tốt hơn, nên tắt theo mặc định.** Trên 24 cách xếp mới: P1 −12 ± 14 điểm mỗi trận (không khác rõ), P2 −49 ± 20 (kém hơn). Nhật ký thời gian (24 cách xếp): P1 đẩy ít bóng xanh vào Fire Zone hơn (58 → 51 mỗi trận) nhưng cũng ít bóng cam hơn (12 → 7), và đi vòng tốn thời gian; P2 vốn ít đẩy bóng xanh vào (9 mỗi trận) nên chỉ mất thời gian. Phần lớn bóng xanh vào Fire Zone theo đường khác (bóng nhổ ra, đẩy dây chuyền trong đống bóng), không phải lúc tiếp cận gần Fire Zone. Bật để thử: `__sim.autoTune({ away: 1 })`, hoặc `--eval away=1`.

## Các số được dò

| Số | Ý nghĩa | Khoảng dò |
|---|---|---|
| `climbAt` | Giây thứ mấy trong 3:00 thì đi tới thanh leo | 110–165 |
| `unloadS` | Số giây chừa trước `climbAt` để nhả bóng còn trong phễu | 5–25 |
| `roundS` | Một lượt gom dài nhất (giây) | 15–70 |
| `load` | Số bóng mỗi chuyến | 4–12 |
| `flag` | 1: cắm cờ khi hết bóng để gom, 0: không cắm | 0 / 1 |
| `away` | 1: tiếp cận đẩy ra xa Fire Zone (xem dưới) | 0 / 1 |
| `purgeFirst` | 1: (gom mọi màu) xả bóng cam vào Fire Zone bằng L2 **trước**, rồi mới ra núi nhả bóng xanh; 0: núi trước, Fire Zone sau | 0 / 1 |

## Cách dò, và cách đọc kết quả

- **Cùng cách xếp bóng cho mọi bộ số.** Mỗi bộ số chơi cùng các seed 1..N và được so với bộ mặc định **trên từng cách xếp** (so cặp). Riêng một trận dao động ±50 điểm chỉ vì cách xếp bóng; hiệu số trên cùng cách xếp dao động ít hơn nhiều.
- **Nửa đầu ngân sách:** bộ số ngẫu nhiên trong khoảng dò. **Nửa sau:** thay đổi nhỏ quanh bộ tốt nhất (mỗi số dịch khoảng 15 % khoảng dò).
- **Kiểm tra trên cách xếp mới** (seed 1001..): bộ tốt nhất được chơi lại trên những cách xếp nó chưa gặp, so với mặc định. Bộ số chỉ "hợp" với các cách xếp lúc dò sẽ lộ ra ở đây. Chỉ tin kết quả có dòng `-> better (more than 2 standard errors)`.
- **Điểm một trận** = điểm sân × hệ số leo (không chặn ở 0). Điểm sân lúc bắt đầu giống nhau với mọi bộ số trên cùng cách xếp, nên hiệu số là phần của robot.

## Dò lại trên sân đo từ mô hình 3D (2026-12-15)

Cùng cách dò (24 cách xếp, 40 bộ số, kiểm tra trên 24 cách xếp mới):
- **P1:** không có bộ nào tốt hơn trên cách xếp mới (bộ tốt nhất lúc dò: −30 ± 14 khi kiểm tra), giữ số cũ.
- **P2:** `roundS` 20 → 34, `climbAt` 160 → 165: +38 ± 9 điểm mỗi trận trên 24 cách xếp mới (48 cách xếp: +33 ± 8). Phần lớn nhờ đi leo muộn hơn: chỉ đổi `roundS` 34, giữ `climbAt` 160 thì +14 ± 8. Ở 165 s, P2 cần ≈ 7 s tới thanh và móc, ≈ 5 s lên vùng Nước: còn ≈ 3 s dư. Robot thật cần đo thời gian leo trước khi dùng mốc này.
- **P1, kế hoạch điểm/giây** (`--plan rate`, 24 cách xếp, 40 bộ số): bộ tốt nhất lúc dò (`margin` 9,5, `spitK` 0,61, `pushK` 0, `flag` 1, `away` 1) hơn +18 ± 14 nhưng trên 24 cách xếp mới chỉ 126,8 so với 133,5 của kế hoạch số cố định: −6,7 ± 12,3, không khác rõ. P1 giữ `plan: 'fixed'`.

## Giới hạn

- Node và Edge chạy cùng mã nhưng là hai bản V8 khác nhau: vài giây đầu giống hệt, sau đó lệch vài mm (sai số dấu phẩy động) và vật lý bóng khuếch đại lên. Một seed vì vậy cho điểm khác nhau giữa `match.js` và `node sim/test/e2e/run.js auto`; trung bình trên nhiều cách xếp thì tương đương.
- Đây là dò số cho **autopilot của trang mô phỏng**, không phải chương trình robot. Kết quả dùng để rút ra kế hoạch cho người lái (bao nhiêu bóng mỗi chuyến, khi nào đi leo), ghi vào `docs/strategy.md` sau khi thử trên sân thật.
- Vật lý bóng của trang (bóng đẩy nhau, tốc độ nhổ bóng) là ước lượng: số tốt trong mô phỏng cần được xác nhận trên robot.

## Dò lại với đường nâng bóng (2026-12-16)

Đường nâng làm mỗi lần nhả bóng sai màu lâu hơn (0,3 s → 1,35 s): điểm Tự chơi giảm ≈ 51 điểm mỗi trận ở cả P1 và P2 so với không có đường nâng (12 cách xếp). Dò lại cùng cách trên (24 cách xếp, 40 bộ số, kiểm tra trên 24 cách xếp mới), có thêm `purgeFirst`:
- **P1:** bộ tốt nhất (`climbAt` 148, `roundS` 70, `load` 9, `away` 1) +0,2 ± 11 trên cách xếp mới: không khác rõ, giữ số cũ.
- **P2:** bộ tốt nhất −44 ± 22 trên cách xếp mới: kém hơn, giữ số cũ.

**Xả bóng sai màu trước khi nhả bóng đúng (`purgeFirst`)?** Không nên, với P2 (gom mọi màu): chỉ bật `purgeFirst` thì −36 ± 21 điểm mỗi trận trên 24 cách xếp lúc dò và −58 ± 21 trên 16 cách xếp mới. Lý do: Fire Zone ở hai góc trên, núi ở giữa sân, nên đi Fire Zone trước rồi mới ra núi thêm một quãng đường mỗi chuyến. Bóng cam vào Fire Zone được +5 dù xả trước hay sau. Còn cái giá của bóng cam trong phễu lúc nhả ở núi nhỏ: cảm biến đọc nó rồi kéo về phễu trong `KEEP_MS` 0,25 s; đường nâng không làm chậm bước này vì cảm biến ở cổ trên. Gần cuối trận, bóng xanh (10–15 điểm ở núi) đáng giữ thời gian hơn bóng cam (5 điểm). Với P1 (gom cam, lọc màu ở miệng hút) phễu gần như chỉ có bóng cam, nên không có gì để xả. Thử: `--eval purgeFirst=1`.

