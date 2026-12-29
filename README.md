# Tìm quán ăn trong bán kính 3 km

Đồ án cuối kỳ môn Cấu trúc dữ liệu và Giải thuật.

Xem web: https://thanhnguyen16622-lang.github.io/tim-quan-an-3km/

## Dữ liệu

Hơn 4.100 quán ăn, quán nước **có thật** ở khu đô thị TP. Hồ Chí Minh, lấy từ OpenStreetMap ngày 30/12/2026.

- Có tên, vị trí, loại món; một phần có địa chỉ và giờ mở cửa.
- Không có điểm đánh giá, giá và nền tảng giao món, vì nguồn này không ghi. Người dùng tự tra bằng các nút ShopeeFood, GrabFood, beFood rồi nhập ở tab Quản lý.
- Khoảng 735 quán có giờ mở cửa từ nguồn cụ thể: phần lớn do OpenStreetMap ghi, 18 quán (chủ yếu gần trường) được tra thêm từ trang chính thức của chuỗi và các bài viết, nguồn ghi trong `js/gio_bo_sung.js`. Các quán còn lại dùng **giờ ước tính**: trung vị giờ mở, giờ đóng của các quán cùng chuỗi, không có thì cùng loại món. Trên web luôn ghi rõ "ước tính".
- Kiểm tra bằng cách giấu giờ của từng quán đã biết rồi đoán lại: đúng trạng thái mở/đóng khoảng 85% thời gian trong tuần.
- Có thể thiếu quán hoặc còn quán đã đóng.

Dữ liệu quán (`js/quan_osm.js`): © OpenStreetMap contributors, giấy phép [ODbL](https://www.openstreetmap.org/copyright).

## Chức năng

- Tìm quán quanh vị trí của bạn, lọc theo loại món và nền tảng
- Ẩn quán đóng cửa, theo giờ hiện tại hoặc giờ bạn chọn
- Vòng xoay chọn quán khi phân vân
- Tra cứu quán trên Google Maps, ShopeeFood, GrabFood, beFood
- Thêm, sửa, xóa quán và hoàn tác
- So tốc độ KD-Tree với cách duyệt lần lượt

## Cấu trúc dữ liệu và giải thuật

| Phần | Dùng để |
|---|---|
| KD-Tree | Tìm quán trong bán kính, tìm quán bị ghi trùng |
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
- Quán dùng giờ ước tính có thể bị ẩn hoặc hiện sai. Chọn "Bỏ các quán chỉ có giờ ước tính" để loại các quán này. Giờ có nguồn cũng có thể đã thay đổi.
