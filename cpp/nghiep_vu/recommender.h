// Chọn ngẫu nhiên có trọng số bằng Roulette Wheel Selection.
#pragma once
#include <algorithm>
#include <random>
#include <vector>
#include "../ctdl/restaurant.h"

// Trọng số = điểm^2 / (1 + khoảng cách). Quán chưa có điểm được tính 3 điểm (mức giữa),
// nên khi chưa ai chấm điểm thì quán càng gần càng dễ trúng.
inline double rouletteWeight(const Found& f) {
    double rating = f.r->hasRating() ? (std::max)(f.r->rating, 0.1) : 3.0;
    return rating * rating / (1.0 + f.distance);
}

struct Pick {
    size_t index;
    double probability;
};

// Yêu cầu items không rỗng. O(n).
inline Pick rouletteSelect(const std::vector<Found>& items, std::mt19937& rng) {
    double total = 0;
    for (const auto& f : items) total += rouletteWeight(f);
    // Vị trí kim dừng trên "bánh xe" có chu vi bằng tổng trọng số
    double spin = std::uniform_real_distribution<double>(0, total)(rng);
    double acc = 0;
    for (size_t i = 0; i < items.size(); ++i) {
        double w = rouletteWeight(items[i]);
        acc += w;
        if (spin < acc) return Pick{i, w / total};
    }
    return Pick{items.size() - 1, rouletteWeight(items.back()) / total};  // phòng sai số
}
