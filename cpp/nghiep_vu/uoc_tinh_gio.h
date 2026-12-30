// ƯỚC TÍNH GIỜ MỞ CỬA cho quán chưa rõ giờ.
// Giờ mở, giờ đóng = trung vị của các quán đã biết giờ: ưu tiên cùng chuỗi, không có thì cùng loại món.
// Dùng: bảng băm để gom nhóm, KMP để nhận ra tên chuỗi, Quickselect để lấy trung vị.
#pragma once
#include "../ctdl/bang_bam.h"
#include "../thuat_toan/sap_xep.h"
#include "../thuat_toan/tim_kiem.h"
#include "../thuat_toan/toan_hoc.h"
#include "danh_muc.h"
#include "lich_mo_cua.h"

class HoursEstimator {
public:
    // Ghi nhận lịch của một quán đã biết giờ. name: tên đã bỏ dấu, viết thường.
    void learn(const Text& name, int category, const Week& week) {
        TimeRange span = week.span();
        if (span.close == 0) return;
        for (const Text& key : keys(name, category)) groups_.findOrAdd(key).push_back(span);
    }

    // Giờ ước tính, hoặc lịch "chưa rõ" nếu không đủ dữ liệu
    Week guess(const Text& name, int category) const {
        DynamicArray<Text> order = keys(name, category);
        for (size_t k = 0; k < order.size(); ++k) {
            const DynamicArray<TimeRange>* spans = groups_.find(order[k]);
            if (!spans || spans->size() < 2) continue;
            DynamicArray<int> opens, closes;
            for (const TimeRange& s : *spans) { opens.push_back(s.open); closes.push_back(s.close); }
            TimeRange span = {round30(median(opens)), round30(median(closes))};
            // Các chi nhánh lệch nhau quá nhiều thì không đại diện được cho cả chuỗi
            bool isBrand = order.size() == 3 && k == 0;
            if (isBrand && 2 * countNear(*spans, span) <= (int)spans->size()) continue;
            return Week(span);
        }
        return Week();
    }

    void clear() { groups_.clear(); }

private:
    HashTable<Text, DynamicArray<TimeRange>> groups_;

    // Các nhóm của một quán, từ hẹp tới rộng: cùng chuỗi, cùng loại món, tất cả
    static DynamicArray<Text> keys(const Text& name, int category) {
        DynamicArray<Text> out;
        Text spaced = Text(" ") + name;
        for (int i = 0; i < BRAND_COUNT; ++i) {
            if (kmpSearch(spaced, Text(" ") + brandName(i)) < 0) continue;
            out.push_back(Text("chuoi:") + brandName(i));
            break;
        }
        out.push_back(Text("mon:") + categoryName(category));
        out.push_back("tat ca");
        return out;
    }
    static int round30(double minutes) { return (int)floor(minutes / 30 + 0.5) * 30; }
    static int countNear(const DynamicArray<TimeRange>& spans, const TimeRange& t) {
        int n = 0;
        for (const TimeRange& s : spans) n += fabs(s.open - t.open) <= 60 && fabs(s.close - t.close) <= 60;
        return n;
    }
};
