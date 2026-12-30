# Quán gần đây

Tìm quán ăn trong bán kính 3 km tại TP. Hồ Chí Minh.

Đồ án cuối kỳ môn Cấu trúc dữ liệu và Giải thuật.
Thực hiện: Nguyễn Thành Nguyên, Ngô Phúc Khang.

Xem web: https://thanhnguyen16622-lang.github.io/tim-quan-an-3km/

## Chức năng

- Tìm quán quanh vị trí của bạn, lọc theo loại món, nền tảng và giờ mở cửa
- Tìm K quán gần nhất, gợi ý tên quán khi đang gõ
- Lộ trình ăn uống ngắn nhất qua nhiều quán, tìm khu có nhiều quán nằm sát nhau
- Vòng xoay chọn quán khi phân vân
- Thêm, sửa, xóa quán và hoàn tác
- Đo và so tốc độ các thuật toán ngay trên máy đang dùng

## Cấu trúc dữ liệu và thuật toán

Tất cả được tự cài đặt bằng C++ trong hai thư mục `cpp/ctdl` và `cpp/thuat_toan`, không dùng vector, map, sort... của thư viện chuẩn (chỉ phần đọc tệp và màn hình Console dùng `std::string`, `std::vector`). Đầu mỗi tệp có ghi tên và công dụng.

**Tìm kiếm**

| Thuật toán | Tệp | Độ phức tạp | Dùng để |
|---|---|---|---|
| Tìm trong bán kính (KD-Tree) | `ctdl/cay_kd_tree.h` | trung bình O(√N + k) | Tìm quán quanh người dùng |
| Tìm K điểm gần nhất (KD-Tree) | `ctdl/cay_kd_tree.h` | trung bình O(log N + K log K) | Tìm quán gần nhất, không cần bán kính |
| Tìm theo tiền tố (Trie) | `ctdl/cay_trie.h` | theo số chữ đã gõ | Gợi ý tên quán |
| Tìm chuỗi con (KMP) | `thuat_toan/tim_kiem.h` | O(n + m) | Tìm một đoạn trong tên quán |
| Tra bảng băm | `ctdl/bang_bam.h` | trung bình O(1) | Tìm theo mã, lọc loại món và nền tảng |
| Tìm kiếm nhị phân | `thuat_toan/tim_kiem.h` | O(log n) | Tìm múi trúng của vòng xoay |
| Tìm kiếm tuần tự | `thuat_toan/tim_kiem.h` | O(n) | Mốc so tốc độ với KD-Tree |

**Sắp xếp**

| Thuật toán | Tệp | Độ phức tạp | Dùng để |
|---|---|---|---|
| Min-Heap (Top-K) | `ctdl/heap.h` | O(n + K log n) | Lấy K quán gần nhất hoặc điểm cao nhất |
| Cây AVL | `ctdl/cay_avl.h` | O(log n) mỗi lần thêm, xóa | Giữ danh sách theo thứ tự A–Z |
| Merge Sort | `thuat_toan/sap_xep.h` | O(n log n) | Xếp khu nhiều quán, xếp kết quả khi xuất tệp |
| Quick Sort | `thuat_toan/sap_xep.h` | trung bình O(n log n) | Xếp theo mã quán khi lưu tệp |
| Quickselect | `thuat_toan/sap_xep.h` | trung bình O(n) | Lấy trung vị khi dựng KD-Tree, khi ước tính giờ |
| Insertion Sort | `thuat_toan/sap_xep.h` | O(n²) | Xếp đoạn ngắn trong Quick Sort |
| Heap Sort | `thuat_toan/sap_xep.h` | O(n log n) | So tốc độ với các cách trên |

**Đồ thị**

| Thuật toán | Tệp | Độ phức tạp | Dùng để |
|---|---|---|---|
| Dijkstra | `thuat_toan/duyet_do_thi.h` | O((V + E) log V) | Lộ trình ăn uống ngắn nhất |
| BFS | `thuat_toan/duyet_do_thi.h` | O(V + E) | Tìm khu nhiều quán |

**Khác**

| Phần | Tệp | Dùng để |
|---|---|---|
| Haversine, khung chữ nhật bao | `thuat_toan/khoang_cach.h` | Tính khoảng cách, giới hạn vùng tìm |
| Levenshtein (quy hoạch động), Dice | `thuat_toan/so_khop_ten.h` | Nhận ra quán bị ghi trùng |
| Roulette Wheel Selection | `thuat_toan/chon_ngau_nhien.h` | Chọn ngẫu nhiên có trọng số |
| Mảng động, chuỗi | `ctdl/mang_dong.h`, `ctdl/chuoi.h` | Chứa dữ liệu trong toàn bộ phần lõi |
| Danh sách liên kết, ngăn xếp | `ctdl/danh_sach_lien_ket.h`, `ctdl/ngan_xep.h` | Lịch sử tìm kiếm, hoàn tác |
| Hàng đợi, đồ thị danh sách kề | `ctdl/hang_doi.h`, `ctdl/do_thi.h` | BFS, Dijkstra |

## Các thư mục

| Thư mục | Nội dung |
|---|---|
| `cpp/ctdl` | Cấu trúc dữ liệu |
| `cpp/thuat_toan` | Thuật toán |
| `cpp/nghiep_vu` | Phối hợp các phần trên cho từng chức năng. `loi_tim_quan.h` là lớp trung tâm |
| `cpp/giao_dien` | Màn hình Console, xuất bản đồ |
| `cpp/web` | Cầu nối để trang web gọi mã C++ |
| `cpp/tests`, `tests` | Kiểm thử bản C++ và bản web |
| `js`, `css`, `index.html` | Giao diện trang web |

Bản Console và trang web dùng chung một lõi C++. Trình duyệt chạy lõi này ở dạng WebAssembly (`js/loi_cpp_wasm.js`), JavaScript chỉ lo giao diện, bản đồ và đọc dữ liệu.

## Cách chạy

**Trang web:** mở link ở đầu trang, hoặc tải mã nguồn về rồi mở `index.html` bằng trình duyệt. Cần Internet để hiện bản đồ.

**Bản Console trên Windows:** tải mã nguồn về (Code, Download ZIP), giải nén, vào thư mục `cpp` và nhấp đúp `chay.bat`. Lần đầu tệp này tự biên dịch, cần có g++ (Dev-C++, Code::Blocks bản kèm MinGW, hoặc MSYS2). Cũng có thể mở `main.cpp` bằng Visual Studio.

Lệnh thủ công, chạy trong thư mục `cpp`:

    g++ -std=gnu++11 -O2 -static main.cpp -o quan_gan_day
    g++ -std=gnu++11 -O2 -static tests/kiem_thu.cpp -o kiem_thu

Kiểm thử trang web (cần Node.js):

    node tests/kiem_thu.js

Khi sửa mã C++ thì tạo lại phần C++ của trang web bằng lệnh dưới đây (cần Node.js và clang):

    node cpp/web/bien_dich_web.js

## Dữ liệu

4.164 quán ăn, quán nước **có thật** ở khu đô thị TP. Hồ Chí Minh, lấy từ OpenStreetMap ngày 30/12/2026.

- Có tên, vị trí, loại món; một phần có địa chỉ và giờ mở cửa.
- Không có điểm đánh giá, giá và nền tảng giao món, vì nguồn này không ghi. Người dùng tự tra bằng các nút ShopeeFood, GrabFood, beFood rồi nhập ở tab Quản lý.
- 738 quán có giờ mở cửa từ nguồn cụ thể: phần lớn do OpenStreetMap ghi, 18 quán (chủ yếu gần trường) được tra thêm từ trang chính thức của chuỗi và các bài viết, nguồn ghi trong `js/gio_bo_sung.js`. Các quán còn lại dùng **giờ ước tính**: trung vị giờ mở, giờ đóng của các quán cùng chuỗi, không có thì cùng loại món. Trên web luôn ghi rõ "ước tính".
- Kiểm tra bằng cách giấu giờ của từng quán đã biết rồi đoán lại: đúng trạng thái mở/đóng khoảng 85% thời gian trong tuần.
- Có thể thiếu quán hoặc còn quán đã đóng.

Dữ liệu quán (`js/quan_osm.js`, `cpp/data/quan_osm.json`): © OpenStreetMap contributors, giấy phép [ODbL](https://www.openstreetmap.org/copyright).

## Giới hạn

- Khoảng cách và lộ trình tính theo đường chim bay.
- Quán được thêm hoặc sửa chỉ lưu trên máy đang dùng.
- Quán dùng giờ ước tính có thể bị ẩn hoặc hiện sai. Chọn "Bỏ các quán chỉ có giờ ước tính" để loại các quán này. Giờ có nguồn cũng có thể đã thay đổi.
