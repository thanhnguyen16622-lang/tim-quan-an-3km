// THUẬT TOÁN TÌM KIẾM
//
//   Hàm            Tên                             Độ phức tạp   Dùng ở đâu
//   linearSearch   Tìm kiếm tuần tự                O(n)          mốc để so tốc độ với KD-Tree
//   binarySearch   Tìm kiếm nhị phân               O(log n)      tìm múi trúng của vòng xoay
//   kmpSearch      Tìm chuỗi con (KMP)             O(n + m)      tìm quán theo một phần tên
//
// Các phép tìm kiếm khác nằm ngay trong cấu trúc dữ liệu của chúng:
//   radiusSearch, nearestSearch   trên cây KD-Tree   ctdl/cay_kd_tree.h
//   search                        trên cây AVL       ctdl/cay_avl.h
//   prefixSearch                  trên cây Trie      ctdl/cay_trie.h
//   find                          trên bảng băm      ctdl/bang_bam.h
//   breadthFirstSearch, dijkstra  trên đồ thị        thuat_toan/duyet_do_thi.h
#pragma once
#include "../ctdl/chuoi.h"
#include "../ctdl/mang_dong.h"

// ---------- Tìm kiếm tuần tự (Linear Search) ----------
// Xét lần lượt từng phần tử, trả về vị trí của mọi phần tử thỏa điều kiện. O(n).
template <class T, class Match>
DynamicArray<int> linearSearch(const DynamicArray<T>& a, const Match& match) {
    DynamicArray<int> out;
    for (size_t i = 0; i < a.size(); ++i) if (match(a[i])) out.push_back((int)i);
    return out;
}

// ---------- Tìm kiếm nhị phân (Binary Search) ----------
// Mảng "a" xếp tăng dần. Trả về vị trí đầu tiên có giá trị lớn hơn x (bằng a.size() nếu không có).
// Mỗi bước bỏ được một nửa đoạn cần xét. O(log n).
inline size_t binarySearch(const DynamicArray<double>& a, double x) {
    size_t lo = 0, hi = a.size();
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (a[mid] > x) hi = mid;
        else lo = mid + 1;
    }
    return lo;
}

// ---------- Tìm chuỗi con (Knuth - Morris - Pratt) ----------
// fail[i]: độ dài lớn nhất của đoạn vừa là phần đầu, vừa là phần cuối của mẫu[0..i]
inline DynamicArray<int> kmpTable(const Text& pattern) {
    DynamicArray<int> fail(pattern.size(), 0);
    int k = 0;
    for (size_t i = 1; i < pattern.size(); ++i) {
        while (k > 0 && pattern[i] != pattern[(size_t)k]) k = fail[(size_t)k - 1];
        if (pattern[i] == pattern[(size_t)k]) ++k;
        fail[i] = k;
    }
    return fail;
}
// Vị trí đầu tiên của mẫu trong chuỗi, hoặc -1. Khi lệch ký tự thì dùng bảng "fail" để biết
// giữ lại được bao nhiêu ký tự đã khớp, không phải lùi lại trong chuỗi. O(n + m).
inline int kmpSearch(const Text& text, const Text& pattern, const DynamicArray<int>& fail) {
    if (pattern.empty()) return 0;
    int k = 0;
    for (size_t i = 0; i < text.size(); ++i) {
        while (k > 0 && text[i] != pattern[(size_t)k]) k = fail[(size_t)k - 1];
        if (text[i] == pattern[(size_t)k]) ++k;
        if (k == (int)pattern.size()) return (int)i + 1 - k;
    }
    return -1;
}
inline int kmpSearch(const Text& text, const Text& pattern) { return kmpSearch(text, pattern, kmpTable(pattern)); }
