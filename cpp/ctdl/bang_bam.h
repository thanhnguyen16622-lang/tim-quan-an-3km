// CẤU TRÚC DỮ LIỆU: BẢNG BĂM (Hash Table), giải quyết đụng độ bằng nối chuỗi
// Dùng để: tìm quán theo mã, lọc theo loại món và nền tảng, gom nhóm khi ước tính giờ.
#pragma once
#include "chuoi.h"
#include "mang_dong.h"

// Hàm băm đa thức cơ số 31 trên các byte của khóa
inline unsigned hashOf(const Text& key) {
    unsigned h = 0;
    for (size_t i = 0; i < key.size(); ++i) h = h * 31 + (unsigned char)key[i];
    return h;
}
inline unsigned hashOf(int key) { return (unsigned)key; }  // số thứ tự liên tiếp nên đã trải đều

template <class K, class V>
class HashTable {
public:
    explicit HashTable(size_t capacity = 16) : buckets_(capacity, nullptr), size_(0) {}
    ~HashTable() { clear(); }
    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    // Con trỏ tới giá trị, hoặc nullptr nếu không có. Trung bình O(1).
    V* find(const K& key) const {
        for (Entry* e = buckets_[slot(key)]; e; e = e->next) if (e->key == key) return &e->value;
        return nullptr;
    }
    bool contains(const K& key) const { return find(key) != nullptr; }

    // Thêm hoặc ghi đè. Trung bình O(1).
    void put(const K& key, const V& value) { findOrAdd(key) = value; }

    // Giá trị ứng với khóa; chưa có thì thêm một giá trị mặc định
    V& findOrAdd(const K& key) {
        if (V* old = find(key)) return *old;
        if (++size_ > buckets_.size() * 3 / 4) resize();  // hệ số tải > 0,75
        Entry*& head = buckets_[slot(key)];
        head = new Entry(key, head);
        return head->value;
    }

    bool remove(const K& key) {
        for (Entry** link = &buckets_[slot(key)]; *link; link = &(*link)->next) {
            if (!((*link)->key == key)) continue;
            Entry* e = *link;
            *link = e->next;
            delete e;
            --size_;
            return true;
        }
        return false;
    }

    void clear() {
        for (Entry*& head : buckets_) {
            while (head) {
                Entry* e = head;
                head = e->next;
                delete e;
            }
        }
        size_ = 0;
    }
    size_t size() const { return size_; }
    size_t bucketCount() const { return buckets_.size(); }

private:
    struct Entry {
        K key;
        V value;
        Entry* next;  // phần tử kế tiếp trong cùng một ô
        Entry(const K& k, Entry* n) : key(k), value(), next(n) {}
    };
    DynamicArray<Entry*> buckets_;
    size_t size_;

    size_t slot(const K& key) const { return hashOf(key) % buckets_.size(); }

    // Tăng gấp đôi số ô rồi nối lại từng phần tử vào ô mới
    void resize() {
        DynamicArray<Entry*> old(buckets_.size() * 2, nullptr);
        old.swap(buckets_);
        for (Entry* e : old) {
            while (e) {
                Entry* next = e->next;
                Entry*& head = buckets_[slot(e->key)];
                e->next = head;
                head = e;
                e = next;
            }
        }
    }
};

typedef HashTable<int, bool> IdSet;  // tập hợp số thứ tự quán

// Chỉ mục: thuộc tính (loại món hoặc nền tảng) -> tập quán có thuộc tính đó.
class PlaceIndex {
public:
    void add(const Text& key, int id) { table_.findOrAdd(key).put(id, true); }
    void remove(const Text& key, int id) {
        if (IdSet* ids = table_.find(key)) ids->remove(id);
    }
    // Tập quán ứng với khóa; không có khóa đó thì trả về tập rỗng. Trung bình O(1).
    const IdSet& ids(const Text& key) const {
        const IdSet* found = table_.find(key);
        return found ? *found : none_;
    }
    void clear() { table_.clear(); }

private:
    HashTable<Text, IdSet> table_;
    IdSet none_;
};
