// CẤU TRÚC DỮ LIỆU: CÂY TIỀN TỐ (Trie)
// Dùng để: gợi ý tên quán ngay khi người dùng mới gõ vài chữ đầu.
//
// Mỗi nút ứng với một tiền tố, mỗi cạnh ứng với một ký tự a-z hoặc 0-9.
// Thời gian tìm chỉ phụ thuộc độ dài chữ đã gõ và số kết quả, không phụ thuộc tổng số quán.
#pragma once
#include "chuoi.h"
#include "mang_dong.h"

template <class T>
class Trie {
public:
    Trie() : root_(new Node()) {}
    ~Trie() { destroy(root_); }
    Trie(const Trie&) = delete;
    Trie& operator=(const Trie&) = delete;

    // Gắn "item" vào từ "word". O(độ dài từ).
    void add(const Text& word, const T& item) {
        Node* n = root_;
        for (size_t i = 0; i < word.size(); ++i) {
            int c = slot(word[i]);
            if (c < 0) continue;
            if (!n->child[c]) n->child[c] = new Node();
            n = n->child[c];
        }
        n->items.push_back(item);
    }
    // Gỡ "item" khỏi từ "word" và xóa các nút không còn dùng.
    void remove(const Text& word, const T& item) { remove(root_, word, 0, item); }

    // TÌM KIẾM THEO TIỀN TỐ: mọi "item" gắn với từ bắt đầu bằng "prefix". O(|prefix| + số nút bên dưới).
    DynamicArray<T> prefixSearch(const Text& prefix) const {
        DynamicArray<T> out;
        const Node* n = root_;
        for (size_t i = 0; i < prefix.size(); ++i) {
            int c = slot(prefix[i]);
            if (c < 0) continue;
            n = n->child[c];
            if (!n) return out;
        }
        DynamicArray<const Node*> stack;
        stack.push_back(n);
        while (!stack.empty()) {
            n = stack.back();
            stack.pop_back();
            for (const T& x : n->items) out.push_back(x);
            for (int c = SLOTS; c-- > 0;) if (n->child[c]) stack.push_back(n->child[c]);
        }
        return out;
    }
    int nodeCount() const { return count(root_); }
    void clear() { destroy(root_); root_ = new Node(); }

private:
    enum { SLOTS = 36 };
    struct Node {
        Node* child[SLOTS];
        DynamicArray<T> items;
        Node() { for (Node*& c : child) c = nullptr; }
    };
    Node* root_;

    static int slot(char c) {
        if (c >= 'a' && c <= 'z') return c - 'a';
        if (c >= '0' && c <= '9') return 26 + c - '0';
        return -1;
    }
    // Trả về true nếu nút này không còn gì và có thể xóa
    static bool remove(Node* n, const Text& word, size_t i, const T& item) {
        while (i < word.size() && slot(word[i]) < 0) ++i;
        if (i == word.size()) {
            for (size_t k = 0; k < n->items.size(); ++k)
                if (n->items[k] == item) { n->items.removeAt(k); break; }
        } else {
            Node*& next = n->child[slot(word[i])];
            if (next && remove(next, word, i + 1, item)) { delete next; next = nullptr; }
        }
        if (!n->items.empty()) return false;
        for (Node* c : n->child) if (c) return false;
        return true;
    }
    static int count(const Node* n) {
        int total = 1;
        for (const Node* c : n->child) if (c) total += count(c);
        return total;
    }
    static void destroy(Node* n) {
        for (Node* c : n->child) if (c) destroy(c);
        delete n;
    }
};
