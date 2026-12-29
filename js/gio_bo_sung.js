// GIỜ MỞ CỬA BỔ SUNG cho các quán OpenStreetMap chưa ghi giờ, tra ngày 30/12/2026.
// Mỗi dòng: mã quán: [giờ mở cửa, nguồn]. Đã đối chiếu tên và địa chỉ/khu vực trước khi ghi.
// Muốn thêm quán: chép một dòng, thay mã quán, giờ và nguồn (ví dụ "gọi điện cho quán 02/01/2027").
const GIO_BO_SUNG = {
  n2071459859: ["06:30-22:00", "zalopay.vn"], // Cà Phê Amy, 22 Khổng Tử
  n4958889875: ["07:00-22:00", "zalopay.vn"], // Cà Phê Pha Kê, 9 Khổng Tử
  n10215649395: ["07:00-22:00", "zalopay.vn"], // GHILL Coffee, 783 Kha Vạn Cân
  n10215649387: ["07:00-21:00", "zalopay.vn"], // The Coffee House, 66E Hoàng Diệu 2
  n2139740546: ["08:00-22:00", "nhanvipcoffee.com.vn"], // Vườn Yêu, 2 Chu Văn An
  n6345474885: ["07:00-22:00", "top10tphcm.com"], // Ngôi Nhà Gỗ, 563-565 Kha Vạn Cân
  n5532623023: ["07:00-22:30", "top10tphcm.com"], // Cà Phê Ấn Tượng, Bình Thọ
  n10195748692: ["07:00-22:00", "top10tphcm.com"], // Panda Coffee & Tea, Linh Chiểu
  n11811327342: ["06:00-23:00", "top10tphcm.com"], // Feel Coffee & Tea Express, ĐH Nông Lâm
  n10240043709: ["06:30-21:00", "kienthucanchay.com"], // Quán chay Vọng Cát, 1 Nguyễn Văn Bá
  n9587493570: ["10:00-23:00", "mia.vn"], // Nhà hàng Sesan, 14 Einstein
  n9593946649: ["10:00-23:00", "4sv.vn"], // Quán Hoa Viên 102, 39/79C đường 102
  n6346506385: ["09:00-22:30", "pasgo.vn"], // Quán Lúa, 19A đường 182
  n10215649363: ["07:00-23:00", "highlandscoffee.com.vn"], // Highlands, 891 Kha Vạn Cân
  n10294185714: ["07:00-23:00", "highlandscoffee.com.vn"], // Highlands, Co.opXtra Linh Trung
  n10215649399: ["06:00-21:30", "ghiensaigon.com"], // Cơm Tấm Phúc Lộc Thọ, 743-745 Kha Vạn Cân
  n4290152789: ["10:00-22:00", "guidebold.com"], // Domino's, 196 Lê Văn Việt
  n3116282958: ["09:30-21:30", "kfcvietnam.com.vn (giờ giao hàng)"], // KFC, 251 Võ Văn Ngân
  n9593974910: ["10:00-22:00", "bloganchoi.com"], // Nhà hàng Bên Sông, 74/35 đường 27
  n4572599590: ["07:00-21:00", "greensm.com"], // Hiếu Ký Mì Gia, 15 Tô Ngọc Vân
};
if (typeof module !== "undefined") module.exports = GIO_BO_SUNG;
