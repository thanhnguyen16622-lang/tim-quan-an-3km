// Xuất kết quả ra bản đồ HTML tĩnh (Leaflet + OpenStreetMap) và CSV.
#pragma once
#include <cmath>
#include <cstdlib>
#include <string>
#include "../nghiep_vu/dich_vu.h"
#include "../thuat_toan/sap_xep.h"

static const char* const MAP_HEAD = R"HTML(<!DOCTYPE html>
<html lang="vi"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="referrer" content="strict-origin-when-cross-origin">
<title>Quán gần đây</title>
<link rel="stylesheet" href="https://cdnjs.cloudflare.com/ajax/libs/leaflet/1.9.4/leaflet.min.css">
<style>
*{box-sizing:border-box}
body{margin:0;height:100vh;display:flex;font:14px/1.45 "Segoe UI",Roboto,Arial,sans-serif;color:#1d2b26}
#side{width:340px;display:flex;flex-direction:column;border-right:1px solid #d5dcd8}
header{padding:14px 16px;border-bottom:1px solid #d5dcd8}
h1{font-size:18px;margin:0 0 4px} header p{margin:0;color:#52635c}
#pick{margin:12px 16px 0;padding:10px 12px;background:#fff1d6;border-radius:6px}
#legend{padding:10px 16px;display:flex;flex-wrap:wrap;gap:4px 12px;font-size:12px}
.dot{display:inline-block;width:10px;height:10px;border-radius:50%;margin-right:5px}
#list{flex:1;overflow:auto;margin:0;padding:0;list-style:none}
#list button{width:100%;text-align:left;border:0;border-top:1px solid #e8edea;background:none;padding:9px 16px;font:inherit;cursor:pointer}
#list button:hover,#list button:focus-visible{background:#eef5f1}
#list small{color:#52635c;display:block}
#map{flex:1}
.links{display:flex;flex-wrap:wrap;gap:4px 12px;margin-top:6px}
#note{margin:0;padding:10px 16px;border-top:1px solid #d5dcd8;color:#52635c;font-size:12px}
@media(max-width:700px){body{flex-direction:column-reverse}#side{width:100%;height:45%;border:0}}
</style></head><body>
<div id="side"><header><h1 id="title"></h1><p id="sub"></p></header>
<div id="pick" hidden></div><div id="legend"></div><ul id="list"></ul>
<p id="note">Dữ liệu quán: © OpenStreetMap contributors. Giờ có dấu ~ là giờ ước tính.</p></div>
<div id="map"></div>
<script src="https://cdnjs.cloudflare.com/ajax/libs/leaflet/1.9.4/leaflet.min.js"></script>
<script>
const D = )HTML";

static const char* const MAP_TAIL = R"HTML(;
const COLORS = {"Cơm":"#c2410c","Bún/Phở":"#15803d","Đồ uống":"#1d4ed8","Fastfood":"#be123c","Lẩu/Nướng":"#7e22ce","Hải sản":"#0e7490","Món chay":"#4d7c0f","Món nước ngoài":"#c026a3","Ăn vặt/Bánh":"#a16207","Khác":"#475569"};
const $ = id => document.getElementById(id);
const esc = s => String(s).replace(/[&<>"']/g, c => "&#" + c.charCodeAt(0) + ";");
const color = c => COLORS[c] || COLORS["Khác"];
$("title").textContent = D.items.length + " quán trong " + D.radius + " km";
$("sub").textContent = D.filter;
$("legend").innerHTML = [...new Set(D.items.map(r => r.category))].map(c =>
  `<span><i class="dot" style="background:${color(c)}"></i>${esc(c)}</span>`).join("");
const google = (r, app) => "https://www.google.com/search?q=" + encodeURIComponent(r.name + " " + app + " TP.HCM");
const popup = r => `<b>${esc(r.name)}</b><br>${esc(r.category)}${r.rating === null ? "" : `, ${r.rating}/5 điểm`}${r.price ? `, giá ${esc(r.price)}` : ""}<br>` +
  `${r.addr ? esc(r.addr) + "<br>" : ""}Cách ${r.distance} km. Mở cửa: ${esc(r.hours)}${r.src ? `<br>Nguồn giờ: ${esc(r.src)}` : ""}<div class="links">` + [
    ["Chỉ đường", `https://www.google.com/maps/dir/?api=1&destination=${r.lat},${r.lon}`],
    ["ShopeeFood", "https://shopeefood.vn/ho-chi-minh/danh-sach-dia-diem-giao-tan-noi?q=" + encodeURIComponent(r.name)],
    ["GrabFood", google(r, "GrabFood")], ["beFood", google(r, "beFood")]
  ].map(l => `<a href="${esc(l[1])}" target="_blank" rel="noopener">${l[0]}</a>`).join("") + "</div>";
let map = null; const markers = {};
if (window.L) {
  map = L.map("map", {preferCanvas:true}).setView([D.lat, D.lon], 14);
  // Thử lần lượt các nguồn ảnh nền: nguồn nào không tải được thì chuyển sang nguồn kế tiếp.
  // Bắt đầu từ CARTO vì OpenStreetMap có thể từ chối trang mở trực tiếp từ máy (file://).
  const bases = [
    ["CARTO", "https://{s}.basemaps.cartocdn.com/rastertiles/voyager/{z}/{x}/{y}{r}.png", "&copy; OpenStreetMap contributors &copy; CARTO"],
    ["OpenStreetMap", "https://tile.openstreetmap.org/{z}/{x}/{y}.png", "&copy; OpenStreetMap contributors"],
    ["Esri", "https://server.arcgisonline.com/ArcGIS/rest/services/World_Street_Map/MapServer/tile/{z}/{y}/{x}", "Tiles &copy; Esri"]
  ].map(b => [b[0], L.tileLayer(b[1], {maxZoom:19, attribution:b[2]})]);
  L.control.layers(Object.fromEntries(bases)).addTo(map);
  const tryBase = i => {
    const layer = bases[i][1]; let ok = false, errors = 0;
    layer.on("tileload", () => { ok = true; });
    layer.on("tileerror", () => {
      if (ok || ++errors !== 3 || i + 1 === bases.length || !map.hasLayer(layer)) return;
      map.removeLayer(layer); tryBase(i + 1);
    });
    layer.addTo(map);
  };
  tryBase(0);
  const circle = L.circle([D.lat, D.lon], {radius:D.radius*1000, color:"#0f766e", weight:2, fillOpacity:.06}).addTo(map);
  map.fitBounds(circle.getBounds());
  D.items.forEach(r => {
    const chosen = r.id === D.pick;
    markers[r.id] = L.circleMarker([r.lat, r.lon], {radius:chosen?13:7, color:chosen?"#111":"#fff",
      weight:chosen?3:1.5, fillColor:color(r.category), fillOpacity:.95}).addTo(map)
      .bindPopup(() => popup(r));
  });
  L.marker([D.lat, D.lon]).addTo(map).bindPopup("Vị trí của bạn");
} else $("map").textContent = "Không tải được thư viện bản đồ. Hãy kiểm tra kết nối Internet rồi mở lại.";
const show = id => { if (map) { map.setView(markers[id].getLatLng(), 16); markers[id].openPopup(); } };
D.items.forEach(r => {
  const li = document.createElement("li"), b = document.createElement("button");
  b.innerHTML = `<b>${esc(r.name)}</b><small>${esc(r.category)}, cách ${r.distance} km<br>Mở cửa: ${esc(r.hours)}</small>`;
  b.onclick = () => show(r.id); li.append(b); $("list").append(li);
});
const p = D.items.find(r => r.id === D.pick);
if (p) { $("pick").hidden = false; $("pick").innerHTML = `Gợi ý hôm nay: <b>${esc(p.name)}</b>`; show(p.id); }
</script></body></html>
)HTML";

// Danh sách quán kết quả kèm thông tin đầy đủ, xếp từ gần tới xa bằng Merge Sort
inline DynamicArray<Hit> nearestFirst(DynamicArray<Hit> items) {
    mergeSort(items.data(), (int)items.size(), NearerHit());
    return items;
}

inline void exportMap(const std::string& path, double lat, double lon, double radius, const RestaurantService& s,
                      const DynamicArray<Hit>& items, const std::string& filter, const std::string& pickId, int day) {
    Json list = Json::array();
    for (const Hit& h : nearestFirst(items)) {
        const Restaurant& r = s.at(h.id);
        Json o = Json::object();
        o.set("id", r.id).set("name", r.name).set("category", r.categoryText())
         .set("lat", r.lat).set("lon", r.lon).set("rating", r.hasRating() ? Json(r.rating) : Json())
         .set("addr", r.addr).set("hours", hoursText(r, day)).set("src", r.week.known ? r.hoursSrc : "")
         .set("distance", std::floor(h.distance * 100 + 0.5) / 100)
         .set("price", r.priceText());
        list.items.push_back(o);
    }
    Json data = Json::object();
    data.set("lat", lat).set("lon", lon).set("radius", radius)
        .set("filter", filter).set("pick", pickId).set("items", list);
    // Đổi '<' thành mã unicode để tên quán chứa thẻ HTML không làm hỏng trang
    std::string safe;
    for (char c : data.dump()) {
        if (c == '<') safe += "\\u003c";
        else safe += c;
    }
    saveText(path, MAP_HEAD + safe + MAP_TAIL);
}

inline std::string csvCell(const std::string& s) {
    std::string out = "\"";
    for (char c : s) {
        if (c == '"') out += '"';
        out += c;
    }
    return out + "\"";
}

inline void exportCsv(const std::string& path, const RestaurantService& s, const DynamicArray<Hit>& items, int day) {
    // BOM ở đầu tệp để Excel hiển thị đúng tiếng Việt
    std::string t = "\xEF\xBB\xBF" "Mã,Tên quán,Loại món,Khoảng cách (km),Điểm,Giá từ,Giá đến,Giờ mở cửa hôm nay,Địa chỉ,Nền tảng,Vĩ độ,Kinh độ\r\n";
    for (const Hit& h : nearestFirst(items)) {
        const Restaurant& r = s.at(h.id);
        char d[32];
        std::snprintf(d, sizeof d, "%.3f", h.distance);
        t += r.id + "," + csvCell(r.name) + "," + csvCell(r.categoryText()) + "," + d + "," +
             (r.hasRating() ? Json::numberText(r.rating) : "") + "," +
             (r.priceMax ? std::to_string(r.priceMin) + "," + std::to_string(r.priceMax) : ",") + "," +
             csvCell(hoursText(r, day)) + "," + csvCell(r.addr) + "," + csvCell(r.platformText("; ")) + "," +
             Json::numberText(r.lat) + "," + Json::numberText(r.lon) + "\r\n";
    }
    saveText(path, t);
}

// Mở tệp bằng trình duyệt mặc định (đường dẫn cố định, tính từ thư mục chương trình)
inline void openMap() {
#if defined(_WIN32)
    int rc = std::system("start \"\" \"output\\ban_do_quan_an.html\"");
#elif defined(__APPLE__)
    int rc = std::system("open output/ban_do_quan_an.html");
#else
    int rc = std::system("xdg-open output/ban_do_quan_an.html >/dev/null 2>&1");
#endif
    (void)rc;
}
