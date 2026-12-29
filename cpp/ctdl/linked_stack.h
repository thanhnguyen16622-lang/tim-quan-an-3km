// Danh sách liên kết đơn và ngăn xếp (Stack) dựng trên danh sách liên kết.
#pragma once
#include <stdexcept>
#include <vector>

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
    // Lấy ra khỏi đầu. O(1).
    T removeFirst() {
        if (!head_) throw std::out_of_range("Danh sách rỗng");
        Node* node = head_;
        T data = node->data;
        head_ = node->next;
        delete node;
        --size_;
        return data;
    }
    // Tối đa "limit" phần tử đầu, mới nhất trước.
    std::vector<T> first(size_t limit) const {
        std::vector<T> out;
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

// Ngăn xếp LIFO lưu các thao tác chỉnh sửa để hoàn tác. push/pop O(1).
template <class T>
class HistoryStack {
public:
    void push(const T& x) { list_.addFirst(x); }
    T pop() { return list_.removeFirst(); }
    bool empty() const { return list_.size() == 0; }
    size_t size() const { return list_.size(); }
    void clear() { list_.clear(); }

private:
    LinkedList<T> list_;
};
