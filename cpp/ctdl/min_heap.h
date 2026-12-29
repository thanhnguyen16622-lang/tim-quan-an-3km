// Hàng đợi ưu tiên Min-Heap tự cài đặt trên mảng động, và thuật toán Top-K.
#pragma once
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include "restaurant.h"

// Less(a, b) trả về true nếu a phải ra khỏi heap trước b.
template <class T, class Less>
class MinHeap {
public:
    explicit MinHeap(Less less) : less_(less) {}

    // Dựng heap từ dưới lên. O(n).
    MinHeap(std::vector<T> items, Less less) : a_(std::move(items)), less_(less) {
        for (size_t i = a_.size() / 2; i-- > 0;) siftDown(i);
    }

    // Thêm phần tử. O(log n).
    void push(const T& x) {
        a_.push_back(x);
        size_t i = a_.size() - 1;
        while (i > 0) {
            size_t parent = (i - 1) / 2;
            if (!less_(a_[i], a_[parent])) break;
            std::swap(a_[i], a_[parent]);
            i = parent;
        }
    }

    // Lấy phần tử nhỏ nhất. O(log n).
    T pop() {
        if (a_.empty()) throw std::out_of_range("Heap rỗng");
        std::swap(a_.front(), a_.back());
        T top = a_.back();
        a_.pop_back();
        if (!a_.empty()) siftDown(0);
        return top;
    }

    size_t size() const { return a_.size(); }
    bool empty() const { return a_.empty(); }

private:
    std::vector<T> a_;
    Less less_;

    void siftDown(size_t i) {
        while (true) {
            size_t smallest = i, l = 2 * i + 1, r = 2 * i + 2;
            if (l < a_.size() && less_(a_[l], a_[smallest])) smallest = l;
            if (r < a_.size() && less_(a_[r], a_[smallest])) smallest = r;
            if (smallest == i) return;
            std::swap(a_[i], a_[smallest]);
            i = smallest;
        }
    }
};

// Gần nhất trước; hòa thì điểm cao hơn trước
inline bool nearerFirst(const Found& a, const Found& b) {
    if (a.distance != b.distance) return a.distance < b.distance;
    if (a.r->rating != b.r->rating) return a.r->rating > b.r->rating;
    return a.r->id < b.r->id;
}
// Điểm cao nhất trước; hòa thì gần hơn trước
inline bool betterFirst(const Found& a, const Found& b) {
    if (a.r->rating != b.r->rating) return a.r->rating > b.r->rating;
    if (a.distance != b.distance) return a.distance < b.distance;
    return a.r->id < b.r->id;
}

// Lấy K quán đứng đầu. O(n + K log n).
inline std::vector<Found> topK(const std::vector<Found>& items, size_t k, bool byRating) {
    typedef bool (*Compare)(const Found&, const Found&);
    MinHeap<Found, Compare> heap(items, byRating ? betterFirst : nearerFirst);
    std::vector<Found> out;
    while (out.size() < k && !heap.empty()) out.push_back(heap.pop());
    return out;
}
