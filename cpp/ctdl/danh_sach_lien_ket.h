// CẤU TRÚC DỮ LIỆU: DANH SÁCH LIÊN KẾT ĐƠN (Linked List)
// Dùng để: lưu lịch sử tìm kiếm (mới nhất đứng đầu) và làm nền cho ngăn xếp.
#pragma once
#include "mang_dong.h"

template <class T>
class LinkedList {
public:
    LinkedList() : head_(nullptr), size_(0) {}
    ~LinkedList() { clear(); }
    LinkedList(const LinkedList&) = delete;
    LinkedList& operator=(const LinkedList&) = delete;

    // Thêm vào đầu. O(1).
    void addFirst(const T& data) {
        head_ = new Node{data, head_};
        ++size_;
    }
    // Lấy ra khỏi đầu. O(1). Chỉ gọi khi danh sách không rỗng.
    T removeFirst() {
        Node* node = head_;
        T data = node->data;
        head_ = node->next;
        delete node;
        --size_;
        return data;
    }
    // Tối đa "limit" phần tử đầu, mới nhất trước.
    DynamicArray<T> first(size_t limit) const {
        DynamicArray<T> out;
        for (Node* n = head_; n && out.size() < limit; n = n->next) out.push_back(n->data);
        return out;
    }
    void clear() { while (head_) removeFirst(); }
    size_t size() const { return size_; }

private:
    struct Node {
        T data;
        Node* next;
    };
    Node* head_;
    size_t size_;
};
