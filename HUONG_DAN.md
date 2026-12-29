# Quán gần đây: tìm quán ăn trong bán kính 3 km (bản web)

## Chạy

1. Giải nén tệp zip (Extract All).
2. Nhấp đúp `index.html`. Không cần cài gì thêm.

Cần Internet để hiện bản đồ nền. Mất mạng thì trang tự vẽ sơ đồ vị trí, các chức năng khác vẫn chạy.
Dữ liệu đã sửa và lịch sử được lưu trong trình duyệt của máy đang dùng.

## Định vị

Bấm "Định vị tôi" rồi chọn Cho phép. Máy tính bàn định vị qua Wi-Fi/mạng nên có thể lệch vài trăm mét
đến vài km; điện thoại có GPS chính xác hơn. Một số trình duyệt chặn định vị khi mở tệp trực tiếp từ máy;
khi đó hãy bấm lên bản đồ, hoặc đưa web lên GitHub Pages (có HTTPS).

## Vòng xoay

Quán trúng được chọn trước bằng Roulette Wheel Selection, sau đó vòng quay dừng đúng múi của quán đó.
Độ rộng mỗi múi tỉ lệ với trọng số, nên hình vẽ thể hiện đúng xác suất.

## Cấu trúc

| Tầng | Tệp | Nội dung |
|---|---|---|
| Giao diện | index.html, css/giao_dien.css, js/giao_dien.js, js/ban_do.js, js/vong_xoay.js | Trang web, bản đồ Leaflet/OpenStreetMap, vòng xoay |
| Nghiệp vụ | js/nghiep_vu.js | MultiSourceLoader, khử trùng, lọc, Roulette Wheel, hoàn tác, lịch sử, đo hiệu năng |
| CTDL & GT | js/ctdl.js | Haversine, KDNode, RestaurantKDTree, MinHeap, HashTable, LinkedList, HistoryStack |
| Dữ liệu | js/du_lieu.js | 3 nguồn GrabFood, ShopeeFood, Google Maps |
| Kiểm thử | tests/kiem_thu.js | `node tests/kiem_thu.js` (cần Node.js, không bắt buộc) |

| Cấu trúc / giải thuật | Độ phức tạp |
|---|---|
| Dựng KD-Tree | O(N log² N) |
| KD-Tree tìm trong bán kính | trung bình O(√N + k) |
| Top-K bằng Min-Heap | O(n + K log n) |
| Bảng băm: tra một khóa | trung bình O(1) |
| Khử trùng lặp | O(N²) |
| Roulette Wheel | O(n), trọng số rating² / (1 + khoảng cách km) |
| Stack hoàn tác | O(1) cho push/pop |

## Dữ liệu

Dữ liệu trong `js/du_lieu.js` là **mô phỏng**: tên quán, tọa độ, điểm và giá đều không có thật.
Thay bằng dữ liệu thật thì giữ nguyên tên các trường, sau đó vào Quản lý, bấm "Nạp lại dữ liệu gốc".

## Giới hạn

- Khoảng cách là đường chim bay, không phải quãng đường đi thực tế.
- Hoàn tác chỉ có hiệu lực đến khi đóng hoặc tải lại trang.
