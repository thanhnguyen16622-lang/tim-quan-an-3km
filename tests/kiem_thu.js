// Kiểm thử trang web: node tests/kiem_thu.js
// Kết quả của lõi C++ (WebAssembly) được so với cách tính đơn giản viết riêng bằng JavaScript trong tệp này.
"use strict";
const assert = require("assert"), fs = require("fs"), path = require("path");
const { startCpp } = require("../js/loi_cpp.js"), N = require("../js/nghiep_vu.js"), W = require("../js/vong_xoay.js");
const OSM = require("../js/quan_osm.js"), EXTRA = require("../js/gio_bo_sung.js");
const data = { osm: OSM, extraHours: EXTRA };

let ok = 0;
const test = (name, f) => { f(); ok++; console.log("Đạt:", name); };
const ids = (found) => found.map((f) => f.r.id).sort().join();
const near = (a, b) => assert(Math.abs(a - b) < 1e-9, `${a} khác ${b}`);
const HERE = [10.8506, 106.7719], CENTER = [10.7725, 106.698], NOON = { day: 2, minute: 720 };
const noStorage = () => ({ get: () => null, set() {} });
const R = (lat, lon, more = {}) => ({ name: "Quán thử", category: "Cơm", lat, lon, rating: 4, ...more });

// Cách tính đơn giản để đối chiếu
function km([lat1, lon1], [lat2, lon2]) {
  const r = Math.PI / 180, a = Math.sin(((lat2 - lat1) * r) / 2) ** 2 + Math.cos(lat1 * r) * Math.cos(lat2 * r) * Math.sin(((lon2 - lon1) * r) / 2) ** 2;
  return 2 * 6371 * Math.asin(Math.sqrt(a));
}
function isOpen(r, { day, minute }) {
  const week = r.week || (r.guess && Array(7).fill([r.guess]));
  const within = (list, m) => list.some(([a, b]) => a <= m && m < b);
  return !week || within(week[day], minute) || within(week[(day + 6) % 7], minute + 1440);
}
const byDistance = (s, at, keep) => s.all().filter(keep).map((r) => ({ r, distance: km(at, [r.lat, r.lon]) })).sort((a, b) => a.distance - b.distance);

startCpp().then(() => {
  test("Tệp WebAssembly khớp với mã C++ hiện tại", () => {
    const need = [...fs.readFileSync(path.join(__dirname, "../cpp/web/cau_noi_web.cpp"), "utf8").matchAll(/^(?:void|int|double|char\*|double\*) (\w+)\(/gm)].map((m) => m[1]);
    assert(need.length > 40);
    for (const name of need) assert.equal(typeof cpp[name], "function", name);
  });

  test("Chuẩn hóa tên, giá, phân loại món", () => {
    assert.equal(N.normalize("  Phở BÒ, Đặc-Biệt! "), "pho bo dac biet");
    assert.deepEqual(N.parsePrice("30.000đ - 55.000đ"), [30000, 55000]);
    const want = { "Phở Hòa": "Bún/Phở", "Pho 24": "Bún/Phở", "Góc Phố": "", "Căn tin A": "Khác", "Dairy Queen": "Ăn vặt/Bánh", "Cơm chay An Lạc": "Món chay", "Com Tam Moc": "Cơm",
      "Highlands Coffee": "Đồ uống", "KFC": "Fastfood", "Quán ốc 879": "Hải sản", "Bánh Mì Hồng Hoa": "Ăn vặt/Bánh", "Bún thịt nướng": "Bún/Phở" };
    for (const [name, c] of Object.entries(want)) assert.equal(N.mapCategory(name), c, name);
    assert.equal(N.osmCategory({ name: "Hoàng Yến", cuisine: "japanese", amenity: "restaurant" }), "Món nước ngoài");
    assert.equal(N.osmCategory({ name: "Mộc", amenity: "cafe" }), "Đồ uống");
  });

  test("Đọc giờ mở cửa", () => {
    const at = (hours, day, h, m = 0) => isOpen({ week: N.parseHours(hours) }, { day, minute: h * 60 + m });
    assert.deepEqual([at("7:00 – 21:30", 0, 6, 59), at("7:00 – 21:30", 0, 7), at("7:00 – 21:30", 6, 21, 29), at("7:00 – 21:30", 6, 21, 30)], [false, true, true, false]);
    const split = "Mo-Fr 11:00-14:00,17:00-22:00; Sa,Su 10:00-22:00";
    assert.deepEqual([at(split, 0, 15), at(split, 0, 18), at(split, 5, 15)], [false, true, true]);
    const night = "Fr,Sa 17:00-02:00"; // mở tối thứ Sáu, thứ Bảy tới 2 giờ sáng hôm sau
    assert.deepEqual([at(night, 4, 1), at(night, 4, 18), at(night, 5, 1), at(night, 6, 1), at(night, 6, 3), at(night, 0, 1)], [false, true, true, true, false, false]);
    assert.deepEqual([at("We-Mo 07:30-22:30; Tu off", 1, 12), at("We-Mo 07:30-22:30; Tu off", 0, 12)], [false, true]);
    assert.deepEqual([at("Mo-Sa 10:30-14:00, Mo-Su 16:00-21:00", 6, 12), at("Mo-Sa 10:30-14:00, Mo-Su 16:00-21:00", 5, 12)], [false, true]);
    assert(at("6h30-22h", 0, 7) && at("Mo-Su,PH 07:00-21:00", 0, 8) && at("24/7", 3, 3) && at("Su-Sa 07:00-18:00", 6, 8) && at("Mon-Sun 8:00-22:00", 6, 21) && at("07:00-24:00", 2, 23, 59));
    for (const bad of ["", "7:00", "Mo-Sa", "7am - late", "Mo-Su 16:00+"]) assert.equal(N.parseHours(bad), null, bad);
    assert.deepEqual(N.vietnamNow(new Date("2026-12-29T17:37:00Z")), { day: 2, minute: 37 }); // thứ Tư, 00:37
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

  const service = new N.RestaurantService(data, noStorage()), all = service.all();

  test("Dữ liệu quán thật", () => {
    const l = N.MultiSourceLoader.load(data);
    assert.equal(l.errors.length, 0);
    assert(all.length > 4000 && all.length === l.items.length);
    assert(all.every((r) => r.rating === null && r.priceMax === 0 && !r.platforms.length)); // không bịa điểm, giá, nền tảng
    assert(all.every((r) => !r.week === !!r.guess)); // có đúng một trong hai loại giờ
    assert(!JSON.stringify(all).includes("guess"));  // giờ ước tính không bị lưu như giờ thật
    assert(!all.some((r) => /hot & cold|nhà hàng món huế|gloria jean|^bếp$|^phòng khách$/i.test(r.name))); // chuỗi đã ngừng hoạt động
    for (const [id, [hours, src]] of Object.entries(EXTRA)) { // giờ bổ sung chỉ dùng cho quán chưa có giờ
      const o = OSM.find((x) => x.id === id), r = all.find((x) => x.id === id);
      assert(o && !o.opening_hours && src && r.hours === hours && r.hoursSrc === src && r.week, id);
    }
    console.log(`   ${l.records} bản ghi, sau khử trùng ${all.length} quán, ${all.filter((r) => r.week).length} quán có giờ`);
  });

  test("Tìm trong bán kính: KD-Tree, lọc loại món, lọc giờ", () => {
    for (let i = 0; i < 60; i++) {
      const at = [10.7 + Math.random() * 0.2, 106.6 + Math.random() * 0.22], r = 0.5 + Math.random() * 4.5;
      const category = i % 3 ? "" : N.CATEGORIES[i % 10], when = i % 2 ? { day: i % 7, minute: (i * 97) % 1440 } : null;
      const around = byDistance(service, at, (x) => !category || x.category === category).filter((f) => f.distance <= r);
      const open = around.filter((f) => !when || isOpen(f.r, when));
      const found = service.search(...at, r, { category, when });
      assert.equal(ids(found), ids(open));
      assert.equal(service.closedCount, around.length - open.length);
      assert.equal(ids(service.search(...at, r, { category, when, hours: "known" })), ids(open.filter((f) => f.r.week)));
    }
    assert(service.visited < all.length);
  });

  test("K quán gần nhất và Top-K", () => {
    for (let i = 0; i < 40; i++) {
      const at = [10.7 + Math.random() * 0.2, 106.6 + Math.random() * 0.22], when = { day: i % 7, minute: (i * 131) % 1440 };
      const want = byDistance(service, at, (r) => isOpen(r, when)).slice(0, 12), got = service.nearest(...at, 12, { when });
      assert.equal(got.length, want.length);
      got.forEach((f, k) => near(f.distance, want[k].distance));
    }
    const found = service.search(...HERE, 3).sort((a, b) => a.distance - b.distance);
    service.top(7).forEach((f, i) => near(f.distance, found[i].distance));
    assert.equal(service.top(1e6).length, found.length);
  });

  test("Tìm theo tên: Trie, KMP, danh sách A-Z", () => {
    for (const text of ["pho", "hig cof", "com tam", "ca phe", "a", "zzz"]) {
      const parts = text.split(" ");
      const want = byDistance(service, HERE, (r) => parts.every((p) => ` ${N.normalize(r.name)}`.includes(` ${p}`)));
      const { total, items } = service.suggest(text, ...HERE, 8);
      assert.equal(total, want.length, text);
      items.forEach((f, i) => near(f.distance, want[i].distance));
      const inside = service.findByText(text);
      assert.equal(inside.map((r) => r.id).sort().join(), all.filter((r) => N.normalize(r.name).includes(text)).map((r) => r.id).sort().join());
    }
    const names = all.map((r) => N.normalize(r.name) || "~");
    assert(names.every((x, i) => i === 0 || names[i - 1] <= x));
    assert.deepEqual(service.page(100, 3), all.slice(100, 103));
  });

  test("Lộ trình ngắn nhất (Dijkstra) so với thử mọi cách", () => {
    const names = ["Cơm", "Đồ uống", "Ăn vặt/Bánh"];
    let better = 0;
    for (let i = 0; i < 30; i++) {
      const at = [CENTER[0] + (Math.random() - 0.5) / 30, CENTER[1] + (Math.random() - 0.5) / 30], back = i % 2 === 0, r = 0.6;
      const layers = names.map((category) => service.search(...at, r, { category, when: NOON }).map((f) => [f.r.lat, f.r.lon]));
      const best = (p, k) => (k === 3 ? (back ? km(p, at) : 0) : Math.min(...layers[k].map((q) => km(p, q) + best(q, k + 1))));
      const t = service.tour(...at, r, names, back, { when: NOON });
      if (layers.some((l) => !l.length)) { assert.equal(t.stops.length, 0); continue; }
      near(t.length, best(at, 0));
      assert(t.length <= t.greedy + 1e-9);
      assert.deepEqual(t.stops.map((x) => x.category), names);
      better += t.greedy - t.length > 0.001;
    }
    console.log(`   Ngắn hơn cách chọn quán gần nhất từng chặng trong ${better}/30 lần thử`);
  });

  test("Khu nhiều quán (BFS)", () => {
    const found = service.search(...CENTER, 3), areas = service.areas(0.05, 3);
    // Gom nhóm bằng cách khác: gộp nhãn cho tới khi không đổi
    const label = found.map((_, i) => i);
    for (let changed = true; changed;) {
      changed = false;
      for (let i = 0; i < found.length; i++)
        for (let j = 0; j < i; j++)
          if (label[i] !== label[j] && km([found[i].r.lat, found[i].r.lon], [found[j].r.lat, found[j].r.lon]) <= 0.05) { label[i] = label[j] = Math.min(label[i], label[j]); changed = true; }
    }
    const size = {};
    for (const x of label) size[x] = (size[x] || 0) + 1;
    assert.deepEqual(areas.map((a) => a.places), Object.values(size).filter((n) => n >= 3).sort((a, b) => b - a));
    console.log(`   Quanh Bến Thành có ${areas.length} khu, khu đông nhất ${areas[0].places} quán`);
  });

  test("Vòng xoay: tỉ lệ trúng và điểm dừng", () => {
    const items = service.wheel(Array.from({ length: 10 }, (_, i) => ({ distance: i / 4, r: { id: "q" + i, rating: i ? 3 + i / 5 : null } })));
    const weight = items.map((f) => Math.max(f.r.rating ?? 3, 0.1) ** 2 / (1 + f.distance)), total = weight.reduce((a, b) => a + b);
    items.forEach((f, i) => near(f.probability, weight[i] / total));
    const slices = W.wheelSlices(items), wins = Array(10).fill(0);
    near(slices.at(-1).to, 360);
    for (let i = 0; i < 100; i++) assert(W.spinEase((i + 1) / 100) > W.spinEase(i / 100)); // không quay ngược
    assert.deepEqual([W.spinEase(0), W.spinEase(1)], [0, 1]);
    let rotation = 0;
    for (let i = 0; i < 40000; i++) {
      const win = service.spin();
      wins[win]++;
      if (i > 2000) continue;
      const next = W.targetRotation(rotation, slices[win]), pointed = (360 - (next % 360)) % 360; // góc đang nằm dưới kim
      assert(next - rotation >= 1080);
      assert.equal(slices.findIndex((s) => pointed >= s.from && pointed < s.to), win);
      rotation = next;
    }
    wins.forEach((n, i) => assert(Math.abs(n / 40000 - items[i].probability) < 0.015));
    service.search(...HERE, 3);
    assert.equal(new Set(service.sample(10).map((f) => f.r.id)).size, 10);
  });

  test("Giờ ước tính đúng với đa số quán đã biết giờ", () => {
    const known = all.filter((r) => r.week);
    let right = 0, total = 0;
    for (const r of known) { // giấu giờ của từng quán rồi đoán lại
      service._index(known.map((x) => N.makeRestaurant(x === r ? { ...x, hours: "" } : x)));
      const guess = service.get(r.id);
      for (let day = 0; day < 7; day++)
        for (let h = 0; h < 24; h++, total++) right += isOpen(r, { day, minute: h * 60 + 15 }) === isOpen(guess, { day, minute: h * 60 + 15 });
    }
    console.log(`   Đoán đúng ${((100 * right) / total).toFixed(1)}% trên ${known.length} quán đã biết giờ`);
    assert(right / total > 0.8);
  });

  test("Thêm, sửa, xóa, hoàn tác, lưu lại", () => {
    const mem = {}, storage = { get: (k) => (mem[k] ? JSON.parse(mem[k]) : null), set: (k, v) => { mem[k] = JSON.stringify(v); } };
    const s = new N.RestaurantService(data, storage), before = JSON.stringify(s.all()), size = s.size;
    const [rice] = s.search(...HERE, 3, { category: "Cơm" });
    s.update(rice.r.id, { platforms: ["beFood"], hours: "08:00-20:00" });
    assert.equal(ids(s.search(...HERE, 3, { platform: "beFood" })), rice.r.id);
    assert(s.get(rice.r.id).week && !s.get(rice.r.id).guess);
    s.undo();
    assert.deepEqual(s.get(rice.r.id), rice.r);
    s.update(s.all()[0].id, { name: "Tên hoàn toàn mới", category: "Khác", lat: 10.9 });
    assert.equal(s.suggest("hoan toan moi", ...HERE, 5).total, 1);
    const added = s.add(R(10.85, 106.77));
    assert(added.id === "U1" && s.size === size + 1);
    s.remove(s.all()[5].id);
    const again = new N.RestaurantService(data, storage), sorted = (x) => JSON.stringify(x.all().sort((a, b) => (a.id < b.id ? -1 : 1)));
    assert.equal(again.size, size);
    const saved = sorted(again);
    // "again" đã nạp lại lõi C++ dùng chung nên làm lại các bước trên một dịch vụ mới để thử hoàn tác
    const t = new N.RestaurantService(data, noStorage());
    t.update(t.all()[0].id, { name: "Tên hoàn toàn mới", category: "Khác", lat: 10.9 });
    t.add(R(10.85, 106.77));
    t.remove(t.all()[5].id);
    assert.equal(sorted(t), saved);
    assert(t.undoCount === 3 && t.undo() && t.undo() && t.undo() && t.undo() === null);
    assert.equal(JSON.stringify(t.all()), before);
    assert.throws(() => t.add(R(10.85, 106.77, { rating: 9 })));
    assert.equal(t.size, size);
  });

  console.log(`\nĐạt cả ${ok} nhóm kiểm thử`);
}).catch((e) => { console.error(e); process.exit(1); });
