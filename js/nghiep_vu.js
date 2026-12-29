// TẦNG NGHIỆP VỤ: nạp & khử trùng, tìm kiếm, gợi ý, thêm/xóa/sửa, hoàn tác, lịch sử, đo hiệu năng.
"use strict";
if (typeof module !== "undefined") Object.assign(globalThis, require("./ctdl.js"));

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
// Quán có mở cửa vào thời điểm { day, minute } không
function isOpenAt(r, { day, minute }) {
  const week = r.week || r.guess; // giờ chính xác, nếu không có thì dùng giờ ước tính
  if (!week) return true;
  const within = (list, m) => list.some(([a, b]) => a <= m && m < b);
  return within(week[day], minute) || within(week[(day + 6) % 7], minute + 1440); // ca mở từ tối hôm trước
}
// Thứ và phút trong ngày theo giờ Việt Nam, kể cả khi máy đặt múi giờ khác
function vietnamNow(date = new Date()) {
  const t = new Date(date.getTime() + 7 * 3600e3);
  return { day: (t.getUTCDay() + 6) % 7, minute: t.getUTCHours() * 60 + t.getUTCMinutes() };
}

// ---------- Ước tính giờ cho quán chưa rõ giờ ----------
// Các chuỗi có nhiều chi nhánh (tên đã bỏ dấu)
const BRANDS = ["highlands", "phuc long", "starbucks", "the coffee house", "trung nguyen", "katinat", "cong ca phe", "kfc", "lotteria",
  "jollibee", "mcdonald", "burger king", "texas chicken", "popeyes", "pizza hut", "domino", "pizza company", "tokyo deli", "baskin robbins"];
const brandOf = (r) => BRANDS.find((b) => ` ${normalize(r.name)} `.includes(` ${b}`));

function median(list) {
  const a = [...list].sort((x, y) => x - y), m = a.length >> 1;
  return a.length % 2 ? a[m] : (a[m - 1] + a[m]) / 2;
}
// Giờ mở, giờ đóng = trung vị của các quán đã biết giờ: ưu tiên cùng chuỗi, không có thì cùng loại món.
class HoursEstimator {
  constructor(items) {
    this.groups = new HashTable(); // "chuỗi:kfc" hoặc "món:Cơm" -> danh sách [giờ mở, giờ đóng]
    for (const r of items) {
      if (!r.week) continue;
      const day = r.week.find((d) => d.length);
      if (!day) continue;
      const span = [Math.min(...day.map((x) => x[0])), Math.max(...day.map((x) => x[1]))];
      for (const key of this._keys(r)) {
        if (!this.groups.has(key)) this.groups.put(key, []);
        this.groups.get(key).push(span);
      }
    }
  }
  _keys(r) { return [brandOf(r) && "chuỗi:" + brandOf(r), "món:" + r.category, "tất cả"].filter(Boolean); }
  guess(r) {
    for (const key of this._keys(r)) {
      const spans = this.groups.get(key) || [];
      if (spans.length < 2) continue;
      const round = (x) => Math.round(x / 30) * 30;
      const open = round(median(spans.map((s) => s[0]))), close = round(median(spans.map((s) => s[1])));
      // Các chi nhánh lệch nhau quá nhiều thì không đại diện được cho cả chuỗi
      const near = spans.filter(([a, b]) => Math.abs(a - open) <= 60 && Math.abs(b - close) <= 60).length;
      if (key.startsWith("chuỗi:") && near * 2 <= spans.length) continue;
      return DAYS.map(() => [[open, close]]);
    }
    return null;
  }
}

// ---------- Quán ăn ----------
// guess: lịch ước tính, chỉ dùng khi chưa có giờ chính xác
function makeRestaurant(d, guess = null) {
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
  // Lịch 7 ngày tính sẵn từ "hours", không ghi ra tệp khi lưu
  Object.defineProperty(r, "week", { value: parseHours(r.hours), enumerable: false });
  Object.defineProperty(r, "guess", { value: r.week ? null : guess, enumerable: false });
  return Object.freeze(r);
}

// ---------- Khử trùng lặp ----------
function editDistance(a, b) { // Levenshtein, quy hoạch động
  let prev = Array.from({ length: b.length + 1 }, (_, j) => j);
  for (let i = 1; i <= a.length; i++) {
    const cur = [i];
    for (let j = 1; j <= b.length; j++)
      cur.push(Math.min(prev[j] + 1, cur[j - 1] + 1, prev[j - 1] + (a[i - 1] === b[j - 1] ? 0 : 1)));
    prev = cur;
  }
  return prev[b.length];
}
function nameWords(name) {
  const w = normalize(name).split(" ").filter(Boolean);
  return w.length > 1 && (w[0] === "quan" || w[0] === "tiem") ? w.slice(1) : w;
}
// Hệ số Dice trên các từ; từ dài được sai lệch 1 ký tự
function nameSimilarity(n1, n2) {
  const a = nameWords(n1), b = nameWords(n2), rest = [...b];
  if (!a.length || !b.length) return 0;
  let common = 0;
  for (const w of a) {
    const i = rest.findIndex((x) => x === w || (Math.min(x.length, w.length) >= 4 && editDistance(x, w) <= 1));
    if (i >= 0) { common++; rest.splice(i, 1); }
  }
  const shorter = Math.min(a.length, b.length);
  if (common === shorter && shorter >= 3) return a.length === b.length ? 1 : 0.95;
  return (2 * common) / (a.length + b.length);
}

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
  // Gộp các bản ghi của cùng một quán: cách nhau dưới 30 m và tên giống nhau.
  // Khác nền tảng: tên giống từ 0,8. Cùng nguồn: phải giống từ 0,95 (một quán bị ghi hai lần).
  // KD-Tree chỉ lấy các quán lân cận để so, nên trung bình O(N·√N) thay vì O(N²).
  static deduplicate(records) {
    const tree = new RestaurantKDTree(), out = [];
    for (const r of records) {
      let best = null, bestSim = 0;
      for (const { r: m } of tree.queryRadius(r.lat, r.lon, 0.03)) {
        const cross = r.platforms.length && m.platforms.length && !r.platforms.some((p) => m.platforms.includes(p));
        const sim = nameSimilarity(r.name, m.name);
        if (sim >= (cross ? 0.8 : 0.95) && sim > bestSim) { best = m; bestSim = sim; }
      }
      if (!best) {
        const copy = { ...r, platforms: [...r.platforms], scores: r.rating === null ? [] : [r.rating] };
        out.push(copy);
        tree.insert(copy);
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
    return out.map(makeRestaurant);
  }
}

// ---------- Gợi ý ngẫu nhiên có trọng số ----------
// Trọng số = điểm² / (1 + khoảng cách). Quán chưa có điểm được tính 3 điểm (mức giữa),
// nên khi chưa ai chấm điểm thì quán càng gần càng dễ trúng.
const rouletteWeight = (f) => Math.max(f.r.rating ?? 3, 0.1) ** 2 / (1 + f.distance);
function rouletteSelect(items, random = Math.random) { // O(n)
  if (!items.length) return null;
  const total = items.reduce((s, f) => s + rouletteWeight(f), 0);
  const spin = random() * total; // vị trí kim dừng trên bánh xe
  let acc = 0;
  for (const f of items) {
    const w = rouletteWeight(f);
    acc += w;
    if (spin < acc) return { ...f, probability: w / total };
  }
  const last = items[items.length - 1];
  return { ...last, probability: rouletteWeight(last) / total };
}

// ---------- Dịch vụ chính ----------
// storage: { get(key) -> object | null, set(key, object) }
class RestaurantService {
  constructor(sources, storage) {
    this.sources = sources;
    this.storage = storage;
    this.undoStack = new HistoryStack();
    this.history = new LinkedList();
    for (const h of storage.get("lich_su") || []) this.history.addFirst(h);
    const saved = storage.get("quan_an");
    this._index(saved ? saved.map(makeRestaurant) : MultiSourceLoader.load(sources).items);
  }
  reset() { // bỏ mọi chỉnh sửa, nạp lại từ nguồn
    this._index(MultiSourceLoader.load(this.sources).items);
    this.undoStack.clear();
    this.storage.set("quan_an", null);
  }
  replaceAll(items) {
    this._index(items);
    this.undoStack.clear();
    this._save();
  }
  _make(d) { // tạo quán, kèm giờ ước tính nếu chưa rõ giờ
    const r = makeRestaurant(d);
    return r.week ? r : makeRestaurant(d, this.estimator.guess(r));
  }
  _index(list) {
    this.estimator = new HoursEstimator(list);
    const items = list.map((r) => this._make(r));
    this.byId = new HashTable();
    this.index = new HashTable(); // "món:Cơm" hoặc "app:GrabFood" -> tập mã quán
    for (const r of items) this._link(r);
    this.tree = new RestaurantKDTree(items);
  }
  _keys(r) { return ["món:" + r.category, ...r.platforms.map((p) => "app:" + p)]; }
  _link(r) {
    this.byId.put(r.id, r);
    for (const k of this._keys(r)) {
      if (!this.index.has(k)) this.index.put(k, new HashTable());
      this.index.get(k).put(r.id, true);
    }
  }
  _put(r) { this._link(r); this.tree.insert(r); }
  _take(r) {
    this.byId.remove(r.id);
    for (const k of this._keys(r)) this.index.get(k).remove(r.id);
    this.tree.remove(r);
  }
  _save() { this.storage.set("quan_an", this.all()); }

  all() { return this.byId.values().sort((a, b) => (a.id < b.id ? -1 : 1)); }
  get(id) { return this.byId.get(id); }

  // KD-Tree lấy quán trong bán kính, bảng băm lọc món / nền tảng, sau đó bỏ các quán
  // đóng cửa tại thời điểm "when" (null = không xét giờ). knownOnly: chỉ lấy quán có nguồn giờ, bỏ quán ước tính.
  search(lat, lon, km, category = "", platform = "", when = null, knownOnly = false) {
    let found = this.tree.queryRadius(lat, lon, km);
    for (const key of [category && "món:" + category, platform && "app:" + platform]) {
      if (!key) continue;
      const ids = this.index.get(key);
      found = ids ? found.filter((f) => ids.has(f.r.id)) : [];
    }
    if (!when) return found;
    const open = found.filter((f) => isOpenAt(f.r, when));
    this.closedCount = found.length - open.length;
    this.guessCount = open.filter((f) => !f.r.week).length;
    return knownOnly ? open.filter((f) => f.r.week) : open;
  }

  add(data) {
    let n = 1;
    while (this.byId.has("U" + n)) n++;
    const r = this._make({ ...data, id: "U" + n });
    this._put(r);
    this.undoStack.push({ kind: "add", r });
    this._save();
    return r;
  }
  remove(id) {
    const r = this.get(id);
    this._take(r);
    this.undoStack.push({ kind: "remove", r });
    this._save();
    return r;
  }
  update(id, data) {
    const old = this.get(id), r = this._make({ ...old, ...data, id });
    this._take(old);
    this._put(r);
    this.undoStack.push({ kind: "update", r: old });
    this._save();
    return r;
  }
  undo() { // LIFO
    const a = this.undoStack.pop();
    if (!a) return null;
    if (a.kind !== "remove") this._take(this.get(a.r.id));
    if (a.kind !== "add") this._put(a.r);
    this._save();
    return { add: "Đã gỡ quán vừa thêm: ", remove: "Đã khôi phục ", update: "Đã trả lại thông tin cũ của " }[a.kind] + a.r.name;
  }

  log(kind, detail) {
    this.history.addFirst({ time: new Date().toLocaleString("vi-VN"), kind, detail });
    this.storage.set("lich_su", this.history.first(100).reverse());
  }
  clearHistory() { this.history.clear(); this.storage.set("lich_su", []); }
}

// ---------- Đo hiệu năng ----------
function linearSearch(items, lat, lon, km) {
  const out = [];
  for (const r of items) {
    const distance = haversine(lat, lon, r.lat, r.lon);
    if (distance <= km) out.push({ distance, r });
  }
  return out;
}
function benchmark(n, queries = 300) {
  const rnd = (half) => (Math.random() * 2 - 1) * half;
  const items = Array.from({ length: n }, (_, i) => ({ id: "R" + i, lat: 10.85 + rnd(0.18), lon: 106.77 + rnd(0.18), rating: 4 }));
  const points = Array.from({ length: queries }, () => [10.85 + rnd(0.12), 106.77 + rnd(0.12)]);
  const tree = new RestaurantKDTree(items);
  // Chạy nháp cho trình duyệt tối ưu mã trước khi đo
  for (const [a, b] of points) { tree.queryRadius(a, b, 3); linearSearch(items, a, b, 3); }
  let visited = 0, kdCount = 0, liCount = 0;
  let t = performance.now();
  for (const [a, b] of points) { kdCount += tree.queryRadius(a, b, 3).length; visited += tree.visited; }
  const kd = (performance.now() - t) / queries;
  t = performance.now();
  for (const [a, b] of points) liCount += linearSearch(items, a, b, 3).length;
  const linear = (performance.now() - t) / queries;
  if (kdCount !== liCount) throw new Error("Hai cách tìm cho kết quả khác nhau");
  return { n, kd, linear, visited: visited / queries, found: kdCount / queries };
}

if (typeof module !== "undefined")
  module.exports = { normalize, mapCategory, osmCategory, parsePrice, parseHours, isOpenAt, vietnamNow, HoursEstimator, nameSimilarity, makeRestaurant, MultiSourceLoader, rouletteSelect, rouletteWeight, RestaurantService, linearSearch, benchmark };
