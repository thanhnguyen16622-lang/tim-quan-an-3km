// GIAO DIỆN: nối các nút bấm với tầng nghiệp vụ.
"use strict";

const $ = (id) => document.getElementById(id);
const PLACES = [
  ["ĐH Công nghệ Kỹ thuật TP.HCM", 10.8506, 106.7719],
  ["Khu vực chợ Thủ Đức", 10.8497, 106.7537],
  ["Khu vực Làng Đại học", 10.8752, 106.8007],
];
function priceText(r) {
  return r.priceMax ? `${Math.floor(r.priceMin / 1000)}k–${Math.floor(r.priceMax / 1000)}k` : "chưa rõ";
}

const clock = (m) => `${String(Math.floor(m / 60) % 24).padStart(2, "0")}:${String(m % 60).padStart(2, "0")}`;
function hoursText(r) {
  if (r.open === null) return "chưa rõ giờ";
  return r.open === 0 && r.close === 1440 ? "cả ngày" : `${clock(r.open)}–${clock(r.close)}`;
}
// Thời điểm muốn ăn (phút trong ngày): bây giờ, hoặc giờ người dùng chọn
function eatMinute() {
  const [h, m] = $("eatTime").value.split(":").map(Number);
  return $("when").value === "now" || Number.isNaN(m ?? NaN) ? vietnamMinute() : h * 60 + m;
}

// Lưu trong trình duyệt; nếu bị chặn thì chương trình vẫn chạy nhưng không nhớ dữ liệu
const storage = {
  get(k) { try { return JSON.parse(localStorage.getItem("quan3km_" + k)); } catch { return null; } },
  set(k, v) { try { localStorage.setItem("quan3km_" + k, JSON.stringify(v)); } catch { /* bỏ qua */ } },
};
let service;
try { service = new RestaurantService(DU_LIEU_NGUON, storage); }
catch { storage.set("quan_an", null); service = new RestaurantService(DU_LIEU_NGUON, storage); }

const state = { lat: PLACES[0][1], lon: PLACES[0][2], found: [], chosen: null, editing: null };
const map = createMap($("map"), pickPlace, selectFromMap);

// ---------- Tìm quán ----------
function filterText() {
  return [$("category").value || "Tất cả món", $("platform").value || "mọi nền tảng", `${$("radius").value} km`, `lúc ${clock(eatMinute())}`].join(", ");
}
function refresh() {
  const km = Number($("radius").value);
  $("radiusText").textContent = `${km.toLocaleString("vi-VN")} km`;
  state.found = service.search(state.lat, state.lon, km, $("category").value, $("platform").value, eatMinute());
  $("when").options[0].textContent = `Bây giờ (${clock(vietnamMinute())})`;
  if (!state.found.some((f) => f.r.id === state.chosen?.r.id)) state.chosen = null;

  const rows = topK(state.found, Number($("k").value), $("sort").value);
  $("results").innerHTML = rows.map(({ distance, r }) => `<li class="click"><button data-id="${escapeHtml(r.id)}">
      <span><b>${escapeHtml(r.name)}</b><br><small><i class="dot" style="background:${COLORS[r.category]}"></i>${escapeHtml(r.category)}, giá ${priceText(r)}<br>Mở cửa ${hoursText(r)}</small></span>
      <span class="km">${distance.toFixed(2)} km<br><small>${r.rating.toFixed(1)}/5</small></span></button></li>`).join("");
  $("summary").textContent = state.found.length
    ? `Có ${state.found.length} quán mở cửa lúc ${clock(eatMinute())}${service.closedCount ? `, đã ẩn ${service.closedCount} quán đóng cửa` : ""}. KD-Tree đã xét ${service.tree.visited} trong ${service.tree.size} quán.`
    : service.closedCount ? `Cả ${service.closedCount} quán phù hợp đều đóng cửa lúc ${clock(eatMinute())}. Hãy chọn giờ khác hoặc tăng bán kính.`
    : "Không có quán phù hợp. Hãy tăng bán kính hoặc bỏ bớt bộ lọc.";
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
    lines = service.tree.splitLines(box.low, box.high, 9);
  }
  map.draw({ lat: state.lat, lon: state.lon, km, found: state.found, chosenId: state.chosen?.r.id, lines });
}
function drawSign() {
  const c = state.chosen;
  $("sign").hidden = !c;
  if (!c) return;
  $("sign").innerHTML = `<strong>${escapeHtml(c.r.name)}</strong>
    <p>Cách ${c.distance.toFixed(2)} km, ${c.r.rating.toFixed(1)}/5 điểm, giá ${priceText(c.r)}<br>Mở cửa ${hoursText(c.r)}<br>${escapeHtml(c.r.platforms.join(", "))}</p>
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
    <small>${f.distance.toFixed(2)} km, ${f.r.rating.toFixed(1)}/5, tỉ lệ ${(rouletteWeight(f) / total * 100).toFixed(1)}%</small></span>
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
  $("wheelResult").innerHTML = `<strong>${escapeHtml(win.r.name)}</strong>Cách ${win.distance.toFixed(2)} km, giá ${priceText(win.r)}<br><button id="wheelGo">Xem trên bản đồ</button>`;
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
  const list = service.all().filter((r) => normalize(r.name).includes(key));
  const shown = list.slice(0, 100);
  $("undo").disabled = !service.undoStack.size;
  $("undo").textContent = service.undoStack.size ? `Hoàn tác (${service.undoStack.size})` : "Hoàn tác";
  $("manageSummary").textContent = list.length > 100 ? `${list.length} quán, đang hiện 100 quán đầu. Gõ tên để thu hẹp.` : `${list.length} quán`;
  $("manageList").innerHTML = shown.map((r) => `<li class="manage"><span><b>${escapeHtml(r.name)}</b><br><small>${escapeHtml(r.category)}, ${r.rating}/5, giá ${priceText(r)}<br>Mở cửa ${hoursText(r)}</small></span>
    <span><button data-edit="${escapeHtml(r.id)}" aria-label="Sửa ${escapeHtml(r.name)}">Sửa</button> <button data-del="${escapeHtml(r.id)}" aria-label="Xóa ${escapeHtml(r.name)}">Xóa</button></span></li>`).join("");
}
function openEditor(r) {
  state.editing = r?.id ?? null;
  $("formTitle").textContent = r ? "Sửa quán" : "Thêm quán";
  $("formError").textContent = "";
  const f = $("form").elements;
  const v = r || { name: "", category: "Cơm", rating: 4, priceMin: 30000, priceMax: 50000, lat: +state.lat.toFixed(6), lon: +state.lon.toFixed(6), platforms: ["Google Maps"] };
  for (const k of ["name", "category", "rating", "priceMin", "priceMax", "lat", "lon"]) f[k].value = v[k];
  f.open.value = r && r.open !== null ? clock(r.open) : "";
  f.close.value = r && r.close !== null ? clock(r.close) : "";
  for (const box of $("platformBoxes").querySelectorAll("input")) box.checked = v.platforms.includes(box.value);
  $("editor").showModal();
}
$("form").onsubmit = (e) => {
  e.preventDefault();
  const f = $("form").elements, data = {};
  for (const k of ["name", "category", "rating", "priceMin", "priceMax", "lat", "lon"]) data[k] = f[k].value;
  const toMinute = (t) => (t ? Number(t.slice(0, 2)) * 60 + Number(t.slice(3, 5)) : null);
  data.open = toMinute(f.open.value);
  data.close = toMinute(f.close.value);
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
    [r.id, q(r.name), q(r.category), distance.toFixed(3), r.rating, r.priceMin, r.priceMax, q(hoursText(r)), q(r.platforms.join("; ")), r.lat, r.lon].join(","));
  return "\ufeff" + ["Mã,Tên quán,Loại món,Khoảng cách (km),Điểm,Giá từ,Giá đến,Giờ mở cửa,Nền tảng,Vĩ độ,Kinh độ", ...rows].join("\r\n");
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
let shownMinute = vietnamMinute();
setInterval(() => {
  const now = vietnamMinute();
  if (now === shownMinute || document.querySelector("dialog[open]")) return;
  const before = shownMinute;
  shownMinute = now;
  $("when").options[0].textContent = `Bây giờ (${clock(now)})`;
  if ($("when").value === "now" && service.all().some((r) => isOpenAt(r, before) !== isOpenAt(r, now))) refresh();
}, 20000);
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
      text += " Quanh bạn chưa có quán nào trong dữ liệu (dữ liệu chỉ có khu vực Thủ Đức). Hãy chọn một địa điểm trong danh sách trên.";
    done(text);
  }, fail, { enableHighAccuracy: true, timeout: 15000, maximumAge: 60000 });
};
$("results").onclick = (e) => { const b = e.target.closest("[data-id]"); if (b) map.focus(b.dataset.id); };
$("nameFilter").oninput = drawManage;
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
