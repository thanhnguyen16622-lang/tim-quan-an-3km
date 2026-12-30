// CẤU TRÚC DỮ LIỆU: ĐỒ THỊ (Graph) lưu bằng danh sách kề
// Dùng để: tìm lộ trình ăn uống ngắn nhất (Dijkstra) và khu nhiều quán (BFS).
#pragma once
#include "mang_dong.h"

struct Edge {
    int to;
    double weight;
};

class Graph {
public:
    explicit Graph(int vertices) : adjacent_((size_t)vertices), edges_(0) {}

    // Thêm cạnh một chiều u -> v. O(1).
    void addEdge(int u, int v, double weight) {
        adjacent_[u].push_back(Edge{v, weight});
        ++edges_;
    }
    // Các cạnh đi ra từ đỉnh u
    const DynamicArray<Edge>& edgesOf(int u) const { return adjacent_[u]; }
    int size() const { return (int)adjacent_.size(); }
    int edgeCount() const { return edges_; }

private:
    DynamicArray<DynamicArray<Edge>> adjacent_;
    int edges_;
};
