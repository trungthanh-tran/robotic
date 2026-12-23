# TinkerCAD Capture — extension chụp ảnh mạch TinkerCAD

Extension Chrome (Manifest V3) để **mở design trên tinkercad.com và chụp ảnh canvas**, có chế độ **loop** chụp hàng loạt nhiều design. Dùng để lấy ảnh mạch thật đưa vào tài liệu tập huấn.

> Extension **không đăng nhập thay bạn**. Bạn tự đăng nhập TinkerCAD bằng tài khoản/mã lớp như bình thường; extension chỉ mở URL và chụp màn hình tab.

## Cài đặt (load unpacked)

1. Mở Chrome (hoặc Edge) → vào `chrome://extensions`.
2. Bật **Developer mode** (góc trên bên phải).
3. Nhấn **Load unpacked** → chọn thư mục `tools/tinkercad-capture/`.
4. Ghim icon **TinkerCAD Capture** lên thanh công cụ.

## Cách dùng

### Cách A — tự thao tác rồi chụp (khuyên dùng)
Bạn tự kéo linh kiện, nối dây, lập trình trên TinkerCAD như bình thường. Khi nào ưng thì chụp:
1. Đăng nhập tinkercad.com, mở/dựng mạch (chế độ Circuits).
2. Nhấn nút nổi **📸 Chụp mạch** ở **góc dưới bên phải trang**, hoặc phím tắt **Ctrl+Shift+S**.
3. Extension **tự cắt đúng vùng canvas** (bỏ thanh công cụ) và lưu PNG vào **Downloads**:
   `<prefix>_YYYYMMDD_HHMMSS.png` (mỗi lần một file, không ghi đè).
4. Dựng mạch tiếp theo → chụp tiếp. Chụp bao nhiêu lần tuỳ ý.

> Nếu trang không bắt được canvas, extension sẽ chụp cả tab thay vì cắt — khi đó zoom cho mạch gọn trong khung rồi chụp lại.

### Cách B — chụp nhanh tab hiện tại (cả màn, không cắt)
Bấm icon extension → **📸 Chụp tab hiện tại** → lưu `<prefix>_current.png`.

### Cách C — chụp loop nhiều mạch có sẵn
1. Đăng nhập TinkerCAD trong Chrome.
2. Bấm icon extension, **dán danh sách URL** các design (mỗi dòng 1 URL), ví dụ:
   ```
   https://www.tinkercad.com/things/aaaaaaa
   https://www.tinkercad.com/things/bbbbbbb
   ```
3. Chỉnh **Chờ render (ms)** nếu máy chậm (mặc định 4000ms để WebGL vẽ xong), đặt **prefix** tên file.
4. Bấm **▶️ Chạy loop** → extension lần lượt mở từng URL, chờ, chụp, tải về:
   `tinkercad_01.png`, `tinkercad_02.png`, …

## Thông số

| Mục | Ý nghĩa |
|---|---|
| Danh sách URL | Mỗi dòng 1 link design TinkerCAD cần chụp |
| Chờ render (ms) | Thời gian đợi sau khi tải trang trước khi chụp (tăng nếu mạng/máy chậm) |
| Tên file (prefix) | Tiền tố tên file ảnh tải về |

## Lấy URL design ở đâu

- Mở design trong TinkerCAD, copy URL trên thanh địa chỉ (dạng `https://www.tinkercad.com/things/...`).
- Với bài mẫu (Tutorials), mở bài → copy URL khi đang ở màn thiết kế.
- Design phải thuộc tài khoản bạn hoặc được chia sẻ công khai thì mới mở được.

## Giới hạn & xử lý sự cố

- **Chỉ chụp phần nhìn thấy của tab** (`captureVisibleTab`). Nếu mạch bị tràn ngoài khung, zoom nhỏ lại trước khi chụp (chế độ A), hoặc tăng "Chờ render".
- Extension cố gắng tự **Fit view** (nhấn `F` / bấm nút fit). Nếu TinkerCAD đổi giao diện, bước này có thể không chạy — khi đó căn tay ở chế độ A. Chỉnh selector trong `background.js` hàm `fitViewInPage` nếu cần.
- Ảnh có cả thanh công cụ TinkerCAD. Nếu muốn ảnh sạch, phóng to canvas cho tràn màn rồi chụp, hoặc cắt lại sau.
- Nếu loop chụp ra trang trắng: tăng **Chờ render (ms)** (mạch nặng cần lâu hơn).
- Chrome có thể hỏi quyền tải nhiều file — chọn **Allow**.

## Cấu trúc file

| File | Vai trò |
|---|---|
| `manifest.json` | Khai báo quyền (tabs, scripting, downloads) và host tinkercad.com |
| `popup.html` / `popup.js` | Giao diện: nhập URL, nút chụp/loop, hiển thị tiến độ |
| `content.js` | Nút nổi "📸 Chụp mạch" + nhận phím tắt trên trang TinkerCAD |
| `background.js` | Chụp tab, **cắt đúng vùng canvas**, mở tab/loop, tải ảnh |

Phím tắt mặc định **Ctrl+Shift+S** (đổi tại `chrome://extensions/shortcuts`).

## Sau khi có ảnh

Gửi các file PNG cho mình → mình chèn vào `TinkerCAD-nguoi-moi-truc-quan.pdf` thay cho hình minh hoạ, đúng từng bài.
