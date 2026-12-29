// GIAO DIỆN: nối các nút bấm với tầng nghiệp vụ.
"use strict";

const $ = (id) => document.getElementById(id);
const PLACES = [
  ["ĐH Công nghệ Kỹ thuật TP.HCM", 10.8506, 106.7719],
  ["Khu vực chợ Thủ Đức", 10.8497, 106.7537],
  ["Khu vực Làng Đại học", 10.8752, 106.8007],
  ["Chợ Bến Thành", 10.7725, 106.698],
  ["ĐH Bách Khoa (cơ sở Lý Thường Kiệt)", 10.7732, 106.6597],
  ["Landmark 81", 10.795, 106.7218],
];
function priceText(r) {
  return r.priceMax ? `${Math.floor(r.priceMin / 1000)}k–${Math.floor(r.priceMax / 1000)}k` : "chưa rõ";
}

const clock = (m) => `${String(Math.floor(m / 60) % 24).padStart(2, "0")}:${String(m % 60).padStart(2, "0")}`;
const ratingText = (r) => (r.rating === null ? "chưa có điểm" : `${r.rating.toFixed(1)}/5 điểm`);
const moneyText = (r) => (r.priceMax ? `, giá ${priceText(r)}` : "");
// Giờ mở cửa của hôm nay
function hoursText(r) {
  if (r.guess) return `Khoảng ${r.guess[0].map(([a, b]) => `${clock(a)}–${clock(b)}`)} (ước tính)`;
  if (!r.week) return "Chưa rõ giờ mở cửa";
  const today = r.week[vietnamNow().day];
  if (!today.length) return "Hôm nay nghỉ";
  if (today[0][0] === 0 && today[0][1] === 1440) return "Mở cửa cả ngày";
  return "Mở cửa " + today.map(([a, b]) => `${clock(a)}–${clock(b)}`).join(", ");
}
// Thời điểm muốn ăn: bây giờ, hoặc giờ người dùng chọn trong hôm nay
function eatWhen() {
  const now = vietnamNow(), t = $("eatTime").value;
  if ($("when").value === "now" || !t) return now;
  return { day: now.day, minute: Number(t.slice(0, 2)) * 60 + Number(t.slice(3, 5)) };
}
const mapsLink = (r) => "https://www.google.com/maps/search/?api=1&query=" + encodeURIComponent(`${r.name}, ${r.addr || "TP. Hồ Chí Minh"}`);
// Các nút tra cứu quán trên bản đồ và ứng dụng giao món
function lookupLinks(r) {
  const google = (app) => "https://www.google.com/search?q=" + encodeURIComponent(`${r.name} ${app} TP.HCM`);
  const links = [
    ["Chỉ đường", `https://www.google.com/maps/dir/?api=1&destination=${r.lat},${r.lon}`],
    ["Google Maps", mapsLink(r)],
    ["ShopeeFood", "https://shopeefood.vn/ho-chi-minh/danh-sach-dia-diem-giao-tan-noi?q=" + encodeURIComponent(r.name)],
    ["GrabFood", google("GrabFood")],
    ["beFood", google("beFood")],
  ];
  return `<span class="links">${links.map(([t, u]) => `<a href="${escapeHtml(u)}" target="_blank" rel="noopener">${t}</a>`).join("")}</span>`;
}
function popupHtml(r, distance) {
  return `<b>${escapeHtml(r.name)}</b><br>${escapeHtml(r.category)}, ${ratingText(r)}${moneyText(r)}<br>${r.addr ? escapeHtml(r.addr) + "<br>" : ""}Cách ${distance.toFixed(2)} km. ${hoursText(r)}${r.week && r.hoursSrc ? `<br>Nguồn giờ: ${escapeHtml(r.hoursSrc)}` : ""}
    ${r.platforms.length ? `<br>Có trên ${escapeHtml(r.platforms.join(", "))}` : ""}${lookupLinks(r)}`;
}

// Lưu trong trình duyệt; nếu bị chặn thì chương trình vẫn chạy nhưng không nhớ dữ liệu
const storage = {
  get(k) { try { return JSON.parse(localStorage.getItem("quan3km_osm_" + k)); } catch { return null; } },
  set(k, v) { try { localStorage.setItem("quan3km_osm_" + k, JSON.stringify(v)); } catch { /* bỏ qua */ } },
};
// Xóa dữ liệu mô phỏng của bản cũ còn lưu trong trình duyệt
try { for (const k of ["quan_an", "lich_su"]) localStorage.removeItem("quan3km_" + k); } catch { /* bỏ qua */ }
const SOURCES = { osm: QUAN_OSM, extraHours: GIO_BO_SUNG };
let service;
try { service = new RestaurantService(SOURCES, storage); }
catch { storage.set("quan_an", null); service = new RestaurantService(SOURCES, storage); }

const state = { lat: PLACES[0][1], lon: PLACES[0][2], found: [], chosen: null, editing: null };
const map = createMap($("map"), pickPlace, selectFromMap);

// ---------- Tìm quán ----------
function filterText() {
  return [$("category").value || "Tất cả món", $("platform").value || "mọi nền tảng", `${$("radius").value} km`, `lúc ${clock(eatWhen().minute)}`].join(", ");
}
function refresh() {
  const km = Number($("radius").value);
  $("radiusText").textContent = `${km.toLocaleString("vi-VN")} km`;
  state.found = service.search(state.lat, state.lon, km, $("category").value, $("platform").value, eatWhen(), $("knownOnly").checked);
  $("when").options[0].textContent = `Bây giờ (${clock(vietnamNow().minute)})`;
  if (!state.found.some((f) => f.r.id === state.chosen?.r.id)) state.chosen = null;

  const rows = topK(state.found, Number($("k").value), $("sort").value);
  $("results").innerHTML = rows.map(({ distance, r }) => `<li class="click"><button data-id="${escapeHtml(r.id)}">
      <span><b>${escapeHtml(r.name)}</b><br><small><i class="dot" style="background:${COLORS[r.category]}"></i>${escapeHtml(r.category)}${moneyText(r)}<br>${hoursText(r)}</small></span>
      <span class="km">${distance.toFixed(2)} km${r.rating === null ? "" : `<br><small>${r.rating.toFixed(1)}/5</small>`}</span></button></li>`).join("");
  const time = clock(eatWhen().minute), hidden = service.closedCount ? ` Đã ẩn ${service.closedCount} quán đóng cửa.` : "";
  const guessed = service.guessCount && !$("knownOnly").checked ? `, trong đó ${service.guessCount} quán tính theo giờ ước tính` : "";
  const app = $("platform").value;
  $("summary").textContent = state.found.length
    ? `Có ${state.found.length} quán mở cửa lúc ${time}${guessed}.${hidden} KD-Tree đã xét ${service.tree.visited} trong ${service.tree.size} quán.`
    : app ? `Quanh đây chưa có quán nào được đánh dấu có trên ${app}. Bấm vào một quán để tra trên ${app}, rồi đánh dấu ở tab Quản lý.`
    : `Không có quán nào mở cửa lúc ${time}.${hidden} Hãy tăng bán kính, đổi giờ ăn hoặc bỏ bớt bộ lọc.`;
  $("suggest").disabled = !state.found.length;
  drawSign();
  drawMap();
  drawManage();
}
function drawMap() {
  const km = Number($("radius").value);
  let lines = [];
  if ($("showTree").checked) {
    const box = boundingBox(state.lat, state.lon, km);
    lines = service.tree.splitLines(box.low, box.high, 12);
  }
  map.draw({ lat: state.lat, lon: state.lon, km, found: state.found, chosenId: state.chosen?.r.id, lines });
}
function drawSign() {
  const c = state.chosen;
  $("sign").hidden = !c;
  if (!c) return;
  $("sign").innerHTML = `<strong>${escapeHtml(c.r.name)}</strong>
    <p>Cách ${c.distance.toFixed(2)} km, ${ratingText(c.r)}${moneyText(c.r)}<br>${hoursText(c.r)}${c.r.addr ? "<br>" + escapeHtml(c.r.addr) : ""}</p>
    ${lookupLinks(c.r)}
    <button id="again">Quay lại</button>
    <small>Xác suất trúng: ${(c.probability * 100).toFixed(1)}% trong ${c.count} quán trên vòng xoay</small>`;
  $("again").onclick = openWheel;
}

// ---------- Vòng xoay ----------
const wheel = { items: [], rotation: 0, frame: 0 };
function fillWheel() {
  const mode = $("wheelMode").value;
  wheel.items = mode === "random" ? sampleDistinct(state.found, WHEEL_SIZE) : topK(state.found, WHEEL_SIZE, mode);
  drawWheel();
}
function drawWheel() {
  const total = wheel.items.reduce((s, f) => s + rouletteWeight(f), 0);
  wheel.rotation = 0;
  turnWheel(0);
  $("wheel").classList.remove("done");
  $("confetti").innerHTML = "";
  $("wheel").innerHTML = wheelSvg(wheel.items);
  $("wheelResult").innerHTML = "";
  $("wheelList").innerHTML = wheel.items.map((f) => `<li class="manage"><span><b>${escapeHtml(f.r.name)}</b><br>
    <small>${f.distance.toFixed(2)} km, ${ratingText(f.r)}, tỉ lệ ${(rouletteWeight(f) / total * 100).toFixed(1)}%</small></span>
    <button data-drop="${escapeHtml(f.r.id)}" aria-label="Bỏ ${escapeHtml(f.r.name)}" ${wheel.items.length < 2 ? "disabled" : ""}>Bỏ</button></li>`).join("");
}
function openWheel() {
  fillWheel();
  setSpinning(false);
  $("wheelBox").showModal();
}
function turnWheel(deg) { $("wheel").setAttribute("transform", `rotate(${deg % 360})`); }
function throwConfetti() {
  const colors = ["#ffd21f", "#c8161d", "#0b4a8f", "#15803d"];
  $("confetti").innerHTML = Array.from({ length: 36 }, (_, i) => {
    const a = Math.random() * 2 * Math.PI, d = 90 + Math.random() * 150;
    return `<i style="background:${colors[i % 4]};--x:${(Math.cos(a) * d).toFixed(0)}px;--y:${(Math.sin(a) * d).toFixed(0)}px;--r:${Math.round(Math.random() * 720)}deg"></i>`;
  }).join("");
}
function setSpinning(on) {
  $("spin").disabled = $("wheelMode").disabled = on;
  $("wheelList").inert = on;
  $("spin").textContent = on ? "Đang quay..." : "Quay";
}
function spin() {
  // Chọn quán trước bằng Roulette Wheel Selection, sau đó cho vòng quay dừng đúng múi đó
  const win = { ...rouletteSelect(wheel.items), count: wheel.items.length };
  const slices = wheelSlices(wheel.items);
  const from = wheel.rotation;
  const to = targetRotation(from, slices.find((s) => s.f.r.id === win.r.id));
  const start = performance.now();
  let lastSlice = -1;
  $("wheelResult").innerHTML = $("confetti").innerHTML = "";
  $("wheel").classList.remove("done");
  $("wheelBox").scrollTop = 0;
  setSpinning(true);

  const step = (now) => {
    const t = Math.min(1, Math.max(0, now - start) / SPIN_MS);
    wheel.rotation = from + (to - from) * spinEase(t);
    turnWheel(wheel.rotation);
    // Mỗi khi sang múi mới, kim bị gạt nhẹ một cái
    const under = (360 - (wheel.rotation % 360)) % 360;
    const current = slices.findIndex((s) => under >= s.from && under < s.to);
    if (lastSlice >= 0 && current !== lastSlice)
      $("pin").animate([{ transform: "rotate(-20deg)" }, { transform: "rotate(0)" }], { duration: 180, easing: "ease-out" });
    lastSlice = current;
    if (t < 1) wheel.frame = requestAnimationFrame(step);
    else finishSpin(win);
  };
  wheel.frame = requestAnimationFrame(step);
}
function finishSpin(win) {
  setSpinning(false);
  $("spin").textContent = "Quay lại";
  state.chosen = win;
  for (const g of $("wheel").children) g.classList.toggle("win", g.dataset.id === win.r.id);
  $("wheel").classList.add("done"); // làm mờ các múi khác, múi trúng nhấp nháy
  throwConfetti();
  $("wheelResult").innerHTML = `<strong>${escapeHtml(win.r.name)}</strong>Cách ${win.distance.toFixed(2)} km${moneyText(win.r)}. ${hoursText(win.r)}<br><button id="wheelGo">Xem trên bản đồ</button>`;
  $("wheelGo").onclick = () => $("wheelBox").close();
  service.log("Vòng xoay", `${win.r.name} (${filterText()})`);
  drawHistory();
  drawSign();
  drawMap();
}
let logTimer;
function searchChanged() { // chờ người dùng chỉnh xong mới ghi lịch sử
  refresh();
  clearTimeout(logTimer);
  logTimer = setTimeout(() => { service.log("Tìm kiếm", `${filterText()}: ${state.found.length} quán`); drawHistory(); }, 800);
}
function pickPlace(lat, lon) {
  state.lat = lat;
  state.lon = lon;
  const opt = $("place").querySelector("[value=custom]");
  opt.hidden = false;
  opt.textContent = `Điểm đã chọn (${lat.toFixed(4)}, ${lon.toFixed(4)})`;
  $("place").value = "custom";
  searchChanged();
}
function selectFromMap(id) {
  document.querySelector(`#results [data-id="${CSS.escape(id)}"]`)?.scrollIntoView({ block: "center" });
}

// ---------- Quản lý ----------
function drawManage() {
  const key = normalize($("nameFilter").value);
  let list = service.all().filter((r) => normalize(r.name).includes(key));
  if ($("needHours").checked) { // quán cần bổ sung giờ, gần vị trí đang chọn trước
    const far = (r) => haversine(state.lat, state.lon, r.lat, r.lon);
    list = list.filter((r) => !r.week).map((r) => [far(r), r]).sort((a, b) => a[0] - b[0]).map((x) => x[1]);
  }
  const shown = list.slice(0, 100);
  $("undo").disabled = !service.undoStack.size;
  $("undo").textContent = service.undoStack.size ? `Hoàn tác (${service.undoStack.size})` : "Hoàn tác";
  $("manageSummary").textContent = list.length > 100 ? `${list.length} quán, đang hiện 100 quán đầu. Gõ tên để thu hẹp.` : `${list.length} quán`;
  $("manageList").innerHTML = shown.map((r) => `<li class="manage"><span><b>${escapeHtml(r.name)}</b><br><small>${escapeHtml(r.category)}, ${ratingText(r)}${moneyText(r)}<br>${r.addr ? escapeHtml(r.addr) + "<br>" : ""}${hoursText(r)}</small></span>
    <span>${r.week ? "" : `<a href="${escapeHtml(mapsLink(r))}" target="_blank" rel="noopener">Tra giờ</a> `}<button data-edit="${escapeHtml(r.id)}" aria-label="Sửa ${escapeHtml(r.name)}">Sửa</button> <button data-del="${escapeHtml(r.id)}" aria-label="Xóa ${escapeHtml(r.name)}">Xóa</button></span></li>`).join("");
}
function openEditor(r) {
  state.editing = r?.id ?? null;
  $("formTitle").textContent = r ? "Sửa quán" : "Thêm quán";
  $("formError").textContent = "";
  const f = $("form").elements;
  const v = r || { name: "", category: "Cơm", rating: null, priceMin: 0, priceMax: 0, lat: +state.lat.toFixed(6), lon: +state.lon.toFixed(6), platforms: [], addr: "", hours: "" };
  for (const k of ["name", "category", "lat", "lon", "addr"]) f[k].value = v[k];
  f.rating.value = v.rating ?? "";
  f.priceMin.value = v.priceMax ? v.priceMin : "";
  f.priceMax.value = v.priceMax || "";
  // Mỗi ngày một ca giống nhau thì điền vào ô; lịch phức tạp hơn thì giữ nguyên, chỉ thay khi người dùng nhập giờ mới
  const week = r?.week, same = week && week.every((d) => d.length === 1 && String(d) === String(week[0]));
  f.open.value = same ? clock(week[0][0][0]) : "";
  f.close.value = same ? clock(week[0][0][1]) : "";
  state.keepHours = r && r.hours && !same ? r.hours : "";
  $("hoursHint").textContent = state.keepHours ? `Giờ đang lưu: ${state.keepHours}. Để trống hai ô để giữ nguyên.`
    : "Mở cả ngày: nhập hai giờ giống nhau. Chưa rõ giờ: để trống cả hai, web sẽ dùng giờ ước tính.";
  for (const box of $("platformBoxes").querySelectorAll("input")) box.checked = v.platforms.includes(box.value);
  $("editor").showModal();
}
$("form").onsubmit = (e) => {
  e.preventDefault();
  const f = $("form").elements, data = {};
  for (const k of ["name", "category", "rating", "priceMin", "priceMax", "lat", "lon", "addr"]) data[k] = f[k].value;
  const open = f.open.value, close = f.close.value;
  if (!open !== !close) { $("formError").textContent = "Nhập đủ giờ mở và giờ đóng cửa, hoặc để trống cả hai"; return; }
  data.hours = !open ? state.keepHours : open === close ? "24/7" : `${open}-${close}`;
  const before = state.editing ? service.get(state.editing) : null;
  data.hoursSrc = before && before.hours === data.hours ? before.hoursSrc : data.hours ? "bạn nhập" : "";
  data.platforms = [...$("platformBoxes").querySelectorAll("input:checked")].map((b) => b.value);
  try {
    const r = state.editing ? service.update(state.editing, data) : service.add(data);
    $("editor").close();
    refresh();
    toast(`Đã lưu ${r.name}`, true);
  } catch (err) { $("formError").textContent = err.message; }
};
function undo() {
  const text = service.undo();
  refresh();
  if (text) toast(text);
}
let toastTimer;
function toast(text, canUndo) {
  $("toast").textContent = text;
  if (canUndo) {
    const b = document.createElement("button");
    b.textContent = "Hoàn tác";
    b.onclick = undo;
    $("toast").append(b);
  }
  $("toast").hidden = false;
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => { $("toast").hidden = true; }, 5000);
}
function download(name, text, type) {
  const a = document.createElement("a");
  a.href = URL.createObjectURL(new Blob([text], { type }));
  a.download = name;
  a.click();
  setTimeout(() => URL.revokeObjectURL(a.href), 1000);
}
function csvText() {
  const q = (s) => `"${String(s).replace(/"/g, '""')}"`;
  const rows = topK(state.found, Infinity).map(({ distance, r }) =>
    [r.id, q(r.name), q(r.category), distance.toFixed(3), r.rating ?? "", r.priceMin || "", r.priceMax || "", q(r.hours || hoursText(r)), q(r.addr), q(r.platforms.join("; ")), r.lat, r.lon].join(","));
  return "\ufeff" + ["Mã,Tên quán,Loại món,Khoảng cách (km),Điểm,Giá từ,Giá đến,Giờ mở cửa,Địa chỉ,Nền tảng,Vĩ độ,Kinh độ", ...rows].join("\r\n");
}

// ---------- Lịch sử, đo tốc độ ----------
function drawHistory() {
  const list = service.history.first(50);
  $("clearHistory").disabled = !list.length;
  $("historyList").innerHTML = list.map((h) => `<li><b>${escapeHtml(h.kind)}</b> <small>${escapeHtml(h.time)}</small><br>${escapeHtml(h.detail)}</li>`).join("")
    || "<li>Chưa có lần tìm nào.</li>";
}
function runBenchmark() {
  $("bench").disabled = true;
  $("benchOut").innerHTML = '<p class="summary">Đang đo...</p>';
  setTimeout(() => { // nhường trình duyệt vẽ chữ "Đang đo"
    benchmark(10000); // chạy nháp để trình duyệt tối ưu mã, bỏ kết quả này
    const rows = [1000, 2000, 5000, 10000].map((n) => benchmark(n));
    const us = (ms) => (ms * 1000).toFixed(1);
    $("benchOut").innerHTML = `<table><tr><th>Số quán</th><th>KD-Tree (µs)</th><th>Lần lượt (µs)</th><th>Nhanh hơn</th><th>Số nút xét</th></tr>${rows.map((r) =>
      `<tr><td>${r.n.toLocaleString("vi-VN")}</td><td>${us(r.kd)}</td><td>${us(r.linear)}</td><td>${r.kd > 0 ? (r.linear / r.kd).toFixed(1) + " lần" : "–"}</td><td>${r.visited.toFixed(0)}</td></tr>`).join("")}</table>
      <div class="controls"><p class="hint" style="margin-top:0!important">Trung bình mỗi lần tìm, đo 300 lần. Hai cách luôn cho cùng số kết quả.</p></div>`;
    $("bench").disabled = false;
  }, 50);
}

// ---------- Khởi tạo & gắn sự kiện ----------
const options = (list, all) => (all ? `<option value="">${all}</option>` : "") + list.map((x) => `<option>${x}</option>`).join("");
$("place").innerHTML = PLACES.map((p, i) => `<option value="${i}">${p[0]}</option>`).join("") + '<option value="custom" hidden></option>';
$("category").innerHTML = options(CATEGORIES, "Tất cả");
$("platform").innerHTML = options(PLATFORMS, "Tất cả");
$("form").elements.category.innerHTML = options(CATEGORIES);
$("platformBoxes").innerHTML = PLATFORMS.map((p) => `<label><input type="checkbox" value="${p}">${p}</label>`).join("");

document.querySelector("nav").onclick = (e) => {
  const tab = e.target.dataset.tab;
  if (!tab) return;
  for (const b of document.querySelectorAll("nav button")) {
    const on = b.dataset.tab === tab;
    b.setAttribute("aria-selected", on);
    $("tab-" + b.dataset.tab).hidden = !on;
  }
};
$("place").onchange = () => {
  const p = PLACES[$("place").value];
  if (p) { state.lat = p[1]; state.lon = p[2]; searchChanged(); }
};
$("radius").oninput = $("category").onchange = $("platform").onchange = searchChanged;
$("when").onchange = () => {
  const custom = $("when").value === "custom";
  $("eatTime").disabled = !custom;
  if (custom && !$("eatTime").value) $("eatTime").value = "12:00";
  searchChanged();
};
$("eatTime").onchange = searchChanged;
// Mỗi 20 giây xem có quán nào vừa mở hoặc đóng cửa thì cập nhật
let shown = vietnamNow();
setInterval(() => {
  const now = vietnamNow();
  if (now.minute === shown.minute || document.querySelector("dialog[open]")) return;
  const before = shown;
  shown = now;
  $("when").options[0].textContent = `Bây giờ (${clock(now.minute)})`;
  if ($("when").value === "now" && service.all().some((r) => isOpenAt(r, before) !== isOpenAt(r, now))) refresh();
}, 20000);
$("knownOnly").onchange = refresh;
$("sort").onchange = $("k").onchange = refresh;
$("showTree").onchange = drawMap;
$("suggest").onclick = openWheel;
$("spin").onclick = spin;
$("wheelMode").onchange = fillWheel;
$("wheelClose").onclick = () => $("wheelBox").close();
$("wheelBox").onclose = () => { // đóng giữa chừng thì hủy lượt quay
  cancelAnimationFrame(wheel.frame);
  if (state.chosen) { map.focus(state.chosen.r.id); $("sign").scrollIntoView({ block: "nearest" }); }
};
$("wheelList").onclick = (e) => {
  const id = e.target.dataset.drop;
  if (id) { wheel.items = wheel.items.filter((f) => f.r.id !== id); drawWheel(); }
};
$("gps").onclick = () => {
  const done = (text) => { $("gps").disabled = false; $("gps").textContent = "Định vị tôi"; $("gpsNote").textContent = text; };
  const fail = (e) => done({
    1: "Bạn đã chặn quyền vị trí. Bấm biểu tượng cạnh thanh địa chỉ, cho phép Vị trí rồi thử lại.",
    2: "Máy chưa xác định được vị trí. Hãy bật dịch vụ vị trí của hệ điều hành và Wi-Fi, hoặc bấm lên bản đồ.",
    3: "Định vị quá lâu. Hãy thử lại hoặc bấm lên bản đồ.",
  }[e?.code] || "Trình duyệt này không hỗ trợ định vị. Hãy bấm lên bản đồ để chọn.");
  if (!navigator.geolocation) return fail();
  $("gps").disabled = true;
  $("gps").textContent = "Đang định vị...";
  navigator.geolocation.getCurrentPosition(({ coords }) => {
    pickPlace(coords.latitude, coords.longitude);
    $("place").selectedOptions[0].textContent = "Vị trí hiện tại của bạn";
    const m = Math.round(coords.accuracy);
    let text = `Đã định vị, sai số khoảng ${m >= 1000 ? (m / 1000).toFixed(1) + " km" : m + " m"}.`;
    if (!service.search(state.lat, state.lon, 5).length)
      text += " Quanh bạn chưa có quán nào trong dữ liệu (dữ liệu chỉ có TP. Hồ Chí Minh). Hãy chọn một địa điểm trong danh sách trên.";
    done(text);
  }, fail, { enableHighAccuracy: true, timeout: 15000, maximumAge: 60000 });
};
$("results").onclick = (e) => { const b = e.target.closest("[data-id]"); if (b) map.focus(b.dataset.id); };
$("nameFilter").oninput = $("needHours").onchange = drawManage;
$("add").onclick = () => openEditor(null);
$("undo").onclick = undo;
$("cancel").onclick = () => $("editor").close();
$("manageList").onclick = (e) => {
  const { edit, del } = e.target.dataset;
  if (edit) openEditor(service.get(edit));
  if (del) { const r = service.remove(del); refresh(); toast(`Đã xóa ${r.name}`, true); }
};
$("exportJson").onclick = () => download("quan_an.json", JSON.stringify(service.all(), null, 1), "application/json");
$("exportCsv").onclick = () => download("ket_qua.csv", csvText(), "text/csv");
$("importJson").onclick = () => $("file").click();
$("file").onchange = async () => {
  const file = $("file").files[0];
  $("file").value = "";
  if (!file) return;
  try {
    const items = JSON.parse(await file.text()).map(makeRestaurant);
    if (new Set(items.map((r) => r.id)).size !== items.length) throw new Error("Có mã quán bị trùng");
    service.replaceAll(items);
    refresh();
    toast(`Đã mở ${items.length} quán`);
  } catch (err) { toast(`Không mở được tệp: ${err.message}`); }
};
let resetArmed = false;
$("reset").onclick = () => { // bấm hai lần để xác nhận vì thao tác này không hoàn tác được
  if (!resetArmed) {
    resetArmed = true;
    $("reset").textContent = "Bấm lần nữa để xác nhận";
    setTimeout(() => { resetArmed = false; $("reset").textContent = "Nạp lại dữ liệu gốc"; }, 4000);
    return;
  }
  service.reset();
  refresh();
  toast(`Đã nạp lại ${service.tree.size} quán`);
};
$("clearHistory").onclick = () => { service.clearHistory(); drawHistory(); };
$("bench").onclick = runBenchmark;

refresh();
drawHistory();
