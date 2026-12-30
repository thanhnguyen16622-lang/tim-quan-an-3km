// Danh mục loại món và nền tảng giao món, dùng chung cho Console và trang web.
#pragma once
#include "../ctdl/chuoi.h"

const int CATEGORY_COUNT = 10, PLATFORM_COUNT = 4;

// Tên loại món theo số thứ tự
inline const char* categoryName(int i) {
    static const char* const names[CATEGORY_COUNT] = {"Cơm", "Bún/Phở", "Đồ uống", "Fastfood", "Lẩu/Nướng", "Hải sản",
                                                      "Món chay", "Món nước ngoài", "Ăn vặt/Bánh", "Khác"};
    return names[i];
}
inline const char* platformName(int i) {
    static const char* const names[PLATFORM_COUNT] = {"GrabFood", "ShopeeFood", "beFood", "Google Maps"};
    return names[i];
}

// Số thứ tự của loại món, nền tảng theo tên; -1 nếu không có
inline int categoryIndex(const Text& name) {
    for (int i = 0; i < CATEGORY_COUNT; ++i) if (name == categoryName(i)) return i;
    return -1;
}
inline int platformIndex(const Text& name) {
    for (int i = 0; i < PLATFORM_COUNT; ++i) if (name == platformName(i)) return i;
    return -1;
}

// Các chuỗi có nhiều chi nhánh (tên đã bỏ dấu), dùng khi ước tính giờ mở cửa
const int BRAND_COUNT = 19;
inline const char* brandName(int i) {
    static const char* const names[BRAND_COUNT] = {
        "highlands", "phuc long", "starbucks", "the coffee house", "trung nguyen", "katinat", "cong ca phe", "kfc",
        "lotteria", "jollibee", "mcdonald", "burger king", "texas chicken", "popeyes", "pizza hut", "domino",
        "pizza company", "tokyo deli", "baskin robbins"};
    return names[i];
}
