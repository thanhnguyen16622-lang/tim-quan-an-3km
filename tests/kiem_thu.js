// Chạy: node tests/kiem_thu.js
const assert = require("assert");
const C = require("../js/ctdl.js"), N = require("../js/nghiep_vu.js"), OSM = require("../js/quan_osm.js");
const EXTRA = require("../js/gio_bo_sung.js");
const data = { osm: OSM, extraHours: EXTRA };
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
test("Chuẩn hóa, so tên, phân loại món", () => {
  assert.equal(N.normalize("  Phở BÒ, Đặc-Biệt! "), "pho bo dac biet");
  assert(N.nameSimilarity("Quán Cơm Tấm Cô Ba", "COM TAM CO BA - Thủ Đức") >= 0.8);
  assert(N.nameSimilarity("Quán Cơm A", "Quán Cơm B") < 0.8);
  assert.deepEqual(N.parsePrice("30.000đ - 55.000đ"), [30000, 55000]);
  const want = { "Phở Hòa": "Bún/Phở", "Pho 24": "Bún/Phở", "Góc Phố": "", "Căn tin A": "Khác", "Dairy Queen": "Ăn vặt/Bánh", "Cơm chay An Lạc": "Món chay", "Com Tam Moc": "Cơm",
    "Highlands Coffee": "Đồ uống", "KFC": "Fastfood", "Quán ốc 879": "Hải sản", "Bánh Mì Hồng Hoa": "Ăn vặt/Bánh", "Bún thịt nướng": "Bún/Phở" };
  for (const [name, c] of Object.entries(want)) assert.equal(N.mapCategory(name), c, name);
  assert.equal(N.osmCategory({ name: "Hoàng Yến", cuisine: "japanese", amenity: "restaurant" }), "Món nước ngoài");
  assert.equal(N.osmCategory({ name: "Mộc", amenity: "cafe" }), "Đồ uống");
});
test("Gộp nhiều nguồn, khử trùng lặp", () => {
  const l = N.MultiSourceLoader.load({
    osm: [{ id: "n1", name: "Quán A", lat: 10.8, lon: 106.7, amenity: "restaurant" }, { id: "w1", name: "Quán A", lat: 10.80005, lon: 106.7, amenity: "restaurant", opening_hours: "24/7" },
      { id: "n2", name: "Quán B", lat: 10.80005, lon: 106.7, amenity: "restaurant" }, { id: "n3", name: "Quán A", lat: 10.81, lon: 106.7, amenity: "restaurant" }],
    grab: [{ merchantID: 1, name: "Cơm Tấm Cô Ba - Thủ Đức", cuisine: "Rice", latlng: { latitude: 10.85, longitude: 106.77 }, rating: 4, priceRange: "30.000đ - 50.000đ" }],
    shopee: [{ delivery_id: 1, restaurant_name: "COM TAM CO BA", category_name: "Cơm phần", position: { lat: 10.8501, lng: 106.77 }, rating_10: 10, min_price: 25000, max_price: 45000 }],
    gmaps: [{ place_id: 1, title: "Cơm Tấm Cô Ba", type: "Rice", location: [10.8504, 106.77], stars: 5, price_text: "" }, { place_id: 2 }],
  });
  assert.deepEqual([l.records, l.items.length, l.errors.length], [7, 5, 1]);
  assert.equal(l.items.find((r) => r.id === "n1").hours, "24/7");
  const g = l.items.find((r) => r.id === "G1");
  assert.deepEqual([g.platforms, g.rating, g.priceMin, g.priceMax], [["GrabFood", "ShopeeFood"], 4.5, 25000, 50000]);
});
test("Dữ liệu quán thật", () => {
  const t = performance.now(), l = N.MultiSourceLoader.load(data), ms = performance.now() - t;
  assert.equal(l.errors.length, 0);
  assert(l.items.length > 4000 && l.items.every((r) => r.rating === null && r.priceMax === 0 && !r.platforms.length)); // không bịa điểm, giá, nền tảng
  console.log(`   ${l.records} bản ghi, sau khử trùng ${l.items.length} quán, ${l.items.filter((r) => r.week).length} quán có giờ, nạp ${ms.toFixed(0)} ms`);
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
  const s = new N.RestaurantService(data, st), before = JSON.stringify(s.all()), size = s.tree.size;
  const want = N.linearSearch(s.all(), 10.8506, 106.7719, 3).filter((f) => f.r.category === "Cơm");
  assert(want.length);
  assert.equal(ids(s.search(10.8506, 106.7719, 3, "Cơm")), ids(want));
  const one = s.update(want[0].r.id, { platforms: ["beFood"] });
  assert.equal(ids(s.search(10.8506, 106.7719, 3, "", "beFood")), one.id);
  s.undo();
  s.update(s.all()[0].id, { rating: 1, category: "Khác", lat: 10.9 });
  s.add(R("", 10.85, 106.77));
  s.remove(s.all()[5].id);
  assert.equal(JSON.stringify(new N.RestaurantService(data, st).all()), JSON.stringify(s.all()));
  assert(s.undo() && s.undo() && s.undo() && s.undo() === null);
  assert.equal(JSON.stringify(s.all()), before);
  assert.throws(() => s.add(R("", 10.85, 106.77, 9)));
  assert.equal(s.tree.size, size);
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
  const at = (hours, day, h, m = 0) => N.isOpenAt({ week: N.parseHours(hours) }, { day, minute: h * 60 + m });
  assert.deepEqual([at("7:00 – 21:30", 0, 6, 59), at("7:00 – 21:30", 0, 7), at("7:00 – 21:30", 6, 21, 29), at("7:00 – 21:30", 6, 21, 30)], [false, true, true, false]);
  const split = "Mo-Fr 11:00-14:00,17:00-22:00; Sa,Su 10:00-22:00";
  assert.deepEqual([at(split, 0, 15), at(split, 0, 18), at(split, 5, 15)], [false, true, true]);
  const night = "Fr,Sa 17:00-02:00"; // mở tối thứ Sáu, thứ Bảy tới 2 giờ sáng hôm sau
  assert.deepEqual([at(night, 4, 1), at(night, 4, 18), at(night, 5, 1), at(night, 6, 1), at(night, 6, 3), at(night, 0, 1)], [false, true, true, true, false, false]);
  assert.deepEqual([at("We-Mo 07:30-22:30; Tu off", 1, 12), at("We-Mo 07:30-22:30; Tu off", 0, 12)], [false, true]);
  assert.deepEqual([at("Mo-Sa 10:30-14:00, Mo-Su 16:00-21:00", 6, 12), at("Mo-Sa 10:30-14:00, Mo-Su 16:00-21:00", 5, 12)], [false, true]);
  assert(at("6h30-22h", 0, 7) && at("Mo-Su,PH 07:00-21:00", 0, 8));
  assert(at("24/7", 3, 3) && at("Su-Sa 07:00-18:00", 6, 8) && at("Mon-Sun 8:00-22:00", 6, 21) && at("07:00-24:00", 2, 23, 59));
  for (const bad of ["", "7:00", "Mo-Sa", "7am - late", "Mo-Su 16:00+"]) assert.equal(N.parseHours(bad), null, bad);
  assert(N.isOpenAt({ week: null }, { day: 0, minute: 0 }));
  assert.deepEqual(N.vietnamNow(new Date("2026-12-29T17:37:00Z")), { day: 2, minute: 37 }); // thứ Tư, 00:37
  const s = new N.RestaurantService(data, { get: () => null, set() {} }), any = s.search(10.7725, 106.698, 3).length;
  for (const h of [3, 8, 12, 19]) {
    const when = { day: 2, minute: h * 60 }, f = s.search(10.7725, 106.698, 3, "", "", when);
    assert(f.length + s.closedCount === any && f.every((x) => N.isOpenAt(x.r, when)));
    const known = s.search(10.7725, 106.698, 3, "", "", when, true);
    assert(known.length === f.length - s.guessCount && known.every((x) => x.r.week));
    console.log(`   Bến Thành ${h} giờ: ${known.length} quán có nguồn giờ, ${s.guessCount} ước tính, ẩn ${s.closedCount}`);
  }
});
test("Giờ bổ sung", () => {
  const items = N.MultiSourceLoader.load(data).items;
  for (const [id, [hours, src]] of Object.entries(EXTRA)) {
    const o = OSM.find((x) => x.id === id), r = items.find((x) => x.id === id);
    assert(o && !o.opening_hours && r && N.parseHours(hours) && src, id); // chỉ bổ sung cho quán chưa có giờ
    assert(r.hours === hours && r.hoursSrc === src && r.week, id);
  }
  console.log(`   ${Object.keys(EXTRA).length} quán được bổ sung giờ, tổng ${items.filter((r) => r.week).length} quán có giờ`);
});
test("Giờ ước tính", () => {
  const items = N.MultiSourceLoader.load(data).items, known = items.filter((r) => r.week);
  assert(!items.some((r) => /hot & cold|nhà hàng món huế|gloria jean|^bếp$|^phòng khách$/i.test(r.name))); // chuỗi đã ngừng hoạt động
  const s = new N.RestaurantService(data, { get: () => null, set() {} });
  assert(s.all().every((r) => !r.week === !!r.guess)); // có đúng một trong hai loại giờ
  assert(!JSON.stringify(s.all()).includes("guess")); // giờ ước tính không bị lưu như giờ thật
  const kfc = s.all().find((r) => r.name === "KFC" && !r.week), id = kfc.id;
  assert.equal(s.update(id, { hours: "08:00-20:00" }).guess, null);
  s.undo();
  assert.deepEqual(s.get(id).guess, kfc.guess);
  // Giấu giờ của từng quán đã biết rồi đoán lại
  let right = 0, total = 0;
  for (const r of known) {
    const guess = new N.HoursEstimator(known.filter((x) => x !== r)).guess(r);
    for (let day = 0; day < 7; day++)
      for (let h = 0; h < 24; h++, total++)
        right += N.isOpenAt(r, { day, minute: h * 60 + 15 }) === N.isOpenAt({ week: guess }, { day, minute: h * 60 + 15 });
  }
  console.log(`   Đoán đúng ${(100 * right / total).toFixed(1)}% trên ${known.length} quán đã biết giờ`);
  assert(right / total > 0.8);
});
console.log(`\nĐạt cả ${ok} nhóm kiểm thử`);
