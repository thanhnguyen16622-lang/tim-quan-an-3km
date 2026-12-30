// LỘ TRÌNH ĂN UỐNG: lần lượt ghé mỗi loại món một quán sao cho tổng quãng đường ngắn nhất.
//
// Đồ thị chia lớp: điểm xuất phát -> các quán loại món thứ nhất -> các quán loại món thứ hai -> ... -> đích.
// Mọi đỉnh của lớp trước nối với mọi đỉnh của lớp sau, trọng số là khoảng cách (km).
// Đường đi ngắn nhất từ điểm xuất phát tới đích (Dijkstra) chính là lộ trình cần tìm.
#pragma once
#include "../ctdl/cay_kd_tree.h"
#include "../thuat_toan/duyet_do_thi.h"

struct Tour {
    DynamicArray<int> stops;  // các quán theo thứ tự ghé; rỗng nếu không tìm được
    double length;            // tổng quãng đường (km)
    double greedy;            // quãng đường nếu chặng nào cũng chọn quán gần nhất (để so sánh)
    int vertices, edges;      // kích thước đồ thị

    Tour() : length(0), greedy(0), vertices(0), edges(0) {}
};

// layers[i]: các quán có thể ghé ở chặng i. backHome: tính cả đường quay về điểm xuất phát.
inline Tour shortestTour(double lat, double lon, const DynamicArray<DynamicArray<GeoPoint>>& layers, bool backHome) {
    // Đánh số đỉnh: 0 là điểm xuất phát, sau đó tới từng quán, cuối cùng là đích
    DynamicArray<GeoPoint> vertex(1, GeoPoint{{lat, lon}, -1});
    DynamicArray<int> first;  // đỉnh đầu tiên của mỗi lớp
    for (const DynamicArray<GeoPoint>& layer : layers) {
        first.push_back((int)vertex.size());
        for (const GeoPoint& p : layer) vertex.push_back(p);
    }
    int target = (int)vertex.size();
    first.push_back(target);
    vertex.push_back(GeoPoint{{lat, lon}, -1});

    Graph g(target + 1);
    int from = 0;  // lớp trước là các đỉnh [from, first[i])
    for (size_t i = 0; i < first.size(); ++i) {
        int to = i + 1 < first.size() ? first[i + 1] : target + 1;
        bool last = i + 1 == first.size();
        for (int u = from; u < first[i]; ++u)
            for (int v = first[i]; v < to; ++v)
                g.addEdge(u, v, last && !backHome ? 0 : haversine(vertex[(size_t)u].at[0], vertex[(size_t)u].at[1],
                                                                  vertex[(size_t)v].at[0], vertex[(size_t)v].at[1]));
        from = first[i];
    }

    ShortestPath path = dijkstra(g, 0, target);
    Tour tour;
    tour.vertices = g.size();
    tour.edges = g.edgeCount();
    if (path.length < 0) return tour;
    tour.length = path.length;
    for (int v : path.vertices) if (vertex[(size_t)v].id >= 0) tour.stops.push_back(vertex[(size_t)v].id);
    return tour;
}
