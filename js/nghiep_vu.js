// TẦNG NGHIỆP VỤ: nạp & khử trùng, tìm kiếm, gợi ý, thêm/xóa/sửa, hoàn tác, lịch sử, đo hiệu năng.
"use strict";
if (typeof module !== "undefined") Object.assign(globalThis, require("./ctdl.js"));

const PLATFORMS = ["GrabFood", "ShopeeFood", "Google Maps"];
const CATEGORIES = ["Cơm", "Bún/Phở", "Đồ uống", "Fastfood", "Lẩu/Nướng", "Ăn vặt", "Khác"];

// ---------- Chuẩn hóa ----------
// "Phở Bò!" -> "pho bo"
function normalize(text) {
  return String(text).toLowerCase().replace(/đ/g, "d").normalize("NFD")
    .replace(/[\u0300-\u036f]/g, "").replace(/[^a-z0-9]+/g, " ").trim();
}

const CATEGORY_RULES = [
  ["Đồ uống", ["tra sua", "ca phe", "cafe", "coffee", "do uong", "drink", "bubble tea", "juice"]],
  ["Fastfood", ["fastfood", "fast food", "ga ran", "burger", "pizza", "hamburger"]],
  ["Lẩu/Nướng", ["lau", "nuong", "hot pot", "hotpot", "barbecue", "bbq"]],
  ["Ăn vặt", ["an vat", "snack", "banh trang", "che", "dessert"]],
  ["Bún/Phở", ["bun", "pho", "noodle", "noodles", "hu tieu", "mi"]],
  ["Cơm", ["com", "rice"]],
];
function mapCategory(raw) {
  const t = ` ${normalize(raw)} `;
  const rule = CATEGORY_RULES.find(([, words]) => words.some((w) => t.includes(` ${w} `)));
  return rule ? rule[0] : "Khác";
}

// "30.000đ - 55.000đ" -> [30000, 55000]
function parsePrice(text) {
  const nums = (String(text || "").match(/\d[\d.,]*/g) || []).map((s) => Number(s.replace(/\D/g, "")));
  return nums.length ? [Math.min(...nums), Math.max(...nums)] : [0, 0];
}

function makeRestaurant(d) {
  const r = {
    id: String(d.id), name: String(d.name ?? "").trim(), category: d.category,
    lat: Number(d.lat), lon: Number(d.lon), rating: Number(d.rating),
    priceMin: Number(d.priceMin || 0), priceMax: Number(d.priceMax || 0), platforms: [...d.platforms],
  };
  if (!r.name) throw new Error("Nhập tên quán");
  if (!CATEGORIES.includes(r.category)) throw new Error("Chọn loại món");
  if (!(Math.abs(r.lat) <= 90) || !(Math.abs(r.lon) <= 180)) throw new Error("Tọa độ không hợp lệ");
  if (!(r.rating >= 0 && r.rating <= 5)) throw new Error("Điểm phải từ 0 đến 5");
  if (!(r.priceMin >= 0) || !(r.priceMax >= r.priceMin)) throw new Error("Giá cao nhất phải lớn hơn hoặc bằng giá thấp nhất");
  if (!r.platforms.length || r.platforms.some((p) => !PLATFORMS.includes(p))) throw new Error("Chọn ít nhất một nền tảng");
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

class MultiSourceLoader {
  static fromGrab(d) {
    const [lo, hi] = parsePrice(d.priceRange);
    return { id: "G" + d.merchantID, name: d.name, category: mapCategory(d.cuisine), lat: d.latlng.latitude,
      lon: d.latlng.longitude, rating: d.rating, priceMin: lo, priceMax: hi, platforms: ["GrabFood"] };
  }
  static fromShopee(d) { // nguồn này chấm theo thang 10
    return { id: "S" + d.delivery_id, name: d.restaurant_name, category: mapCategory(d.category_name), lat: d.position.lat,
      lon: d.position.lng, rating: round1(d.rating_10 / 2), priceMin: d.min_price, priceMax: d.max_price, platforms: ["ShopeeFood"] };
  }
  static fromGmaps(d) {
    const [lo, hi] = parsePrice(d.price_text);
    return { id: "M" + d.place_id, name: d.title, category: mapCategory(d.type), lat: d.location[0],
      lon: d.location[1], rating: d.stars, priceMin: lo, priceMax: hi, platforms: ["Google Maps"] };
  }
  static load({ grab, shopee, gmaps }) {
    const records = [], errors = [];
    for (const [rows, convert] of [[grab, this.fromGrab], [shopee, this.fromShopee], [gmaps, this.fromGmaps]])
      rows.forEach((row, i) => {
        try { records.push(makeRestaurant(convert(row))); }
        catch (e) { errors.push(`Bản ghi ${i + 1}: ${e.message}`); }
      });
    return { records: records.length, errors, items: this.deduplicate(records) };
  }
  // Gộp quán ở các nền tảng khác nhau nếu cách < 30 m và tên giống >= 0,8. O(N²)
  static deduplicate(records) {
    const out = [];
    for (const r of records) {
      let best = null, bestSim = 0;
      for (const m of out) {
        if (Math.abs(r.lat - m.lat) > 0.03 / 111) continue; // loại nhanh
        if (r.platforms.some((p) => m.platforms.includes(p))) continue;
        if (haversine(r.lat, r.lon, m.lat, m.lon) >= 0.03) continue;
        const sim = nameSimilarity(r.name, m.name);
        if (sim >= 0.8 && sim > bestSim) { best = m; bestSim = sim; }
      }
      if (!best) { out.push({ ...r, platforms: [...r.platforms], scores: [r.rating] }); continue; }
      best.platforms.push(...r.platforms);
      best.scores.push(r.rating);
      best.rating = round1(best.scores.reduce((s, x) => s + x, 0) / best.scores.length);
      if (best.category === "Khác") best.category = r.category;
      if (r.priceMax > 0) {
        best.priceMin = best.priceMax ? Math.min(best.priceMin, r.priceMin) : r.priceMin;
        best.priceMax = Math.max(best.priceMax, r.priceMax);
      }
    }
    return out.map(makeRestaurant);
  }
}

// ---------- Gợi ý ngẫu nhiên có trọng số ----------
const rouletteWeight = (f) => Math.max(f.r.rating, 0.1) ** 2 / (1 + f.distance);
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
    if (saved) this._index(saved.map(makeRestaurant));
    else this.reset();
  }
  reset() { // nạp lại từ 3 nguồn
    this.replaceAll(MultiSourceLoader.load(this.sources).items);
  }
  replaceAll(items) {
    this._index(items);
    this.undoStack.clear();
    this._save();
  }
  _index(items) {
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

  // KD-Tree lấy quán trong bán kính, bảng băm lọc món / nền tảng
  search(lat, lon, km, category = "", platform = "") {
    let found = this.tree.queryRadius(lat, lon, km);
    for (const key of [category && "món:" + category, platform && "app:" + platform]) {
      if (!key) continue;
      const ids = this.index.get(key);
      found = ids ? found.filter((f) => ids.has(f.r.id)) : [];
    }
    return found;
  }

  add(data) {
    let n = 1;
    while (this.byId.has("U" + n)) n++;
    const r = makeRestaurant({ ...data, id: "U" + n });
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
    const old = this.get(id), r = makeRestaurant({ ...old, ...data, id });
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
  module.exports = { normalize, mapCategory, parsePrice, nameSimilarity, makeRestaurant, MultiSourceLoader, rouletteSelect, rouletteWeight, RestaurantService, linearSearch, benchmark };
