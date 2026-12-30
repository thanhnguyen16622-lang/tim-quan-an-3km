// CẤU TRÚC DỮ LIỆU: MIN-HEAP (hàng đợi ưu tiên) trên mảng động
// Dùng để: lấy K quán đứng đầu (Top-K), chọn đỉnh gần nhất trong Dijkstra,
//          giữ K quán gần nhất khi tìm trên KD-Tree.
#pragma once
#include "mang_dong.h"

// Less(a, b) trả về true nếu a phải ra khỏi heap trước b.
// Đảo ngược hàm so sánh thì heap này thành Max-Heap.
template <class T, class Less>
class MinHeap {
public:
    explicit MinHeap(Less less) : less_(less) {}

    // Dựng heap từ dưới lên. O(n).
    MinHeap(const DynamicArray<T>& items, Less less) : a_(items), less_(less) {
        for (size_t i = a_.size() / 2; i-- > 0;) siftDown(i);
    }

    // Thêm phần tử. O(log n).
    void push(const T& x) {
        a_.push_back(x);
        size_t i = a_.size() - 1;
        while (i > 0) {
            size_t parent = (i - 1) / 2;
            if (!less_(a_[i], a_[parent])) break;
            swapValues(a_[i], a_[parent]);
            i = parent;
        }
    }

    // Lấy phần tử nhỏ nhất. O(log n). Chỉ gọi khi heap không rỗng.
    T pop() {
        T top = a_[0];
        a_[0] = a_.back();
        a_.pop_back();
        if (!a_.empty()) siftDown(0);
        return top;
    }
    const T& top() const { return a_[0]; }

    size_t size() const { return a_.size(); }
    bool empty() const { return a_.empty(); }

private:
    DynamicArray<T> a_;
    Less less_;

    void siftDown(size_t i) {
        while (true) {
            size_t smallest = i, l = 2 * i + 1, r = 2 * i + 2;
            if (l < a_.size() && less_(a_[l], a_[smallest])) smallest = l;
            if (r < a_.size() && less_(a_[r], a_[smallest])) smallest = r;
            if (smallest == i) return;
            swapValues(a_[i], a_[smallest]);
            i = smallest;
        }
    }
};

// Lấy K phần tử đứng đầu, đã xếp thứ tự. O(n + K log n).
template <class T, class Less>
DynamicArray<T> topK(const DynamicArray<T>& items, size_t k, Less before) {
    MinHeap<T, Less> heap(items, before);
    DynamicArray<T> out;
    while (out.size() < k && !heap.empty()) out.push_back(heap.pop());
    return out;
}
