// KHỬ TRÙNG LẶP: nhận ra các bản ghi của cùng một quán.
// Hai bản ghi là một quán khi cách nhau dưới 30 m và tên giống nhau:
//   - khác nền tảng: tên giống từ 0,8
//   - cùng nguồn: phải giống từ 0,95 (một quán bị ghi hai lần)
// Dùng: KD-Tree chỉ lấy các quán lân cận để so, nên trung bình O(N * sqrt(N)) thay vì O(N^2);
//       Levenshtein và Dice để đo độ giống nhau của tên.
#pragma once
#include "../ctdl/cay_kd_tree.h"
#include "../thuat_toan/so_khop_ten.h"

class DuplicateFinder {
public:
    // Đưa vào một bản ghi, trả về số thứ tự quán của nó: số cũ nếu trùng với quán đã có,
    // số mới (bằng số quán trước khi thêm) nếu không trùng. name: tên đã bỏ dấu, viết thường.
    int put(double lat, double lon, unsigned platforms, const Text& name) {
        int best = -1;
        double bestSimilarity = 0;
        for (const Hit& h : tree_.radiusSearch(lat, lon, 0.03)) {
            const Record& m = records_[(size_t)h.id];
            bool cross = platforms && m.platforms && !(platforms & m.platforms);
            double s = nameSimilarity(name, m.name);
            if (s < (cross ? 0.8 : 0.95)) continue;
            if (s > bestSimilarity || (s == bestSimilarity && h.id < best)) { best = h.id; bestSimilarity = s; }
        }
        if (best >= 0) {
            records_[(size_t)best].platforms |= platforms;
            return best;
        }
        int id = (int)records_.size();
        records_.push_back(Record{name, platforms});
        tree_.insert(lat, lon, id);
        return id;
    }

private:
    struct Record {
        Text name;
        unsigned platforms;
    };
    DynamicArray<Record> records_;
    KDTree tree_;
};
