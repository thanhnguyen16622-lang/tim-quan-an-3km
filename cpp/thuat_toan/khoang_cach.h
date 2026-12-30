// THUẬT TOÁN TÍNH KHOẢNG CÁCH: Haversine và khung chữ nhật bao (Bounding Box)
// Dùng để: tính khoảng cách giữa hai tọa độ GPS, giới hạn vùng tìm trên KD-Tree.
#pragma once
#include "toan_hoc.h"

const double PI = 3.14159265358979323846;
const double EARTH_RADIUS_KM = 6371.0;

inline double toRad(double deg) { return deg * PI / 180.0; }
inline double toDeg(double rad) { return rad * 180.0 / PI; }

// Khoảng cách đường chim bay (km) giữa hai điểm GPS. O(1).
inline double haversine(double lat1, double lon1, double lat2, double lon2) {
    double p1 = toRad(lat1), p2 = toRad(lat2);
    double sLat = sin((p2 - p1) / 2), sLon = sin(toRad(lon2 - lon1) / 2);
    double a = sLat * sLat + cos(p1) * cos(p2) * sLon * sLon;
    return 2 * EARTH_RADIUS_KM * asin(sqrt(smaller(1.0, a)));
}

// Khung chữ nhật chứa trọn hình tròn; low/high[0] là vĩ độ, [1] là kinh độ.
// Không xử lý vùng sát hai cực và kinh tuyến 180 độ (ngoài phạm vi đề tài).
struct BoundingBox {
    double low[2], high[2];

    BoundingBox(double lat, double lon, double radiusKm) {
        double ang = radiusKm / EARTH_RADIUS_KM;
        double dLat = toDeg(ang);
        double ratio = sin(smaller(ang, PI / 2)) / larger(cos(toRad(lat)), 1e-12);
        double dLon = ratio < 1 ? toDeg(asin(ratio)) : 180.0;
        const double eps = 1e-9;  // bù sai số số thực ở biên
        low[0] = lat - dLat - eps;  high[0] = lat + dLat + eps;
        low[1] = lon - dLon - eps;  high[1] = lon + dLon + eps;
    }

    bool contains(const double p[2]) const {
        return low[0] <= p[0] && p[0] <= high[0] && low[1] <= p[1] && p[1] <= high[1];
    }
};
