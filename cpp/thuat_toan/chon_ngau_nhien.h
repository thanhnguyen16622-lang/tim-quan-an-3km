// THUẬT TOÁN CHỌN NGẪU NHIÊN CÓ TRỌNG SỐ (Roulette Wheel Selection)
// Dùng để: quay chọn quán, quán gần và điểm cao dễ trúng hơn.
#pragma once
#include "tim_kiem.h"

// Bộ sinh số ngẫu nhiên xorshift64*
class Random {
public:
    explicit Random(unsigned long long seed) : s_(seed * 2685821657736338717ULL + 88172645463325252ULL) {
        if (s_ == 0) s_ = 1;
    }
    unsigned next() {
        s_ ^= s_ >> 12;
        s_ ^= s_ << 25;
        s_ ^= s_ >> 27;
        return (unsigned)((s_ * 2685821657736338717ULL) >> 32);
    }
    double real() { return next() / 4294967296.0; }              // [0, 1)
    int below(int n) { return (int)(real() * n); }               // 0 .. n - 1
    double between(double a, double b) { return a + (b - a) * real(); }

private:
    unsigned long long s_;
};

// Trọng số = điểm^2 / (1 + khoảng cách). Quán chưa có điểm được tính 3 điểm (mức giữa),
// nên khi chưa ai chấm điểm thì quán càng gần càng dễ trúng.
inline double rouletteWeight(double rating, double distance) {
    double r = rating < 0 ? 3.0 : rating < 0.1 ? 0.1 : rating;
    return r * r / (1.0 + distance);
}

// Bánh xe: các trọng số xếp nối tiếp nhau thành mảng cộng dồn
class RouletteWheel {
public:
    // Thêm một múi. O(1).
    void add(double weight) { sum_.push_back(total() + weight); }
    // Kim dừng tại phần "spin" (0..1) của vòng. Mảng cộng dồn tăng dần nên tìm nhị phân được. O(log n).
    size_t pick(double spin) const {
        size_t i = binarySearch(sum_, spin * total());
        return i < sum_.size() ? i : sum_.size() - 1;  // phòng sai số số thực
    }
    // Xác suất trúng của múi thứ i
    double chance(size_t i) const { return (sum_[i] - (i ? sum_[i - 1] : 0)) / total(); }
    size_t size() const { return sum_.size(); }

private:
    DynamicArray<double> sum_;
    double total() const { return sum_.empty() ? 0 : sum_.back(); }
};
