# Tìm quán ăn trong bán kính 3 km

Đồ án cuối kỳ môn Cấu trúc dữ liệu và Giải thuật.

Xem web: https://thanhnguyen16622-lang.github.io/tim-quan-an-3km/

**Dữ liệu quán ăn là dữ liệu mô phỏng.** Tên quán, tọa độ, điểm đánh giá, giá và giờ mở cửa đều không có thật, chỉ dùng cho đồ án.

## Chức năng

- Tìm quán quanh vị trí của bạn, lọc theo loại món và nền tảng
- Chỉ hiện quán đang mở cửa, theo giờ hiện tại hoặc giờ bạn chọn
- Xếp theo quán gần nhất hoặc điểm cao nhất
- Vòng xoay chọn quán khi phân vân
- Thêm, sửa, xóa quán và hoàn tác
- So tốc độ KD-Tree với cách duyệt lần lượt

## Cấu trúc dữ liệu và giải thuật

| Phần | Dùng để |
|---|---|
| KD-Tree | Tìm quán trong bán kính |
| Haversine | Tính khoảng cách giữa hai tọa độ |
| Min-Heap | Lấy Top-K quán |
| Bảng băm | Lọc theo món và nền tảng |
| Stack | Hoàn tác |
| Danh sách liên kết | Lưu lịch sử |
| Roulette Wheel | Chọn ngẫu nhiên có trọng số |

Các cấu trúc trên được cài đặt trong `js/ctdl.js`, phần xử lý chính nằm trong `js/nghiep_vu.js`.

## Cách chạy

Tải mã nguồn về và mở `index.html` bằng trình duyệt. Cần Internet để hiện bản đồ.

Chạy kiểm thử (cần Node.js):

    node tests/kiem_thu.js

## Giới hạn

- Khoảng cách tính theo đường chim bay.
- Quán được thêm hoặc sửa chỉ lưu trên trình duyệt của máy đang dùng.
