// Chạy: node tests/kiem_thu.js
const assert = require("assert");
const C = require("../js/ctdl.js"), N = require("../js/nghiep_vu.js"), data = require("../js/du_lieu.js");
const ids = (v) => v.map((f) => f.r.id).sort().join();
let ok = 0;
const test = (name, f) => { f(); ok++; console.log("Đạt:", name); };
const R = (id, lat, lon, rating = 4, name = "Quán", platform = "GrabFood") =>
  ({ id, name, category: "Cơm", lat, lon, rating, priceMin: 0, priceMax: 0, platforms: [platform] });

test("KD-Tree khớp duyệt tuần tự khi thêm/xóa, có tọa độ trùng", () => {
  const rnd = (n) => Math.floor(Math.random() * n);
  const mk = (i) => R("T" + i, 10.8 + rnd(11) / 100, 106.7 + rnd(11) / 100);
  const items = Array.from({ length: 300 }, (_, i) => mk(i)), tree = new C.RestaurantKDTree(items);
  for (let i = 300; i < 2300; i++) {
    if (rnd(2)) { items.push(mk(i)); tree.insert(items.at(-1)); }
    else if (items.length) assert(tree.remove(items.splice(rnd(items.length), 1)[0]));
    const q = [10.8 + Math.random() / 10, 106.7 + Math.random() / 10, 3];
    assert.equal(ids(tree.queryRadius(...q)), ids(N.linearSearch(items, ...q)));
    assert.equal(tree.size, items.length);
  }
  items.forEach((r) => assert(tree.remove(r)));
  assert.equal(tree.root, null);
});
test("KD-Tree tự cân bằng khi chèn tăng dần", () => {
  const t = new C.RestaurantKDTree();
  for (let i = 0; i < 2000; i++) t.insert(R("T" + i, i / 1000, i / 1000));
  assert(t.height() < 50);
});
test("Haversine", () => assert(Math.abs(C.haversine(0, 0, 0, 1) - 111.195) < 0.01));
test("Min-Heap và Top-K", () => {
  const a = Array.from({ length: 300 }, () => Math.floor(Math.random() * 50)), h = new C.MinHeap((x, y) => x < y);
  a.forEach((x) => h.push(x));
  assert.deepEqual(a.map(() => h.pop()), [...a].sort((x, y) => x - y));
  const f = [{ distance: 2, r: R("a", 0, 0, 5) }, { distance: 1, r: R("b", 0, 0, 3) }, { distance: 0.5, r: R("c", 0, 0, 4) }];
  assert.deepEqual(C.topK(f, 2).map((x) => x.r.id), ["c", "b"]);
  assert.deepEqual(C.topK(f, 9, "rating").map((x) => x.r.id), ["a", "c", "b"]);
});
test("Bảng băm", () => {
  const h = new C.HashTable(2);
  for (let i = 0; i < 500; i++) h.put("" + i, i);
  h.put("7", -1);
  assert(h.size === 500 && h.get("7") === -1 && h.get("499") === 499 && h.remove("7") && !h.has("7") && !h.remove("7"));
});
test("Chuẩn hóa và so tên", () => {
  assert.equal(N.normalize("  Phở BÒ, Đặc-Biệt! "), "pho bo dac biet");
  assert(N.nameSimilarity("Quán Cơm Tấm Cô Ba", "COM TAM CO BA - Thủ Đức") >= 0.8);
  assert(N.nameSimilarity("Quán Cơm A", "Quán Cơm B") < 0.8);
  assert.deepEqual(N.parsePrice("30.000đ - 55.000đ"), [30000, 55000]);
  assert.equal(N.mapCategory("Fast food restaurant"), "Fastfood");
});
test("Khử trùng: 743 bản ghi còn 450 quán", () => {
  const l = N.MultiSourceLoader.load(data);
  assert.deepEqual([l.records, l.items.length, l.errors.length], [743, 450, 0]);
});
test("Roulette đúng tỉ lệ", () => {
  const f = [{ distance: 0.2, r: R("a", 0, 0, 5) }, { distance: 2.8, r: R("b", 0, 0, 2.5) }];
  let win = 0;
  for (let i = 0; i < 40000; i++) win += N.rouletteSelect(f).r.id === "a";
  const w1 = 25 / 1.2, w2 = 6.25 / 3.8;
  assert(Math.abs(win / 40000 - w1 / (w1 + w2)) < 0.01);
  assert.equal(N.rouletteSelect([]), null);
});
test("Tìm, lọc, sửa, hoàn tác, lưu lại", () => {
  const mem = {}, st = { get: (k) => (mem[k] ? JSON.parse(mem[k]) : null), set: (k, v) => { mem[k] = JSON.stringify(v); } };
  const s = new N.RestaurantService(data, st), before = JSON.stringify(s.all());
  const want = N.linearSearch(s.all(), 10.8506, 106.7719, 3).filter((f) => f.r.category === "Cơm" && f.r.platforms.includes("GrabFood"));
  assert.equal(ids(s.search(10.8506, 106.7719, 3, "Cơm", "GrabFood")), ids(want));
  s.update(s.all()[0].id, { rating: 1, category: "Khác", lat: 10.9 });
  s.add(R("", 10.85, 106.77));
  s.remove(s.all()[5].id);
  assert.equal(JSON.stringify(new N.RestaurantService(data, st).all()), JSON.stringify(s.all()));
  assert(s.undo() && s.undo() && s.undo() && s.undo() === null);
  assert.equal(JSON.stringify(s.all()), before);
  assert.throws(() => s.add(R("", 10.85, 106.77, 9)));
  assert.equal(s.tree.size, 450);
});
test("Vòng xoay dừng đúng múi của quán trúng", () => {
  Object.assign(globalThis, N);
  const W = require("../js/vong_xoay.js");
  const items = Array.from({ length: 10 }, (_, i) => ({ distance: i / 4, r: R("q" + i, 0, 0, 3 + i / 5) }));
  const slices = W.wheelSlices(items);
  assert(Math.abs(slices.at(-1).to - 360) < 1e-9);
  assert.equal(W.spinEase(0), 0);
  assert.equal(W.spinEase(1), 1);
  for (let i = 0; i < 100; i++) assert(W.spinEase((i + 1) / 100) > W.spinEase(i / 100)); // không quay ngược
  let rot = 0;
  for (let i = 0; i < 2000; i++) {
    const win = N.rouletteSelect(items), next = W.targetRotation(rot, slices.find((s) => s.f.r.id === win.r.id));
    assert(next - rot >= 1080);
    const pointed = (360 - (next % 360)) % 360; // góc trên vòng đang nằm dưới kim
    assert.equal(slices.find((s) => pointed >= s.from && pointed < s.to).f.r.id, win.r.id);
    rot = next;
  }
  assert.equal(new Set(W.sampleDistinct(items, 6).map((f) => f.r.id)).size, 6);
});
test("Giờ mở cửa", () => {
  assert.deepEqual(N.parseHours("7:00 – 21:30"), [420, 1290]);
  assert.deepEqual(N.parseHours("Mở cửa cả ngày"), [0, 1440]);
  assert.deepEqual(N.parseHours(""), [null, null]);
  const day = { open: 420, close: 1290 }, night = { open: 1020, close: 120 }, all = { open: 0, close: 1440 };
  assert.deepEqual([419, 420, 1289, 1290].map((m) => N.isOpenAt(day, m)), [false, true, true, false]);
  assert.deepEqual([119, 120, 1019, 1020, 1439].map((m) => N.isOpenAt(night, m)), [true, false, false, true, true]);
  assert(N.isOpenAt(all, 0) && N.isOpenAt(all, 1439) && N.isOpenAt({ open: null, close: null }, 100));
  assert.equal(N.vietnamMinute(new Date("2026-12-29T17:37:00Z")), 37);
  assert.throws(() => N.makeRestaurant({ ...R("a", 0, 0), open: 100 }));
  // Dữ liệu lưu từ bản cũ (chưa có giờ) được bổ sung giờ từ nguồn
  const items = N.MultiSourceLoader.load(data).items;
  assert(items.every((r) => r.open !== null));
  const old = items.map(({ open, close, ...r }) => r);
  const s = new N.RestaurantService(data, { get: (k) => (k === "quan_an" ? old : null), set() {} });
  assert.equal(JSON.stringify(s.all().map((r) => r.open)), JSON.stringify([...items].sort((a, b) => (a.id < b.id ? -1 : 1)).map((r) => r.open)));
  const any = s.search(10.8506, 106.7719, 3).length;
  for (const m of [37, 480, 720, 1140]) {
    const f = s.search(10.8506, 106.7719, 3, "", "", m);
    assert(f.length > 0 && f.every((x) => N.isOpenAt(x.r, m)) && f.length + s.closedCount === any);
    console.log("   lúc", m / 60 | 0, "giờ:", f.length, "/", any);
  }
});
console.log(`\nĐạt cả ${ok} nhóm kiểm thử`);
