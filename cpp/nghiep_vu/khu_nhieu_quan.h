// KHU NHIỀU QUÁN: những nơi có nhiều quán nằm sát nhau, tới đó rồi chọn cũng được.
//
// Đồ thị: mỗi quán là một đỉnh, hai quán cách nhau không quá "gapKm" thì có cạnh nối.
// Mỗi thành phần liên thông (tìm bằng BFS) là một khu. KD-Tree giúp tìm nhanh các quán lân cận để nối cạnh.
#pragma once
#include "../ctdl/cay_kd_tree.h"
#include "../thuat_toan/duyet_do_thi.h"

struct Area {
    DynamicArray<int> places;  // các quán trong khu
    double lat, lon;           // tâm khu
    double radius;             // khoảng cách (km) từ tâm tới quán xa nhất
    int middle;                // quán gần tâm nhất
};
struct BiggerArea {
    bool operator()(const Area& a, const Area& b) const { return a.places.size() > b.places.size(); }
};

// Các khu có từ minPlaces quán trở lên, khu nhiều quán xếp trước
inline DynamicArray<Area> findAreas(const DynamicArray<GeoPoint>& points, double gapKm, size_t minPlaces) {
    DynamicArray<GeoPoint> numbered = points;  // trong cây, id là số thứ tự đỉnh
    for (size_t i = 0; i < numbered.size(); ++i) numbered[i].id = (int)i;
    KDTree tree;
    tree.build(numbered);

    Graph g((int)points.size());
    for (size_t i = 0; i < points.size(); ++i)
        for (const Hit& h : tree.radiusSearch(points[i].at[0], points[i].at[1], gapKm))
            if (h.id != (int)i) g.addEdge((int)i, h.id, h.distance);

    DynamicArray<Area> areas;
    DynamicArray<bool> visited(points.size(), false);
    for (size_t i = 0; i < points.size(); ++i) {
        if (visited[i]) continue;
        DynamicArray<int> group = breadthFirstSearch(g, (int)i, visited);
        if (group.size() < minPlaces) continue;
        Area a;
        a.lat = a.lon = a.radius = 0;
        for (int v : group) {
            a.lat += points[(size_t)v].at[0] / (double)group.size();
            a.lon += points[(size_t)v].at[1] / (double)group.size();
            a.places.push_back(points[(size_t)v].id);
        }
        double nearest = 1e300;
        a.middle = -1;
        for (int v : group) {
            double d = haversine(a.lat, a.lon, points[(size_t)v].at[0], points[(size_t)v].at[1]);
            a.radius = larger(a.radius, d);
            if (d < nearest) { nearest = d; a.middle = points[(size_t)v].id; }
        }
        areas.push_back(a);
    }
    mergeSort(areas.data(), (int)areas.size(), BiggerArea());  // ổn định: khu bằng nhau giữ nguyên thứ tự
    return areas;
}
