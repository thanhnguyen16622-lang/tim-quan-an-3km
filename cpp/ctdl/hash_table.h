// Bảng băm tự cài đặt, giải quyết đụng độ bằng nối chuỗi (chaining).
#pragma once
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

template <class V>
class HashTable {
public:
    explicit HashTable(size_t capacity = 16) : buckets_(capacity), size_(0) {}

    // Thêm hoặc ghi đè. Trung bình O(1).
    void put(const std::string& key, const V& value) {
        if (V* old = find(key)) {
            *old = value;
            return;
        }
        bucket(key).push_back(std::make_pair(key, value));
        if (++size_ > buckets_.size() * 3 / 4) resize();  // hệ số tải > 0,75
    }

    // Con trỏ tới giá trị, hoặc nullptr nếu không có. Trung bình O(1).
    V* find(const std::string& key) {
        for (auto& e : bucket(key)) if (e.first == key) return &e.second;
        return nullptr;
    }

    bool contains(const std::string& key) { return find(key) != nullptr; }

    bool remove(const std::string& key) {
        auto& b = bucket(key);
        for (size_t i = 0; i < b.size(); ++i) {
            if (b[i].first == key) {
                b.erase(b.begin() + i);
                --size_;
                return true;
            }
        }
        return false;
    }

    std::vector<V> values() const {
        std::vector<V> out;
        for (const auto& b : buckets_) for (const auto& e : b) out.push_back(e.second);
        return out;
    }

    size_t size() const { return size_; }

private:
    typedef std::vector<std::pair<std::string, V>> Bucket;
    std::vector<Bucket> buckets_;
    size_t size_;

    // Hàm băm đa thức cơ số 31 trên các byte của khóa
    static uint32_t hash(const std::string& key) {
        uint32_t h = 0;
        for (unsigned char c : key) h = h * 31 + c;
        return h;
    }
    Bucket& bucket(const std::string& key) { return buckets_[hash(key) % buckets_.size()]; }

    void resize() {
        std::vector<Bucket> old(buckets_.size() * 2);
        old.swap(buckets_);
        for (auto& b : old) for (auto& e : b) bucket(e.first).push_back(e);
    }
};

typedef HashTable<bool> IdSet;  // tập hợp mã quán

// Chỉ mục: thuộc tính (loại món / nền tảng) -> tập mã quán.
class RestaurantIndex {
public:
    void add(const std::string& key, const std::string& id) {
        if (!table_.contains(key)) table_.put(key, IdSet());
        table_.find(key)->put(id, true);
    }
    void remove(const std::string& key, const std::string& id) {
        if (IdSet* ids = table_.find(key)) ids->remove(id);
    }
    // Tập mã quán ứng với khóa (nullptr nếu không có). Trung bình O(1).
    IdSet* ids(const std::string& key) { return table_.find(key); }

private:
    HashTable<IdSet> table_;
};
