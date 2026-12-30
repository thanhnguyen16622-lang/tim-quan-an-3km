// CẤU TRÚC DỮ LIỆU: NGĂN XẾP (Stack) dựng trên danh sách liên kết, vào sau ra trước (LIFO)
// Dùng để: hoàn tác các thao tác thêm, sửa, xóa quán.
#pragma once
#include "danh_sach_lien_ket.h"

template <class T>
class Stack {
public:
    void push(const T& x) { list_.addFirst(x); }     // O(1)
    T pop() { return list_.removeFirst(); }          // O(1)
    bool empty() const { return list_.size() == 0; }
    size_t size() const { return list_.size(); }
    void clear() { list_.clear(); }

private:
    LinkedList<T> list_;
};
