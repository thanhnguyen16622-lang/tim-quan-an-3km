// Cây tìm kiếm không gian 2 chiều (2D KD-Tree) tự cài đặt.
//
// Quy ước: tầng chẵn chia theo vĩ độ (trục 0), tầng lẻ chia theo kinh độ (trục 1).
// Bất biến: cây con trái < nút; cây con phải >= nút (xét theo trục của nút).
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "geo.h"
#include "restaurant.h"

struct KDNode {
    RestaurantPtr item;
    double point[2];
    int axis;
    KDNode* left = nullptr;
    KDNode* right = nullptr;

    KDNode(const RestaurantPtr& r, int ax) : axis(ax) { set(r); }
    void set(const RestaurantPtr& r) {
        item = r;
        point[0] = r->lat;
        point[1] = r->lon;
    }
};

class RestaurantKDTree {
public:
    RestaurantKDTree() {}
    ~RestaurantKDTree() { destroy(root_); }
    RestaurantKDTree(const RestaurantKDTree&) = delete;
    RestaurantKDTree& operator=(const RestaurantKDTree&) = delete;

    // Dựng cây cân bằng bằng trung vị. O(N log^2 N) do sắp xếp ở mỗi tầng.
    void build(std::vector<RestaurantPtr> items) {
        destroy(root_);
        size_ = items.size();
        root_ = build(items, 0, (int)items.size(), 0);
    }

    // Thêm một quán. Trung bình O(log N).
    void insert(const RestaurantPtr& r) {
        ++size_;
        double p[2] = {r->lat, r->lon};
        KDNode** link = &root_;   // con trỏ tới "chỗ nối" đang xét
        int axis = 0, depth = 1;
        while (*link) {
            KDNode* node = *link;
            link = p[node->axis] < node->point[node->axis] ? &node->left : &node->right;
            axis = 1 - node->axis;
            ++depth;
        }
        *link = new KDNode(r, axis);
        // Cây lệch quá nhiều thì dựng lại cho cân bằng
        if (depth > 3 * std::log2((double)size_ + 1) + 8) build(all());
    }

    // Xóa quán theo tọa độ + mã quán. Trả về true nếu tìm thấy.
    bool remove(const RestaurantPtr& r) {
        bool found = false;
        double p[2] = {r->lat, r->lon};
        root_ = remove(root_, p, r->id, found);
        if (found) --size_;
        return found;
    }

    // Tìm quán trong bán kính. Dùng Bounding Box để cắt tỉa nhánh rồi kiểm tra
    // lại bằng Haversine. Trung bình O(sqrt(N) + k), k là số điểm trong khung bao.
    std::vector<Found> queryRadius(double lat, double lon, double radiusKm) const {
        BoundingBox box(lat, lon, radiusKm);
        std::vector<Found> result;
        std::vector<const KDNode*> stack;
        visited = 0;
        if (root_) stack.push_back(root_);
        while (!stack.empty()) {
            const KDNode* node = stack.back();
            stack.pop_back();
            ++visited;
            if (box.contains(node->point)) {
                double d = haversine(lat, lon, node->point[0], node->point[1]);
                if (d <= radiusKm) result.push_back(Found{d, node->item});
            }
            int a = node->axis;
            if (node->left && box.low[a] < node->point[a]) stack.push_back(node->left);
            if (node->right && box.high[a] >= node->point[a]) stack.push_back(node->right);
        }
        return result;
    }

    std::vector<RestaurantPtr> all() const {
        std::vector<RestaurantPtr> out;
        collect(root_, out);
        return out;
    }

    size_t size() const { return size_; }
    int height() const { return height(root_); }

    mutable size_t visited = 0;  // số nút đã thăm ở lần truy vấn gần nhất (để đo đạc)

private:
    KDNode* root_ = nullptr;
    size_t size_ = 0;

    static double coord(const RestaurantPtr& r, int axis) { return axis == 0 ? r->lat : r->lon; }

    // Dựng cây từ đoạn items[lo, hi)
    static KDNode* build(std::vector<RestaurantPtr>& items, int lo, int hi, int axis) {
        if (lo >= hi) return nullptr;
        std::sort(items.begin() + lo, items.begin() + hi,
                  [axis](const RestaurantPtr& a, const RestaurantPtr& b) {
                      return coord(a, axis) < coord(b, axis);
                  });
        int mid = lo + (hi - lo) / 2;
        // Lùi về phần tử đầu tiên có cùng giá trị để giữ bất biến "trái < nút"
        while (mid > lo && coord(items[mid - 1], axis) == coord(items[mid], axis)) --mid;
        KDNode* node = new KDNode(items[mid], axis);
        node->left = build(items, lo, mid, 1 - axis);
        node->right = build(items, mid + 1, hi, 1 - axis);
        return node;
    }

    static KDNode* remove(KDNode* node, const double p[2], const std::string& id, bool& found) {
        if (!node) return nullptr;
        if (node->item->id == id && node->point[0] == p[0] && node->point[1] == p[1]) {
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
            RestaurantPtr m = findMin(node->right, node->axis)->item;
            node->set(m);
            double mp[2] = {m->lat, m->lon};
            bool ignored = false;
            node->right = remove(node->right, mp, m->id, ignored);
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

    static void collect(const KDNode* n, std::vector<RestaurantPtr>& out) {
        if (!n) return;
        out.push_back(n->item);
        collect(n->left, out);
        collect(n->right, out);
    }
    static int height(const KDNode* n) {
        return n ? 1 + (std::max)(height(n->left), height(n->right)) : 0;
    }
    static void destroy(KDNode* n) {
        if (!n) return;
        destroy(n->left);
        destroy(n->right);
        delete n;
    }
};
