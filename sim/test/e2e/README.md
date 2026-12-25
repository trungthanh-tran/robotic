# Chạy thử cả trận trong trình mô phỏng thật (e2e)

Các script ở đây lái robot qua **trọn một trận 3:00** trong chính trang `sim/index.html`
(trình duyệt Edge chạy ẩn, không mở cửa sổ), rồi kiểm tra những điều mà test đơn vị
không thấy được: robot có dừng ở 3:00 không, số bóng robot đếm có khớp phễu thật không,
màn hình trạng thái có khớp không, log có nói ngược với việc robot làm không, có lỗi
JavaScript không.

Không nằm trong `firmware/test/run_all.sh` (cần trình duyệt). Chạy tay trước khi gộp
một thay đổi lớn về hành vi trận đấu.

## Cách chạy

Cần Node.js và Microsoft Edge (hoặc Chrome). Từ thư mục gốc của repo:

```sh
node sim/test/e2e/run.js                  # mọi kịch bản
node sim/test/e2e/run.js fire sower       # chỉ vài kịch bản
E2E_VERBOSE=1 node sim/test/e2e/run.js    # in cả các mục đạt và ghi chú (điểm, số đếm, log tự leo...)
E2E_VERBOSE=2 node sim/test/e2e/run.js    # thêm toàn bộ log của robot
E2E_SEED=42 node sim/test/e2e/run.js      # bố trí bóng khác (mỗi kịch bản có seed riêng)
EDGE="C:/duong/dan/chrome.exe" node sim/test/e2e/run.js   # trình duyệt khác
```

Script tự chạy `node sim/build.js` trước, chép trang vào một thư mục tạm riêng (in ra ở
cuối, kèm file JSON chi tiết từng trận) và không sửa gì trong repo. Mỗi trận mất khoảng
20–40 giây. Cuối cùng in `all scenarios passed` hoặc danh sách mục hỏng.

## Các kịch bản (`scenarios.js`)

Robot mặc định có 4 bánh thường. Các kịch bản lái bằng script có đi ngang (`fire`, `sower`, `balanced`, `sensors`, `basecorner`, `basegap`) sửa chương trình sang bánh mecanum (`HAS_MECANUM` true) trước trận. Các kịch bản tự chơi (`auto`, `autogreen`...) chạy robot mặc định.

| Tên | Profile | Nội dung |
|---|---|---|
| `fire` | P1 fire runner | Gom cam 3 chuyến, nhả ở Fire Zone trái; **rút tay cầm** 1.5 s khi đang chạy; cắm cờ núi trái trên; tự leo vào vùng Nước |
| `sower` | P2 mountain sower | Gom hết; R3 + ↓ (nhả theo bậc) để có mầm xanh ở cả 3 Slot rồi cắm cờ (40 điểm); L2 xả cam vào Fire Zone; **sụt áp** khi đang chở bóng; nhả ở núi thứ hai; tự leo |
| `balanced` | P0 balanced | Gom cam bên phải, START nhả hết, R2 các chuyến sau; cắm cờ núi phải trên; **rút tay cầm khi đang tự leo** (tự leo bị huỷ, START làm tiếp); **sụt áp khi đang treo** |
| `manual` | P3 rookie, chương trình sửa thành **không có công tắc đỉnh** | Leo tay: giữ ↑ (giới hạn mềm dừng tời), bấm lại ↑ (một nhịp ngắn), giữ → tới công tắc cuối thanh |
| `sensors` | P2, chương trình sửa thành **có 3 cảm biến đề xuất** (`HAS_DISTANCE2`, `HAS_POWER_MONITOR`, `HAS_BAR_MARK`), không công tắc đỉnh | R3 từ hướng lệch 8°: robot tự xoay vuông góc với mặt núi trước mặt (± 3°; núi bo tròn, xoay lệch nên mặt núi không đúng hướng 180°) trước khi nhả, mọi bóng xanh vào Slot 3; giữ ↑ tới đỉnh: tời dừng vì kẹt (đo dòng) trong 0.45 s, không dùng giới hạn thời gian; tự leo dừng ở vạch trên thanh (vùng Nước), trước cuối thanh |
| `auto` | P1 | Bấm nút **Tự chơi**: trang tự lái cả trận (gom cam, nhả R2 ở Fire Zone gần hơn, 2:40 đi tự leo); kiểm tra có điểm, robot nhả ít nhất 15 bóng cam vào Fire Zone (đếm bóng nhả ra, vì lúc gom robot có thể hất bóng ra khỏi vùng), leo vào vùng Nước, tắt sau 3:00 |
| `autogreen` | P2 | **Tự chơi** với P2: gom hết, xanh nhả bằng R3 ở núi, cam xả L2 ở Fire Zone; không bóng cam nào lên núi; leo vào vùng Nước |
| `partsdrag` | P0 | Kéo thả linh kiện (tab Cài đặt trận) bằng sự kiện chuột thật lên sân 3D (góc Theo robot): thả vào robot là lắp, nạp lại chương trình và linh kiện hiện trên robot 3D; ra sân là tháo và linh kiện biến mất; thả lại danh sách thì không đổi; Bật tất cả: đủ 14 linh kiện trên robot 3D, dòng Cài đặt ghi 14/14 |
| `balllift` | P0 | Đường nâng bóng: bóng cam hút vào nằm trên băng, đi lên, tới cảm biến rồi vào phễu; bóng xanh tới cảm biến thì roller quay ngược, bóng theo băng đi xuống, ra miệng hút nằm trên sàn trước robot, phễu không đổi, roller hút lại |
| `fieldset` | P0 | Cài đặt sân: mặc định 100 cam / 200 xanh / cả hai Ø 40 mm; Áp dụng 60 / 90, cam Ø 36, xanh Ø 48 thì lưu, đặt lại sân, sức chứa theo màu (xanh 18 / 10 / 6, bậc trang trí 16; cam 24 / 13 / 8, 22), dòng thông tin và dòng Cài đặt ghi hai cỡ; Slot 3 chứa 3 xanh + 4 cam (theo tổng đường kính), quả cam thứ 5 xuống Slot 2; máng chia thả đúng 60 cam + 90 xanh, bóng không chồng nhau theo cỡ riêng; giá trị ngoài khoảng bị chặn; Mặc định trả về như luật |
| `videorec` | P0 | Quay video: nút Quay video bắt đầu quay (khung hình sân 3D), nút đổi thành Dừng quay m:ss; sang tab khác vẫn quay; phím B dừng; nút bắt đầu và dừng lại được |
| `chuteaim` | P2 | Nghiêng máng: robot đứng cách núi 60 mm, máng như thiết kế thì bóng vào Slot 3; giữ cần phải xuống (phím H) 0,6 s khi đứng yên thì máng dốc hơn, ô Máng báo Slot 2 và bóng nhả ra vào Slot 2; đang chạy thì cần phải lên/xuống không đổi góc máng |
| `view3d` | P2 | Sân 3D ngay khi mở trang: thư viện 3D nạp được, không còn hình nhìn từ trên và tab Xem 3D, vẽ đủ bóng trên sân, 6 góc camera, phím V đổi góc, HUD trên sân khớp đồng hồ và điểm, vẫn vẽ khi robot chạy; bóng nhả bằng R2 bay trong 3D rồi xuống sàn. Trình duyệt không có WebGL: trang báo và hiện hình nhìn từ trên, không lỗi JS |
| `ps2pad` | P0 | Tay PS2 trên màn hình (sự kiện chuột thật): hiện khi lái tay; R1 bật/tắt hút; cần trái đẩy lên thì robot chạy tới, thả ra thì bánh dừng; cần phải sang phải thì robot xoay; nút giữ sáng lên; bật Tự chơi thì ẩn, tắt thì hiện lại; nút Ẩn / 🎮 Tay PS2 |
| `matchset` | P0 | Tab Cài đặt trận: trước trận chọn P2 (trang bấm nút SW) thì robot nhận P2 với màu xanh, gom hết, đồng hồ robot chưa chạy; đổi màu Cam, rồi Lọc màu, profile giữ nguyên; dòng Cài đặt ở tab Trận đấu và màn hình robot khớp; trận bắt đầu thì các nút khoá, robot giữ cài đặt |
| `autogreen_nosensor` | P2 | **Tự chơi** P2 trên robot **không có** cảm biến khoảng cách (và không cảm biến vạch): R3 không chạy được, trang đứng đúng khoảng cách nhả Slot 3 theo vị trí rồi giữ R2; bóng xanh vẫn lên núi, không bóng cam nào lên núi |
| `basecorner` | P0 | Đáy robot: chạy thẳng lên, hơi ép vào góc bậc dưới cùng của núi. Thân chữ nhật (cũ) bị ghì ở góc, gần như đứng yên; mọi đáy có váy (vát 40, vát 60, bát giác đều, tròn) trượt khỏi góc rồi đi tiếp qua núi; nút cài đặt hiện thiết kế đang dùng |
| `basegap` | P0 | Đáy robot: xoay 45° chạy thẳng qua khe hẹp nhất (316 mm, giữa hai núi phía dưới) với từng kiểu đáy. Rộng khi chéo 45°: chữ nhật 396 và vát 40 mm 339 kẹt; vát 60 mm 311, bát giác đều 280, tròn 280 đi qua; chiều rộng lớn nhất khớp layout.md |
| `plainwheels` | P0 | 4 bánh thường (mặc định, `HAS_MECANUM` false): cần trái ngang xoay robot tại chỗ (không đi ngang), cần trái dọc chạy theo hướng robot, L3 báo không có lái theo sân, robot 3D không có con lăn mecanum |
| `dbg` | P1 | Kịch bản ngắn để thử bộ lái khi sửa `pilot.js` |

Điểm in ra là điểm của **cả sân** theo cách trang mô phỏng tính (kể cả bóng do máy phát
bóng bắn vào Fire Zone lúc chuẩn bị); "robot góp" là phần chênh so với ngay sau 10 s chuẩn bị.

## Kiểm tra trong mọi trận (`pilot.js`)

- Không có lỗi JavaScript, chương trình robot không bị "CRASH".
- Sau 3:00 mọi đầu ra (bánh, con lăn, tời, trượt) đều tắt.
- Bánh bị khoá khi robot đã treo (`lifted()`), và không có lệnh bánh nào khi trang mô phỏng đã nhấc bánh khỏi sàn (> 20 mm); tời không bao giờ quay xuống.
- Rút tay cầm: sau 100 ms mọi đầu ra tắt.
- Dòng 1 màn hình trạng thái khớp số bóng robot đếm; đồng hồ trên màn hình khớp đồng hồ robot.
- Ghi chú (không làm hỏng trận): sai số đếm bóng lớn nhất so với phễu thật, chênh lệch
  đồng hồ robot với đồng hồ trận, điện áp pin thấp nhất, màn hình cuối trận.
- Mục `KNOWN` là vấn đề đã biết (ghi trong `MEMORY.md`), được in ra nhưng không làm hỏng trận.

## Cách hoạt động

- `run.js` chèn `head.js` vào `<head>` (Math.random có seed để bóng rơi giống nhau mỗi lần,
  tắt vòng lặp khung hình của trang để chỉ bộ lái cho thời gian chạy, tay cầm giả để có
  cần analog) và `pilot.js` + kịch bản vào cuối trang, rồi chạy
  `msedge --headless --dump-dom --virtual-time-budget=60000`.
- Bộ lái bấm nút bằng sự kiện bàn phím của trang (W/A/S/D, F = R2, X = R3, ...) và đẩy cần
  qua tay cầm giả; tiến thời gian bằng `window.__sim.step()`; đọc trạng thái bằng
  `window.__sim.state()`, `__sim.balls()`, `__sim.logs`; bấm nút "Sụt áp" / "Rút tay PS2"
  của trang như người dùng.
- Kết quả: `document.title` ("E2E ok ..." / "E2E FAIL ...") và JSON trong `<pre id="e2e-out">`.

Thêm kịch bản: thêm một mục vào `scenarios.js` (hàm `run(E)` chỉ dùng API `E` trong
`pilot.js`, vì nó được chép vào trang dưới dạng văn bản).
