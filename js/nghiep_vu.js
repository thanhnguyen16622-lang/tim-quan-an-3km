// TẦNG NGHIỆP VỤ: đọc và chuẩn hóa dữ liệu quán, giao việc tính toán cho lõi C++, lưu dữ liệu, ghi lịch sử.
// Tìm kiếm, sắp xếp, khử trùng, ước tính giờ, đồ thị đều chạy trong C++ (thư mục cpp).
"use strict";
if (typeof module !== "undefined") Object.assign(globalThis, require("./loi_cpp.js"));

const PLATFORMS = ["GrabFood", "ShopeeFood", "beFood", "Google Maps"];
const CATEGORIES = ["Cơm", "Bún/Phở", "Đồ uống", "Fastfood", "Lẩu/Nướng", "Hải sản", "Món chay", "Món nước ngoài", "Ăn vặt/Bánh", "Khác"];

// ---------- Chuẩn hóa ----------
// "Phở Bò!" -> "pho bo"
function normalize(text) {
  return String(text).toLowerCase().replace(/đ/g, "d").normalize("NFD")
    .replace(/[\u0300-\u036f]/g, "").replace(/[^a-z0-9]+/g, " ").trim();
}

// Từ khóa nhận biết loại món, xét theo thứ tự từ trên xuống
const CATEGORY_RULES = [
  ["Khác", ["căn tin", "căng tin", "canteen", "nhà ăn", "cháo"]],
  ["Món chay", ["chay", "vegetarian", "vegan", "plant-based"]],
  ["Đồ uống", ["trà sữa", "trà chanh", "trà đào", "tiệm trà", "cà phê", "cafe", "café", "coffee", "coffee shop", "đồ uống", "drink", "tea", "bubble tea", "juice", "smoothie", "sinh tố", "nước ép"]],
  ["Fastfood", ["fastfood", "fast food", "gà rán", "burger", "hamburger", "pizza", "pizzeria", "kfc", "lotteria", "jollibee", "mcdonald's", "popeyes", "sandwich", "fried chicken", "chicken"]],
  ["Ăn vặt/Bánh", ["bánh mì"]],
  ["Bún/Phở", ["bún", "phở", "mì", "miến", "hủ tiếu", "hủ tíu", "bánh canh", "noodle", "noodles"]],
  ["Lẩu/Nướng", ["kichi", "shabu", "gogi", "lẩu", "nướng", "hot pot", "hotpot", "barbecue", "bbq", "grill"]],
  ["Hải sản", ["hải sản", "ốc", "cua", "ghẹ", "seafood", "fish"]],
  ["Cơm", ["cơm", "rice"]],
  ["Món nước ngoài", ["thaiexpress", "kimbap", "ippudo", "dim sum", "dimsum", "seoul", "daegu", "japanese", "sushi", "ramen", "korean", "chinese", "cantonese", "taiwanese", "thai", "indian", "italian", "pasta", "french", "american", "mexican", "western", "german", "mediterranean", "international", "steak", "steak house", "beef bowl", "bistro"]],
  ["Ăn vặt/Bánh", ["ăn vặt", "snack", "bánh", "chè", "kem", "bakery", "cake", "dessert", "ice cream", "dairy queen", "baskin robbins", "swensen's", "crepe", "pancake"]],
];
const PLAIN_SKIP = ["mi", "che", "oc"]; // bỏ dấu xong dễ nhầm với từ khác
const words = (t) => ` ${t.toLowerCase().normalize("NFC").replace(/[_;,./()\-–|&"“”]+/g, " ").replace(/\s+/g, " ").trim()} `;
function mapCategory(raw) {
  const text = words(String(raw || ""));
  // Tên có dấu thì so có dấu, để "Phố" không bị hiểu thành "Phở"
  const plain = normalize(text) === text.replace(/[^a-z0-9]+/g, " ").trim();
  const flat = ` ${normalize(text)} `;
  const hit = (w) => text.includes(words(w)) ||
    (plain && !PLAIN_SKIP.includes(normalize(w)) && flat.includes(` ${normalize(w)} `));
  const rule = CATEGORY_RULES.find(([, list]) => list.some(hit));
  return rule ? rule[0] : "";
}
// Quán từ OpenStreetMap (mapCategory trả về "" khi không nhận ra): xét tên quán, rồi loại món được ghi, rồi loại địa điểm
function osmCategory(d) {
  for (const text of [d.name, d.cuisine]) {
    const c = mapCategory(text);
    if (c) return c;
  }
  return { cafe: "Đồ uống", fast_food: "Fastfood", ice_cream: "Ăn vặt/Bánh", bakery: "Ăn vặt/Bánh" }[d.amenity] || "Khác";
}

// "30.000đ - 55.000đ" -> [30000, 55000]
function parsePrice(text) {
  const nums = (String(text || "").match(/\d[\d.,]*/g) || []).map((s) => Number(s.replace(/\D/g, "")));
  return nums.length ? [Math.min(...nums), Math.max(...nums)] : [0, 0];
}

// ---------- Giờ mở cửa ----------
const DAYS = ["mo", "tu", "we", "th", "fr", "sa", "su"]; // thứ Hai = 0 ... Chủ nhật = 6

// "Mo-Fr" -> [0,1,2,3,4]; "Fr-Mo" -> [4,5,6,0]; "Sa,Su" -> [5,6]
function parseDays(text) {
  const out = [];
  for (const part of text.split(",").filter(Boolean)) {
    const [a, b = a] = part.split("-").map((d) => DAYS.indexOf(d));
    for (let d = a; ; d = (d + 1) % 7) { out.push(d); if (d === b) break; }
  }
  return out;
}
// Đọc giờ mở cửa dạng "Mo-Fr 07:00-14:00,16:00-21:00; Sa,Su 08:00-22:00", "07:00-22:00" hoặc "24/7".
// Trả về lịch 7 ngày, mỗi ngày là các khoảng [phút mở, phút đóng]; đóng sau nửa đêm thì phút đóng > 1440.
// Không đọc được thì trả về null (chưa rõ giờ).
function parseHours(text) {
  let t = String(text || "").toLowerCase().trim();
  if (!t) return null;
  if (t === "24/7") return DAYS.map(() => [[0, 1440]]);
  if ((t.match(/"/g) || []).length > 2) return null;
  t = t.replace(/(open)?\s*"[^"]*"/g, "").replace(/[–—]/g, "-").replace(/&/g, ",")
    .replace(/\b(mo|tu|we|th|fr|sa|su)[a-z]+/g, "$1").replace(/,\s*ph\b|\bph\b,?/g, "")
    .replace(/(\d{1,2})h:?(\d{2})?/g, (_, h, m) => `${h}:${m || "00"}`)
    .replace(/\s*([-,;:])\s*/g, "$1").replace(/\s+/g, " ").replace(/^,|[,;]+$/g, "").trim();
  const day = "(?:mo|tu|we|th|fr|sa|su)", days = `${day}(?:-${day})?(?:,${day}(?:-${day})?)*`;
  const time = "\\d{1,2}:\\d{2}-\\d{1,2}:\\d{2}\\+?", times = `${time}(?:,${time})*`;
  const rule = new RegExp(`^(?:(${days}) ?)?(?:(${times})|(off|closed))(?=$|[;, ])`);
  const week = DAYS.map(() => []);
  for (let replace = true; t;) {
    const m = t.match(rule);
    if (!m) return null;
    const list = m[1] ? parseDays(m[1]) : [0, 1, 2, 3, 4, 5, 6];
    const ranges = (m[2] ? m[2].split(",") : []).map((x) => {
      const [h1, m1, h2, m2] = x.match(/\d+/g).map(Number);
      const open = h1 * 60 + m1, close = h2 * 60 + m2;
      return [open, close > open ? close : close + 1440];
    });
    if (ranges.some(([a, b]) => a >= 1440 || b > 2880)) return null;
    // Sau dấu ";" là luật thay thế, sau dấu "," là luật bổ sung
    for (const d of list) week[d] = replace ? ranges : [...week[d], ...ranges];
    const rest = t.slice(m[0].length);
    replace = rest[0] === ";";
    t = rest.replace(/^[;, ]+/, "");
  }
  return week;
}
// Thứ và phút trong ngày theo giờ Việt Nam, kể cả khi máy đặt múi giờ khác
function vietnamNow(date = new Date()) {
  const t = new Date(date.getTime() + 7 * 3600e3);
  return { day: (t.getUTCDay() + 6) % 7, minute: t.getUTCHours() * 60 + t.getUTCMinutes() };
}

// ---------- Quán ăn ----------
// Kiểm tra và đưa một quán về dạng chuẩn
function makeRestaurant(d) {
  const r = {
    id: String(d.id), name: String(d.name ?? "").trim(), category: d.category,
    lat: Number(d.lat), lon: Number(d.lon),
    rating: d.rating === null || d.rating === undefined || d.rating === "" ? null : Number(d.rating), // null = chưa có điểm
    priceMin: Number(d.priceMin || 0), priceMax: Number(d.priceMax || 0), // 0 = chưa rõ giá
    platforms: [...(d.platforms || [])], hours: String(d.hours || ""), hoursSrc: String(d.hoursSrc || ""), addr: String(d.addr || ""),
  };
  if (!r.name) throw new Error("Nhập tên quán");
  if (!CATEGORIES.includes(r.category)) throw new Error("Chọn loại món");
  if (!(Math.abs(r.lat) <= 90) || !(Math.abs(r.lon) <= 180)) throw new Error("Tọa độ không hợp lệ");
  if (r.rating !== null && !(r.rating >= 0 && r.rating <= 5)) throw new Error("Điểm phải từ 0 đến 5");
  if (!(r.priceMin >= 0) || !(r.priceMax >= r.priceMin)) throw new Error("Giá cao nhất phải lớn hơn hoặc bằng giá thấp nhất");
  if (r.platforms.some((p) => !PLATFORMS.includes(p))) throw new Error("Nền tảng không hợp lệ");
  // Hai thông tin tính ra được, không ghi ra tệp khi lưu:
  // week: lịch 7 ngày đọc từ "hours"; guess: ca mở cửa ước tính [giờ mở, giờ đóng] khi chưa rõ giờ
  Object.defineProperty(r, "week", { value: parseHours(r.hours), enumerable: false });
  Object.defineProperty(r, "guess", { value: null, enumerable: false, writable: true });
  return r;
}
const platformBits = (r) => r.platforms.reduce((bits, p) => bits | (1 << PLATFORMS.indexOf(p)), 0);

// ---------- Nạp dữ liệu nhiều nguồn ----------
const round1 = (x) => Math.round(x * 10) / 10;

// Nạp nhiều nguồn, mỗi nguồn một cấu trúc khác nhau, đưa về cùng một dạng rồi khử trùng lặp.
// Bản này dùng nguồn OpenStreetMap; các bộ chuyển đổi còn lại dành cho dữ liệu nhóm tự thu thập hợp lệ.
// Chuỗi đã ngừng hoạt động nhưng OpenStreetMap chưa xóa (tên đã bỏ dấu):
// Hot & Cold đóng toàn bộ từ 30/6/2025 (Tuổi Trẻ News), Món Huế từ tháng 10/2019 (PLO), Gloria Jean's từ 2017 (Znews).
const CLOSED_CHAINS = ["tra sua hot cold", "nha hang mon hue", "gloria jean s"];
// Mục không phải quán phục vụ khách bên ngoài
const NOT_PUBLIC = [
  "w1360561899", "w1360561900", // "Bếp" và "Phòng khách": hai phòng cách nhau 4 m trong cùng một nhà
  "n12288952801", "n12288965701", // quán nội bộ trong nhà máy Intel
];

class MultiSourceLoader {
  static fromOsm(d) {
    return { id: d.id, name: d.name, category: osmCategory(d), lat: d.lat, lon: d.lon, hours: d.opening_hours, hoursSrc: d.opening_hours ? "OpenStreetMap" : "", addr: d.addr };
  }
  static fromGrab(d) {
    const [lo, hi] = parsePrice(d.priceRange);
    return { id: "G" + d.merchantID, name: d.name, category: mapCategory(d.cuisine) || "Khác", lat: d.latlng.latitude,
      lon: d.latlng.longitude, rating: d.rating, priceMin: lo, priceMax: hi, platforms: ["GrabFood"], hours: d.openingHours };
  }
  static fromShopee(d) { // nguồn này chấm theo thang 10
    return { id: "S" + d.delivery_id, name: d.restaurant_name, category: mapCategory(d.category_name) || "Khác", lat: d.position.lat,
      lon: d.position.lng, rating: round1(d.rating_10 / 2), priceMin: d.min_price, priceMax: d.max_price, platforms: ["ShopeeFood"], hours: d.hours };
  }
  static fromGmaps(d) {
    const [lo, hi] = parsePrice(d.price_text);
    return { id: "M" + d.place_id, name: d.title, category: mapCategory(d.type) || "Khác", lat: d.location[0],
      lon: d.location[1], rating: d.stars, priceMin: lo, priceMax: hi, platforms: ["Google Maps"], hours: d.hours };
  }
  // extraHours: { mã quán: [giờ, nguồn] }, chỉ dùng khi nguồn chính không ghi giờ hoặc ghi không đọc được
  static load({ osm = [], grab = [], shopee = [], gmaps = [], extraHours = {} }) {
    const records = [], errors = [];
    for (const [rows, convert] of [[osm, this.fromOsm], [grab, this.fromGrab], [shopee, this.fromShopee], [gmaps, this.fromGmaps]])
      rows.forEach((row, i) => {
        try {
          let r = makeRestaurant(convert(row));
          if (!r.week && extraHours[r.id]) r = makeRestaurant({ ...r, hours: extraHours[r.id][0], hoursSrc: extraHours[r.id][1] });
          if (!CLOSED_CHAINS.includes(normalize(r.name)) && !NOT_PUBLIC.includes(r.id)) records.push(r);
        }
        catch (e) { errors.push(`Bản ghi ${i + 1}: ${e.message}`); }
      });
    return { records: records.length, errors, items: this.deduplicate(records) };
  }
  // Gộp các bản ghi của cùng một quán (C++ nhận ra bằng KD-Tree, Levenshtein và Dice), giữ thông tin đầy đủ nhất
  static deduplicate(records) {
    cpp.clearLoading();
    const groups = [];
    for (const r of records) {
      const [size] = sendText(normalize(r.name));
      const i = cpp.groupOf(r.lat, r.lon, platformBits(r), size), best = groups[i];
      if (!best) {
        groups.push({ ...r, scores: r.rating === null ? [] : [r.rating] });
        continue;
      }
      best.platforms = [...new Set([...best.platforms, ...r.platforms])];
      if (r.rating !== null) {
        best.scores.push(r.rating);
        best.rating = round1(best.scores.reduce((s, x) => s + x, 0) / best.scores.length);
      }
      if (best.category === "Khác") best.category = r.category;
      if (!best.hours) { best.hours = r.hours; best.hoursSrc = r.hoursSrc; }
      best.addr ||= r.addr;
      if (r.priceMax > 0) {
        best.priceMin = best.priceMax ? Math.min(best.priceMin, r.priceMin) : r.priceMin;
        best.priceMax = Math.max(best.priceMax, r.priceMax);
      }
    }
    return groups.map(makeRestaurant);
  }
}

// ---------- Dịch vụ chính ----------
// storage: { get(key) -> object | null, set(key, object) }
// Mỗi quán có một số thứ tự; C++ trả về số thứ tự, bảng "items" cho biết thông tin đầy đủ của quán đó.
class RestaurantService {
  constructor(sources, storage) {
    this.sources = sources;
    this.storage = storage;
    this.history = (storage.get("lich_su") || []).reverse(); // mới nhất đứng đầu
    const saved = storage.get("quan_an");
    this._index(saved ? saved.map(makeRestaurant) : MultiSourceLoader.load(sources).items);
  }
  reset() { // bỏ mọi chỉnh sửa, nạp lại từ nguồn
    this._index(MultiSourceLoader.load(this.sources).items);
    this.storage.set("quan_an", null);
  }
  replaceAll(items) {
    this._index(items);
    this._save();
  }
  _index(list) {
    this.items = list;
    cpp.clearLoading();
    for (const r of list) if (r.week) { this._draft(r); cpp.learnHours(); }
    for (const r of list) { this._draft(r); cpp.queueDraft(); }
    cpp.buildEngine();
  }
  // Gửi một quán sang C++. Quán chưa rõ giờ thì nhận về giờ ước tính.
  _draft(r) {
    const [codeSize, nameSize] = sendText(r.id, normalize(r.name));
    cpp.draftPlace(r.lat, r.lon, r.rating ?? -1, CATEGORIES.indexOf(r.category), platformBits(r), r.week ? 0 : 1, codeSize, nameSize);
    if (r.week) r.week.forEach((shifts, day) => shifts.forEach(([open, close]) => cpp.draftShift(day, open, close)));
    else if (cpp.guessHours()) {
      r.guess = readNumbers(2);
      for (let day = 0; day < 7; day++) cpp.draftShift(day, ...r.guess);
    }
  }
  _save() { this.storage.set("quan_an", this.all()); }
  _slot(id) { return cpp.findCode(...sendText(id)); } // bảng băm
  // Số thứ tự và khoảng cách mà C++ trả về -> [{ distance, r }]
  _found(count) {
    const a = readNumbers(2 * count);
    return Array.from({ length: count }, (_, i) => ({ distance: a[2 * i + 1], r: this.items[a[2 * i]] }));
  }
  _places(count) { return readNumbers(count).map((i) => this.items[i]); }

  get size() { return cpp.placeCount(); }
  get undoCount() { return cpp.undoCount(); }
  get(id) { return this.items[this._slot(id)]; }

  // ---------- Tìm kiếm ----------
  // filter = { category, platform, when, hours }. when = null: không xét giờ mở cửa.
  // hours = "known": bỏ quán chỉ có giờ ước tính; "guessed": chỉ lấy các quán đó.
  _filter({ category = "", platform = "", when = null, hours = "" } = {}) {
    cpp.setFilter(CATEGORIES.indexOf(category), PLATFORMS.indexOf(platform), when ? when.day : -1, when ? when.minute : 0,
      ["", "known", "guessed"].indexOf(hours));
  }
  search(lat, lon, km, filter) { // trong bán kính
    this._filter(filter);
    const found = this._found(cpp.searchRadius(lat, lon, km));
    this.closedCount = cpp.closedCount();
    this.guessCount = cpp.guessCount();
    this.visited = cpp.visitedCount();
    return found;
  }
  nearest(lat, lon, k, filter) { // K quán gần nhất, không giới hạn bán kính
    this._filter(filter);
    return this._found(cpp.searchNearest(lat, lon, k));
  }
  // Gợi ý tên khi đang gõ: "hig cof" -> Highlands Coffee
  suggest(text, lat, lon, limit) {
    const total = cpp.suggestNames(...sendText(normalize(text)), lat, lon, limit);
    return { total, items: this._found(Math.min(total, limit)) };
  }
  findByText(text) { return this._places(cpp.findText(...sendText(normalize(text)))); } // tên chứa đoạn chữ này, theo A-Z

  // ---------- Sắp xếp ----------
  top(k, by) { return this._found(cpp.topHits(k, by === "rating" ? 1 : 0)); } // K quán đứng đầu của lần search gần nhất
  page(from, count) { return this._places(cpp.listNames(from, count)); }      // theo tên A-Z
  all() { return this.page(0, this.size); }

  // ---------- Vòng xoay ----------
  // Các quán kèm tỉ lệ trúng
  wheel(found) {
    cpp.wheelClear();
    for (const f of found) cpp.wheelAdd(f.r.rating ?? -1, f.distance);
    return found.map((f, i) => ({ ...f, probability: cpp.wheelChance(i) }));
  }
  spin(random = Math.random()) { return cpp.wheelPick(random); } // vị trí quán trúng
  sample(n) { return this._found(cpp.sampleHits(n, Math.floor(Math.random() * 2 ** 52))); }

  // Khoảng cách (km) giữa hai điểm [vĩ độ, kinh độ]
  distance(a, b) { return cpp.distanceKm(...a, ...b); }

  // ---------- Đồ thị ----------
  // Lộ trình ngắn nhất ghé lần lượt mỗi loại món một quán
  tour(lat, lon, km, categories, backHome, filter) {
    this._filter(filter);
    const c = categories.map((x) => CATEGORIES.indexOf(x));
    const count = cpp.planTour(lat, lon, km, c.length, c[0], c[1] ?? 0, c[2] ?? 0, c[3] ?? 0, backHome ? 1 : 0);
    const [length, greedy, vertices, edges, ...stops] = readNumbers(4 + count);
    return { length, greedy, vertices, edges, stops: stops.map((i) => this.items[i]) };
  }
  // Các khu nhiều quán trong kết quả của lần search gần nhất
  areas(gapKm, minPlaces) {
    const count = cpp.findAreas(gapKm, minPlaces), a = readNumbers(5 * count);
    return Array.from({ length: count }, (_, i) => {
      const [places, lat, lon, radius, middle] = a.slice(5 * i, 5 * i + 5);
      return { places, lat, lon, radius, middle: this.items[middle] };
    });
  }
  // Các đường KD-Tree dùng để chia bản đồ
  splitLines(lat, lon, km, depth) {
    const count = cpp.splitLines(lat, lon, km, depth), a = readNumbers(6 * count);
    return Array.from({ length: count }, (_, i) => {
      const [lat1, lon1, lat2, lon2, axis, level] = a.slice(6 * i, 6 * i + 6);
      return { from: [lat1, lon1], to: [lat2, lon2], axis, depth: level };
    });
  }

  // ---------- Thêm, sửa, xóa, hoàn tác ----------
  // Mỗi lần thêm hoặc sửa, C++ cấp số thứ tự mới bằng số quán đang có trong "items"
  add(data) {
    let n = 1;
    while (this._slot("U" + n) >= 0) n++;
    const r = makeRestaurant({ ...data, id: "U" + n });
    this._draft(r);
    this.items[cpp.addDraft()] = r;
    this._save();
    return r;
  }
  update(id, data) {
    const slot = this._slot(id), r = makeRestaurant({ ...this.items[slot], ...data, id });
    this._draft(r);
    this.items[cpp.updateDraft(slot)] = r;
    this._save();
    return r;
  }
  remove(id) {
    const slot = this._slot(id);
    cpp.removePlace(slot);
    this._save();
    return this.items[slot];
  }
  undo() { // ngăn xếp: thao tác sau cùng được hoàn tác trước
    if (!cpp.undoChange()) return null;
    const [restored, dropped] = readNumbers(2).map((i) => this.items[i]);
    this._save();
    if (!restored) return "Đã gỡ quán vừa thêm: " + dropped.name;
    return (dropped ? "Đã trả lại thông tin cũ của " : "Đã khôi phục ") + restored.name;
  }

  // ---------- Lịch sử ----------
  log(kind, detail) {
    this.history = [{ time: new Date().toLocaleString("vi-VN"), kind, detail }, ...this.history].slice(0, 100);
    this.storage.set("lich_su", [...this.history].reverse()); // tệp lưu từ cũ đến mới
  }
  clearHistory() { this.history = []; this.storage.set("lich_su", []); }
}

if (typeof module !== "undefined")
  module.exports = { PLATFORMS, CATEGORIES, normalize, mapCategory, osmCategory, parsePrice, parseHours, vietnamNow, makeRestaurant, MultiSourceLoader, RestaurantService };
