// CẤU TRÚC DỮ LIỆU: MẢNG ĐỘNG (Dynamic Array)
// Dùng để: chứa mọi danh sách trong phần lõi, thay cho std::vector.
// Hết chỗ thì xin vùng nhớ gấp đôi rồi chuyển dữ liệu sang, nên thêm vào cuối trung bình O(1).
#pragma once
#include <stddef.h>

// Đổi chỗ hai biến bằng cách chuyển dữ liệu (move), không chép
template <class T>
inline void swapValues(T& a, T& b) {
    T t = static_cast<T&&>(a);
    a = static_cast<T&&>(b);
    b = static_cast<T&&>(t);
}

template <class T>
class DynamicArray {
public:
    DynamicArray() : a_(nullptr), size_(0), capacity_(0) {}
    explicit DynamicArray(size_t n, const T& value = T()) : a_(nullptr), size_(0), capacity_(0) {
        reserve(n);
        while (size_ < n) a_[size_++] = value;
    }
    DynamicArray(const DynamicArray& o) : a_(nullptr), size_(0), capacity_(0) {
        reserve(o.size_);
        while (size_ < o.size_) { a_[size_] = o.a_[size_]; ++size_; }
    }
    DynamicArray(DynamicArray&& o) : a_(o.a_), size_(o.size_), capacity_(o.capacity_) {
        o.a_ = nullptr;
        o.size_ = o.capacity_ = 0;
    }
    DynamicArray& operator=(DynamicArray o) { swap(o); return *this; }
    ~DynamicArray() { delete[] a_; }

    // Thêm vào cuối. Trung bình O(1).
    void push_back(T x) {
        if (size_ == capacity_) reserve(capacity_ ? capacity_ * 2 : 4);
        a_[size_++] = static_cast<T&&>(x);
    }
    void pop_back() { a_[--size_] = T(); }
    // Xóa phần tử thứ i, dồn các phần tử sau lên. O(n).
    void removeAt(size_t i) {
        for (; i + 1 < size_; ++i) a_[i] = static_cast<T&&>(a_[i + 1]);
        pop_back();
    }
    void reserve(size_t n) {
        if (n <= capacity_) return;
        T* b = new T[n];
        for (size_t i = 0; i < size_; ++i) b[i] = static_cast<T&&>(a_[i]);
        delete[] a_;
        a_ = b;
        capacity_ = n;
    }
    void clear() { DynamicArray().swap(*this); }
    void swap(DynamicArray& o) {
        swapValues(a_, o.a_);
        swapValues(size_, o.size_);
        swapValues(capacity_, o.capacity_);
    }

    size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }
    T& operator[](size_t i) { return a_[i]; }
    const T& operator[](size_t i) const { return a_[i]; }
    T& back() { return a_[size_ - 1]; }
    const T& back() const { return a_[size_ - 1]; }
    T* data() { return a_; }
    const T* data() const { return a_; }
    T* begin() { return a_; }
    T* end() { return a_ + size_; }
    const T* begin() const { return a_; }
    const T* end() const { return a_ + size_; }

private:
    T* a_;
    size_t size_, capacity_;
};
