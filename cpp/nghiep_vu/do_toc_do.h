// ĐO TỐC ĐỘ các thuật toán tìm kiếm và sắp xếp trên dữ liệu ngẫu nhiên.
// Lớp này chỉ tạo dữ liệu và chạy thuật toán; Console và trang web tự bấm giờ.
#pragma once
#include "../ctdl/cay_kd_tree.h"
#include "../thuat_toan/chon_ngau_nhien.h"
#include "../thuat_toan/sap_xep.h"
#include "../thuat_toan/tim_kiem.h"

// So KD-Tree với tìm kiếm tuần tự: tìm quán trong bán kính 3 km
class SearchTest {
public:
    double found, visited;  // trung bình mỗi truy vấn ở lần chạy gần nhất: số kết quả, số quán đã xét

    // n quán ngẫu nhiên trong vùng khoảng 40 x 40 km và "queries" vị trí người dùng
    SearchTest(int n, int queries, unsigned seed) : found(0), visited(0) {
        Random random(seed);
        for (int i = 0; i < n; ++i) items_.push_back(point(random, 0.18, i));
        for (int i = 0; i < queries; ++i) users_.push_back(point(random, 0.12, i));
    }
    void buildTree() { tree_.build(items_); }
    void runTree() {
        found = visited = 0;
        for (const GeoPoint& u : users_) {
            found += (double)tree_.radiusSearch(u.at[0], u.at[1], 3).size();
            visited += tree_.visited;
        }
        average();
    }
    void runLinear() {
        found = 0;
        for (const GeoPoint& u : users_) found += (double)linearSearch(items_, InCircle{u}).size();
        visited = (double)(items_.size() * users_.size());
        average();
    }

private:
    DynamicArray<GeoPoint> items_, users_;
    KDTree tree_;

    struct InCircle {
        GeoPoint user;
        bool operator()(const GeoPoint& p) const { return haversine(user.at[0], user.at[1], p.at[0], p.at[1]) <= 3; }
    };
    static GeoPoint point(Random& random, double half, int id) {
        double lat = 10.85 + random.between(-half, half);
        return GeoPoint{{lat, 106.77 + random.between(-half, half)}, id};
    }
    void average() {
        found /= (double)users_.size();
        visited /= (double)users_.size();
    }
};

// So các thuật toán sắp xếp: xếp n quán theo khoảng cách
class SortTest {
public:
    enum Algorithm { Insertion, Merge, Quick, Heap, ALGORITHMS };
    enum Order { Shuffled, NearlySorted, Reversed, ORDERS };

    SortTest(int n, Order order, unsigned seed) {
        Random random(seed);
        for (int i = 0; i < n; ++i) {
            double d = order == Shuffled ? random.real() * 3 : order == Reversed ? n - i : i;
            source_.push_back(Hit{d, i});
        }
        // Gần đúng thứ tự: đổi chỗ 1% số cặp nằm cạnh nhau
        if (order == NearlySorted && n > 1)
            for (int i = 0; i < n / 100 + 1; ++i) {
                int k = random.below(n - 1);
                swapValues(source_[(size_t)k], source_[(size_t)k + 1]);
            }
    }
    // Chép lại dữ liệu chưa xếp (không tính vào thời gian đo)
    void reset() { items_ = source_; }
    void run(Algorithm a) {
        Hit* p = items_.data();
        int n = (int)items_.size();
        if (a == Insertion) insertionSort(p, n, NearerHit());
        else if (a == Merge) mergeSort(p, n, NearerHit());
        else if (a == Quick) quickSort(p, n, NearerHit());
        else heapSort(p, n, NearerHit());
    }
    bool sorted() const {
        for (size_t i = 1; i < items_.size(); ++i) if (NearerHit()(items_[i], items_[i - 1])) return false;
        return true;
    }

private:
    DynamicArray<Hit> source_, items_;
};
