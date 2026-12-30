// CẤU TRÚC DỮ LIỆU: HÀNG ĐỢI (Queue) dạng mảng vòng, vào ở cuối, ra ở đầu (FIFO)
// Dùng để: duyệt đồ thị theo chiều rộng (BFS) khi tìm khu nhiều quán.
#pragma once
#include "mang_dong.h"

template <class T>
class Queue {
public:
    Queue() : a_(8), head_(0), size_(0) {}

    // Thêm vào cuối. Trung bình O(1).
    void push(const T& x) {
        if (size_ == a_.size()) grow();
        a_[(head_ + size_) % a_.size()] = x;
        ++size_;
    }
    // Lấy ra ở đầu. O(1). Chỉ gọi khi hàng đợi không rỗng.
    T pop() {
        T x = a_[head_];
        head_ = (head_ + 1) % a_.size();
        --size_;
        return x;
    }
    bool empty() const { return size_ == 0; }
    size_t size() const { return size_; }

private:
    DynamicArray<T> a_;
    size_t head_, size_;  // vị trí đầu hàng, số phần tử

    void grow() {
        DynamicArray<T> b(a_.size() * 2);
        for (size_t i = 0; i < size_; ++i) b[i] = a_[(head_ + i) % a_.size()];
        a_.swap(b);
        head_ = 0;
    }
};
