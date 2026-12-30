// CẤU TRÚC DỮ LIỆU: CÂY KD-TREE 2 CHIỀU (cây tìm kiếm không gian)
// Dùng để: TÌM KIẾM quán trong bán kính (radiusSearch) và K quán gần nhất (nearestSearch).
//
// Quy ước: tầng chẵn chia theo vĩ độ (trục 0), tầng lẻ chia theo kinh độ (trục 1).
// Bất biến: cây con trái < nút; cây con phải >= nút (xét theo trục của nút).
#pragma once
#include "../thuat_toan/khoang_cach.h"
#include "../thuat_toan/sap_xep.h"
#include "heap.h"
#include "mang_dong.h"

// Một điểm đưa vào cây: at[0] là vĩ độ, at[1] là kinh độ, id là số thứ tự quán
struct GeoPoint {
    double at[2];
    int id;
};
// Một kết quả tìm kiếm: khoảng cách (km) và số thứ tự quán
struct Hit {
    double distance;
    int id;
};
struct NearerHit {
    bool operator()(const Hit& a, const Hit& b) const { return a.distance != b.distance ? a.distance < b.distance : a.id < b.id; }
};
struct FartherHit {
    bool operator()(const Hit& a, const Hit& b) const { return a.distance > b.distance; }
};
// Một đường chia của cây, để vẽ minh họa lên bản đồ
struct SplitLine {
    double from[2], to[2];
    int axis, depth;
};

struct KDNode {
    double point[2];
    int id, axis;
    KDNode *left, *right;

    KDNode(const GeoPoint& p, int ax) : axis(ax), left(nullptr), right(nullptr) { set(p.at, p.id); }
    void set(const double p[2], int i) {
        point[0] = p[0];
        point[1] = p[1];
        id = i;
    }
};

class KDTree {
public:
    mutable int visited;  // số nút đã xét ở lần tìm gần nhất (để đo đạc)

    KDTree() : visited(0), root_(nullptr), size_(0) {}
    ~KDTree() { destroy(root_); }
    KDTree(const KDTree&) = delete;
    KDTree& operator=(const KDTree&) = delete;

    // Dựng cây cân bằng bằng trung vị. Trung bình O(N log N) nhờ Quickselect.
    void build(DynamicArray<GeoPoint> points) {
        destroy(root_);
        size_ = (int)points.size();
        root_ = build(points.data(), size_, 0);
    }

    // Thêm một điểm. Trung bình O(log N).
    void insert(double lat, double lon, int id) {
        ++size_;
        GeoPoint p = {{lat, lon}, id};
        KDNode** link = &root_;   // con trỏ tới "chỗ nối" đang xét
        int axis = 0, depth = 1;
        while (*link) {
            KDNode* node = *link;
            link = p.at[node->axis] < node->point[node->axis] ? &node->left : &node->right;
            axis = 1 - node->axis;
            ++depth;
        }
        *link = new KDNode(p, axis);
        // Cây lệch quá nhiều thì dựng lại cho cân bằng
        if (depth > 3 * log2Ceil(size_ + 1) + 8) build(all());
    }

    // Xóa một điểm theo tọa độ và số thứ tự. Trung bình O(sqrt(N)). Trả về true nếu tìm thấy.
    bool remove(double lat, double lon, int id) {
        bool found = false;
        double p[2] = {lat, lon};
        root_ = remove(root_, p, id, found);
        if (found) --size_;
        return found;
    }

    // TÌM KIẾM TRONG BÁN KÍNH. Khung chữ nhật bao giúp bỏ qua cả nhánh nằm ngoài, sau đó
    // kiểm tra lại bằng Haversine. Trung bình O(sqrt(N) + k), k là số điểm trong khung.
    DynamicArray<Hit> radiusSearch(double lat, double lon, double radiusKm) const {
        BoundingBox box(lat, lon, radiusKm);
        DynamicArray<Hit> result;
        DynamicArray<const KDNode*> stack;
        visited = 0;
        if (root_) stack.push_back(root_);
        while (!stack.empty()) {
            const KDNode* node = stack.back();
            stack.pop_back();
            ++visited;
            if (box.contains(node->point)) {
                double d = haversine(lat, lon, node->point[0], node->point[1]);
                if (d <= radiusKm) result.push_back(Hit{d, node->id});
            }
            int a = node->axis;
            if (node->left && box.low[a] < node->point[a]) stack.push_back(node->left);
            if (node->right && box.high[a] >= node->point[a]) stack.push_back(node->right);
        }
        return result;
    }

    // TÌM K ĐIỂM GẦN NHẤT, không cần cho trước bán kính. Trả về từ gần tới xa.
    // accept(id) cho biết quán có hợp lệ không (đúng loại món, đang mở cửa...).
    // Max-Heap giữ K quán tốt nhất, gốc là quán xa nhất trong số đó. Trung bình O(log N + K log K).
    template <class Accept>
    DynamicArray<Hit> nearestSearch(double lat, double lon, size_t k, const Accept& accept) const {
        MinHeap<Hit, FartherHit> best((FartherHit()));
        visited = 0;
        if (k > 0) nearestSearch(root_, lat, lon, k, accept, best);
        DynamicArray<Hit> out(best.size(), Hit{0, 0});
        for (size_t i = best.size(); i-- > 0;) out[i] = best.pop();
        return out;
    }

    // Các đường chia nằm trong khung chữ nhật, tới độ sâu maxDepth
    DynamicArray<SplitLine> splitLines(const BoundingBox& box, int maxDepth) const {
        DynamicArray<SplitLine> out;
        splitLines(root_, box.low[0], box.low[1], box.high[0], box.high[1], 0, maxDepth, out);
        return out;
    }

    DynamicArray<GeoPoint> all() const {
        DynamicArray<GeoPoint> out;
        collect(root_, out);
        return out;
    }
    int size() const { return size_; }
    int height() const { return height(root_); }

private:
    KDNode* root_;
    int size_;

    struct ByAxis {
        int axis;
        bool operator()(const GeoPoint& a, const GeoPoint& b) const { return a.at[axis] < b.at[axis]; }
    };
    static int log2Ceil(int n) {
        int k = 0;
        while ((1 << k) < n) ++k;
        return k;
    }

    // Dựng cây từ n điểm a[0, n)
    static KDNode* build(GeoPoint* a, int n, int axis) {
        if (n == 0) return nullptr;
        ByAxis less = {axis};
        quickSelect(a, n, n / 2, less);  // đưa trung vị về giữa, không cần sắp xếp cả mảng
        int first, last;
        // Gom các điểm có cùng giá trị với trung vị rồi lấy điểm đầu tiên làm nút,
        // để giữ bất biến "trái < nút" khi nhiều quán trùng tọa độ
        partition3(a, n, a[n / 2], less, first, last);
        KDNode* node = new KDNode(a[first], axis);
        node->left = build(a, first, 1 - axis);
        node->right = build(a + first + 1, n - first - 1, 1 - axis);
        return node;
    }

    static KDNode* remove(KDNode* node, const double p[2], int id, bool& found) {
        if (!node) return nullptr;
        if (node->id == id && node->point[0] == p[0] && node->point[1] == p[1]) {
            found = true;
            if (!node->left && !node->right) {
                delete node;
                return nullptr;
            }
            if (!node->right) {
                // Không có cây phải: chuyển cây trái sang phải (mọi điểm >= min của nó)
                node->right = node->left;
                node->left = nullptr;
            }
            // Thay bằng nút nhỏ nhất theo trục hiện tại, rồi xóa nút đó ở cây phải
            const KDNode* m = findMin(node->right, node->axis);
            node->set(m->point, m->id);
            double next[2] = {node->point[0], node->point[1]};
            bool ignored = false;
            node->right = remove(node->right, next, node->id, ignored);
            return node;
        }
        if (p[node->axis] < node->point[node->axis])
            node->left = remove(node->left, p, id, found);
        else
            node->right = remove(node->right, p, id, found);
        return node;
    }

    static const KDNode* findMin(const KDNode* node, int axis) {
        const KDNode* best = node;
        const KDNode* m = node->left ? findMin(node->left, axis) : nullptr;
        if (m && m->point[axis] < best->point[axis]) best = m;
        // Nút chia đúng trục cần tìm thì min không thể nằm bên phải
        if (node->axis != axis && node->right) {
            m = findMin(node->right, axis);
            if (m->point[axis] < best->point[axis]) best = m;
        }
        return best;
    }

    template <class Accept>
    void nearestSearch(const KDNode* node, double lat, double lon, size_t k, const Accept& accept,
                       MinHeap<Hit, FartherHit>& best) const {
        if (!node) return;
        ++visited;
        if (accept(node->id)) {
            double d = haversine(lat, lon, node->point[0], node->point[1]);
            if (best.size() == k && d < best.top().distance) best.pop();
            if (best.size() < k) best.push(Hit{d, node->id});
        }
        // Đi vào phía chứa vị trí người dùng trước
        bool goLeft = (node->axis == 0 ? lat : lon) < node->point[node->axis];
        nearestSearch(goLeft ? node->left : node->right, lat, lon, k, accept, best);
        // Phía bên kia chỉ đáng xét khi còn thiếu quán, hoặc đường chia gần hơn quán xa nhất đang giữ
        if (best.size() < k || distanceToSplit(node, lat, lon) < best.top().distance)
            nearestSearch(goLeft ? node->right : node->left, lat, lon, k, accept, best);
    }
    // Khoảng cách ngắn nhất (km) từ vị trí người dùng tới đường chia của nút
    static double distanceToSplit(const KDNode* node, double lat, double lon) {
        double d = fabs(toRad(node->point[node->axis] - (node->axis == 0 ? lat : lon)));
        if (node->axis == 1) d = d < PI / 2 ? asin(cos(toRad(lat)) * sin(d)) : PI / 2 - fabs(toRad(lat));
        return EARTH_RADIUS_KM * d - 1e-9;  // bù sai số số thực
    }

    static void splitLines(const KDNode* n, double lat0, double lon0, double lat1, double lon1,
                           int depth, int maxDepth, DynamicArray<SplitLine>& out) {
        if (!n || depth >= maxDepth || lat0 > lat1 || lon0 > lon1) return;
        double v = n->point[n->axis];
        if (n->axis == 0) {
            if (v > lat0 && v < lat1) out.push_back(SplitLine{{v, lon0}, {v, lon1}, 0, depth});
            splitLines(n->left, lat0, lon0, smaller(lat1, v), lon1, depth + 1, maxDepth, out);
            splitLines(n->right, larger(lat0, v), lon0, lat1, lon1, depth + 1, maxDepth, out);
        } else {
            if (v > lon0 && v < lon1) out.push_back(SplitLine{{lat0, v}, {lat1, v}, 1, depth});
            splitLines(n->left, lat0, lon0, lat1, smaller(lon1, v), depth + 1, maxDepth, out);
            splitLines(n->right, lat0, larger(lon0, v), lat1, lon1, depth + 1, maxDepth, out);
        }
    }

    static void collect(const KDNode* n, DynamicArray<GeoPoint>& out) {
        if (!n) return;
        out.push_back(GeoPoint{{n->point[0], n->point[1]}, n->id});
        collect(n->left, out);
        collect(n->right, out);
    }
    static int height(const KDNode* n) {
        if (!n) return 0;
        int l = height(n->left), r = height(n->right);
        return 1 + (l > r ? l : r);
    }
    static void destroy(KDNode* n) {
        if (!n) return;
        destroy(n->left);
        destroy(n->right);
        delete n;
    }
};
