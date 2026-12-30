// THUẬT TOÁN TRÊN ĐỒ THỊ
//
//   Hàm                 Tên                                   Độ phức tạp        Dùng ở đâu
//   breadthFirstSearch  Duyệt theo chiều rộng (BFS)           O(V + E)           tìm khu nhiều quán
//   dijkstra            Đường đi ngắn nhất (Dijkstra)         O((V + E) log V)   tìm lộ trình ăn uống
#pragma once
#include "../ctdl/do_thi.h"
#include "../ctdl/hang_doi.h"
#include "../ctdl/heap.h"

// ---------- Duyệt theo chiều rộng (Breadth-First Search) ----------
// Mọi đỉnh đi tới được từ "start", theo thứ tự gần trước xa sau (tính theo số cạnh).
// visited đánh dấu các đỉnh đã đi qua để lần gọi sau không xét lại.
inline DynamicArray<int> breadthFirstSearch(const Graph& g, int start, DynamicArray<bool>& visited) {
    DynamicArray<int> order;
    Queue<int> queue;
    queue.push(start);
    visited[(size_t)start] = true;
    while (!queue.empty()) {
        int u = queue.pop();
        order.push_back(u);
        for (const Edge& e : g.edgesOf(u)) {
            if (visited[(size_t)e.to]) continue;
            visited[(size_t)e.to] = true;
            queue.push(e.to);
        }
    }
    return order;
}

// ---------- Đường đi ngắn nhất (Dijkstra) ----------
struct ShortestPath {
    double length;               // tổng trọng số, -1 nếu không có đường đi
    DynamicArray<int> vertices;  // các đỉnh từ nguồn tới đích
};

struct Candidate {
    double distance;
    int vertex;
};
struct NearerCandidate {
    bool operator()(const Candidate& a, const Candidate& b) const { return a.distance < b.distance; }
};

// Trọng số các cạnh phải không âm. Min-Heap luôn cho biết đỉnh chưa chốt nào đang gần nguồn nhất.
inline ShortestPath dijkstra(const Graph& g, int source, int target) {
    const double INF = 1e300;
    DynamicArray<double> dist((size_t)g.size(), INF);
    DynamicArray<int> parent((size_t)g.size(), -1);
    MinHeap<Candidate, NearerCandidate> heap((NearerCandidate()));
    dist[(size_t)source] = 0;
    heap.push(Candidate{0, source});
    while (!heap.empty()) {
        Candidate c = heap.pop();
        if (c.distance > dist[(size_t)c.vertex]) continue;  // bản ghi cũ, đã có đường ngắn hơn
        if (c.vertex == target) break;                      // đích đã chốt thì dừng sớm
        for (const Edge& e : g.edgesOf(c.vertex)) {
            double d = c.distance + e.weight;
            if (d < dist[(size_t)e.to]) {
                dist[(size_t)e.to] = d;
                parent[(size_t)e.to] = c.vertex;
                heap.push(Candidate{d, e.to});
            }
        }
    }
    ShortestPath path;
    path.length = dist[(size_t)target] < INF ? dist[(size_t)target] : -1;
    if (path.length < 0) return path;
    // Lần ngược từ đích về nguồn rồi đảo lại
    for (int v = target; v >= 0; v = parent[(size_t)v]) path.vertices.push_back(v);
    for (size_t i = 0, j = path.vertices.size() - 1; i < j; ++i, --j) swapValues(path.vertices[i], path.vertices[j]);
    return path;
}
