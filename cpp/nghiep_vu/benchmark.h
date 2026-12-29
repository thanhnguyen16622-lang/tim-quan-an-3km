// Đo thời gian truy vấn: KD-Tree so với tìm kiếm tuần tự O(N).
#pragma once
#include <chrono>
#include <cstdio>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>
#include "../ctdl/kd_tree.h"
#include "json.h"

inline std::vector<Found> linearSearch(const std::vector<RestaurantPtr>& items, double lat, double lon, double radius) {
    std::vector<Found> out;
    for (const auto& r : items) {
        double d = haversine(lat, lon, r->lat, r->lon);
        if (d <= radius) out.push_back(Found{d, r});
    }
    return out;
}

inline std::set<std::string> idSetOf(const std::vector<Found>& v) {
    std::set<std::string> s;
    for (const auto& f : v) s.insert(f.r->id);
    return s;
}

inline void runBenchmark(const std::string& savePath) {
    typedef std::chrono::steady_clock Clock;
    auto us = [](Clock::duration d) { return std::chrono::duration<double, std::micro>(d).count(); };
    const int sizes[] = {1000, 2000, 5000, 10000}, QUERIES = 200;
    const double RADIUS = 3, LAT = 10.85, LON = 106.77;
    std::mt19937 rng(42);
    std::uniform_real_distribution<double> area(-0.18, 0.18), center(-0.12, 0.12);
    std::string csv = "\xEF\xBB\xBF" "N,Dựng cây (us),KD-Tree (us),Tuần tự (us),Nhanh hơn (lần),Nút thăm TB,Kết quả TB\r\n";
    std::printf("\nBán kính 3 km, trung bình %d truy vấn, vùng khoảng 40 x 40 km (us = micro giây)\n", QUERIES);
    std::printf("     N | Dựng cây us | KD-Tree us | Tuần tự us | Nhanh hơn | Nút thăm | Kết quả k\n");
    for (int n : sizes) {
        std::vector<RestaurantPtr> items;
        for (int i = 0; i < n; ++i) {
            Restaurant r;
            r.id = "R" + std::to_string(i);
            r.name = "Quán " + std::to_string(i);
            r.lat = LAT + area(rng);
            r.lon = LON + area(rng);
            r.rating = 4;
            items.push_back(std::make_shared<const Restaurant>(r));
        }
        RestaurantKDTree tree;
        Clock::time_point t = Clock::now();
        tree.build(items);
        double build = us(Clock::now() - t), kd = 0, li = 0, visited = 0, found = 0;
        for (int q = 0; q < QUERIES; ++q) {
            double lat = LAT + center(rng), lon = LON + center(rng);
            t = Clock::now();
            std::vector<Found> a = tree.queryRadius(lat, lon, RADIUS);
            kd += us(Clock::now() - t);
            t = Clock::now();
            std::vector<Found> b = linearSearch(items, lat, lon, RADIUS);
            li += us(Clock::now() - t);
            if (idSetOf(a) != idSetOf(b)) throw std::runtime_error("Hai cách tìm cho kết quả khác nhau");
            visited += (double)tree.visited;
            found += (double)a.size();
        }
        kd /= QUERIES; li /= QUERIES; visited /= QUERIES; found /= QUERIES;
        std::printf("%6d | %11.1f | %10.2f | %10.2f | %8.1fx | %8.1f | %9.1f\n", n, build, kd, li, li / kd, visited, found);
        char row[160];
        std::snprintf(row, sizeof row, "%d,%.1f,%.2f,%.2f,%.1f,%.1f,%.1f\r\n", n, build, kd, li, li / kd, visited, found);
        csv += row;
    }
    std::fflush(stdout);
    saveText(savePath, csv);
}
