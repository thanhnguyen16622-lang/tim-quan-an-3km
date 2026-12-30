// CẤU TRÚC DỮ LIỆU: CÂY AVL (cây nhị phân tìm kiếm tự cân bằng)
// Dùng để: giữ danh sách quán luôn theo thứ tự A-Z khi thêm, xóa; lấy từng trang danh sách.
//
// Ở mọi nút, chiều cao hai cây con lệch nhau không quá 1, nên cây cao tối đa khoảng 1,44 log2(N).
// Mỗi nút đếm thêm số nút trong cây con của nó để tìm được phần tử thứ i trong O(log N).
#pragma once
#include "mang_dong.h"

// K cần có phép so sánh <. Hai khóa bằng nhau khi không khóa nào nhỏ hơn khóa nào.
template <class K>
class AvlTree {
public:
    AvlTree() : root_(nullptr) {}
    ~AvlTree() { clear(); }
    AvlTree(const AvlTree&) = delete;
    AvlTree& operator=(const AvlTree&) = delete;

    // Thêm khóa. O(log N). Trả về false nếu khóa đã có.
    bool insert(const K& key) {
        int before = size();
        root_ = insert(root_, key);
        return size() > before;
    }
    // Xóa khóa. O(log N). Trả về false nếu không có.
    bool remove(const K& key) {
        int before = size();
        root_ = remove(root_, key);
        return size() < before;
    }
    // TÌM KIẾM trên cây nhị phân. O(log N).
    bool search(const K& key) const {
        const Node* n = root_;
        while (n) {
            if (key < n->key) n = n->left;
            else if (n->key < key) n = n->right;
            else return true;
        }
        return false;
    }
    // Lấy "count" khóa liên tiếp theo thứ tự tăng dần, bắt đầu từ vị trí "from". O(log N + count).
    DynamicArray<K> slice(int from, int count) const {
        DynamicArray<K> out;
        inOrder(root_, from, count, out);
        return out;
    }

    int size() const { return countOf(root_); }
    int height() const { return heightOf(root_); }
    void clear() { destroy(root_); root_ = nullptr; }

private:
    struct Node {
        K key;
        int height, count;
        Node *left, *right;
        explicit Node(const K& k) : key(k), height(1), count(1), left(nullptr), right(nullptr) {}
    };
    Node* root_;

    static int heightOf(const Node* n) { return n ? n->height : 0; }
    static int countOf(const Node* n) { return n ? n->count : 0; }
    static void refresh(Node* n) {
        int l = heightOf(n->left), r = heightOf(n->right);
        n->height = 1 + (l > r ? l : r);
        n->count = 1 + countOf(n->left) + countOf(n->right);
    }

    static Node* rotateRight(Node* y) {
        Node* x = y->left;
        y->left = x->right;
        x->right = y;
        refresh(y);
        refresh(x);
        return x;
    }
    static Node* rotateLeft(Node* x) {
        Node* y = x->right;
        x->right = y->left;
        y->left = x;
        refresh(x);
        refresh(y);
        return y;
    }
    // Cập nhật nút, lệch quá 1 thì xoay cho cân bằng lại. Trả về gốc mới của cây con.
    static Node* balance(Node* n) {
        refresh(n);
        int diff = heightOf(n->left) - heightOf(n->right);
        if (diff > 1) {  // lệch trái
            if (heightOf(n->left->left) < heightOf(n->left->right)) n->left = rotateLeft(n->left);
            return rotateRight(n);
        }
        if (diff < -1) {  // lệch phải
            if (heightOf(n->right->right) < heightOf(n->right->left)) n->right = rotateRight(n->right);
            return rotateLeft(n);
        }
        return n;
    }

    static Node* insert(Node* n, const K& key) {
        if (!n) return new Node(key);
        if (key < n->key) n->left = insert(n->left, key);
        else if (n->key < key) n->right = insert(n->right, key);
        else return n;
        return balance(n);
    }
    static Node* remove(Node* n, const K& key) {
        if (!n) return nullptr;
        if (key < n->key) n->left = remove(n->left, key);
        else if (n->key < key) n->right = remove(n->right, key);
        else if (!n->left || !n->right) {
            Node* child = n->left ? n->left : n->right;
            delete n;
            return child;
        } else {  // có đủ hai con: thay bằng nút nhỏ nhất của cây con phải
            const Node* m = n->right;
            while (m->left) m = m->left;
            K next = m->key;
            n->key = next;
            n->right = remove(n->right, next);
        }
        return balance(n);
    }

    // Duyệt giữa (trái, nút, phải), bỏ qua "skip" khóa đầu tiên
    static void inOrder(const Node* n, int skip, int count, DynamicArray<K>& out) {
        if (!n || (int)out.size() >= count) return;
        int left = countOf(n->left);
        if (skip < left) inOrder(n->left, skip, count, out);
        if (skip <= left && (int)out.size() < count) out.push_back(n->key);
        inOrder(n->right, skip > left ? skip - left - 1 : 0, count, out);
    }
    static void destroy(Node* n) {
        if (!n) return;
        destroy(n->left);
        destroy(n->right);
        delete n;
    }
};
