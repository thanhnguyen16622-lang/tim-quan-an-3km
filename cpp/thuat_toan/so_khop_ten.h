// THUẬT TOÁN SO KHỚP TÊN QUÁN: Levenshtein (quy hoạch động) và hệ số Dice
// Dùng để: nhận ra hai bản ghi của cùng một quán dù tên viết hơi khác nhau.
// Tên đưa vào phải đã bỏ dấu và viết thường: "com tam co ba".
#pragma once
#include "../ctdl/chuoi.h"
#include "../ctdl/mang_dong.h"

// Khoảng cách Levenshtein: số lần thêm, xóa, thay ký tự ít nhất để biến a thành b.
// Quy hoạch động, chỉ giữ hai hàng của bảng. O(|a| * |b|).
inline int editDistance(const Text& a, const Text& b) {
    DynamicArray<int> prev(b.size() + 1, 0), cur(b.size() + 1, 0);
    for (size_t j = 0; j <= b.size(); ++j) prev[j] = (int)j;
    for (size_t i = 1; i <= a.size(); ++i) {
        cur[0] = (int)i;
        for (size_t j = 1; j <= b.size(); ++j) {
            int best = prev[j - 1] + (a[i - 1] != b[j - 1]);   // thay hoặc giữ nguyên
            if (prev[j] + 1 < best) best = prev[j] + 1;        // xóa
            if (cur[j - 1] + 1 < best) best = cur[j - 1] + 1;  // thêm
            cur[j] = best;
        }
        prev.swap(cur);
    }
    return prev[b.size()];
}

// Các từ trong tên, bỏ từ chung ở đầu: "quan pho bo" -> pho, bo
inline DynamicArray<Text> nameWords(const Text& name) {
    DynamicArray<Text> w = splitWords(name);
    if (w.size() > 1 && (w[0] == Text("quan") || w[0] == Text("tiem"))) w.removeAt(0);
    return w;
}

// Độ giống nhau 0..1: hệ số Dice trên các từ, từ dài được sai lệch 1 ký tự.
// So theo từ (không theo ký tự) để "quan com a" và "quan com b" không bị gộp.
inline double nameSimilarity(const Text& n1, const Text& n2) {
    DynamicArray<Text> a = nameWords(n1), rest = nameWords(n2);
    if (a.empty() || rest.empty()) return 0;
    size_t na = a.size(), nb = rest.size(), common = 0;
    for (const Text& w : a) {
        for (size_t i = 0; i < rest.size(); ++i) {
            bool same = w == rest[i] || (w.size() >= 4 && rest[i].size() >= 4 && editDistance(w, rest[i]) <= 1);
            if (!same) continue;
            ++common;
            rest.removeAt(i);
            break;
        }
    }
    // Tên này nằm trọn trong tên kia: "com tam co ba" ~ "com tam co ba thu duc"
    size_t shorter = na < nb ? na : nb;
    if (common == shorter && shorter >= 3) return na == nb ? 1.0 : 0.95;
    return 2.0 * (double)common / (double)(na + nb);
}
