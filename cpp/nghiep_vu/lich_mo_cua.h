// Lịch mở cửa trong tuần của một quán.
#pragma once
#include "../ctdl/mang_dong.h"

// Một ca mở cửa: từ phút "open" tới trước phút "close", tính từ 0 giờ.
// Đóng sau nửa đêm thì close > 1440.
struct TimeRange {
    int open, close;
};

// Thời điểm trong tuần: thứ Hai = 0 ... Chủ nhật = 6, phút từ 0 đến 1439
struct When {
    int day, minute;
};

struct Week {
    bool known;  // false: chưa rõ giờ
    DynamicArray<TimeRange> days[7];

    Week() : known(false) {}
    explicit Week(const TimeRange& everyDay) : known(true) {
        for (DynamicArray<TimeRange>& d : days) d.push_back(everyDay);
    }

    bool isOpenAt(const When& t) const {
        return !known || within(days[t.day], t.minute) ||
               within(days[(t.day + 6) % 7], t.minute + 1440);  // ca mở từ tối hôm trước
    }

    // Giờ mở sớm nhất và đóng muộn nhất của ngày đầu tiên có mở cửa; close = 0 nếu nghỉ cả tuần
    TimeRange span() const {
        for (const DynamicArray<TimeRange>& d : days) {
            if (d.empty()) continue;
            TimeRange s = d[0];
            for (const TimeRange& r : d) {
                if (r.open < s.open) s.open = r.open;
                if (r.close > s.close) s.close = r.close;
            }
            return s;
        }
        return TimeRange{0, 0};
    }

private:
    static bool within(const DynamicArray<TimeRange>& ranges, int minute) {
        for (const TimeRange& r : ranges) if (r.open <= minute && minute < r.close) return true;
        return false;
    }
};
