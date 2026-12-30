// GIAO DIỆN: nối các nút bấm với tầng nghiệp vụ. Trang bắt đầu chạy ở hàm start() cuối tệp.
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
  if (!r.week) return r.guess ? `Khoảng ${clock(r.guess[0])}–${clock(r.guess[1])} (ước tính)` : "Chưa rõ giờ mở cửa";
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
let service, map; // được tạo trong hàm start()
const state = { lat: PLACES[0][1], lon: PLACES[0][2], found: [], chosen: null, editing: null, tour: null, areas: [], manageLimit: 100 };

// ---------- Tìm quán ----------
function filterText() {
  return [$("category").value || "Tất cả món", $("platform").value || "mọi nền tảng", `${$("radius").value} km`, `lúc ${clock(eatWhen().minute)}`].join(", ");
}
const hoursFilter = () => ($("knownOnly").checked ? "known" : "");
const searchFilter = () => ({ category: $("category").value, platform: $("platform").value, when: eatWhen(), hours: hoursFilter() });
const searchNow = () => service.search(state.lat, state.lon, Number($("radius").value), searchFilter());

function resultRow({ distance, r }) {
  return `<li class="click"><button data-id="${escapeHtml(r.id)}">
    <span><b>${escapeHtml(r.name)}</b><br><small><i class="dot" style="background:${COLORS[r.category]}"></i>${escapeHtml(r.category)}${moneyText(r)}<br>${hoursText(r)}</small></span>
    <span class="km">${distance.toFixed(2)} km${r.rating === null ? "" : `<br><small>${r.rating.toFixed(1)}/5</small>`}</span></button></li>`;
}
// Bấm vào một dòng kết quả thì đưa quán đó ra giữa bản đồ
function focusFromList(e) {
  const id = e.target.closest("[data-id]")?.dataset.id;
  if (!id) return;
  const r = service.get(id);
  map.focus({ r, distance: service.distance([state.lat, state.lon], [r.lat, r.lon]) });
}
function refresh() {
  const km = Number($("radius").value);
  $("radiusText").textContent = kmText(km);
  state.found = searchNow();
  $("when").options[0].textContent = `Bây giờ (${clock(vietnamNow().minute)})`;
  if (!state.found.some((f) => f.r.id === state.chosen?.r.id)) state.chosen = null;

  $("results").innerHTML = service.top(Number($("k").value), $("sort").value).map(resultRow).join("");
  const time = clock(eatWhen().minute), hidden = service.closedCount ? ` Đã ẩn ${service.closedCount} quán đóng cửa.` : "";
  const guessed = service.guessCount && !$("knownOnly").checked ? `, trong đó ${service.guessCount} quán tính theo giờ ước tính` : "";
  const app = $("platform").value;
  $("summary").textContent = state.found.length
    ? `Có ${state.found.length} quán mở cửa lúc ${time}${guessed}.${hidden} KD-Tree chỉ xét ${service.visited} trong ${service.size} quán.`
    : app ? `Quanh đây chưa có quán nào được đánh dấu có trên ${app}. Bấm vào một quán để tra trên ${app}, rồi đánh dấu ở tab Quản lý.`
    : `Không có quán nào mở cửa lúc ${time}.${hidden} Hãy tăng bán kính, đổi giờ ăn hoặc bỏ bớt bộ lọc.`;
  $("suggest").disabled = !state.found.length;
  drawBeyond(km);
  clearExplore();
  drawSign();
  drawMap();
  drawManage();
}
// Quanh đây ít quán thì gợi ý thêm vài quán gần nhất ở ngoài bán kính
function drawBeyond(km) {
  const extra = state.found.length >= 5 ? []
    : service.nearest(state.lat, state.lon, state.found.length + 5, searchFilter()).filter((f) => f.distance > km);
  $("beyond").hidden = !extra.length;
  $("beyondList").innerHTML = extra.map(resultRow).join("");
}
function drawMap() {
  const km = Number($("radius").value);
  const lines = $("showTree").checked ? service.splitLines(state.lat, state.lon, km, 12) : [];
  map.draw({ lat: state.lat, lon: state.lon, km, found: state.found, chosenId: state.chosen?.r.id, lines, tour: state.tour, areas: state.areas });
}
// Gõ tới đâu gợi ý tới đó. Không có quán nào có từ bắt đầu như vậy thì tìm ở giữa các từ.
function drawHints() {
  const text = $("nameSearch").value;
  $("nameHints").hidden = !normalize(text);
  if (!normalize(text)) return;
  const { total, items } = service.suggest(text, state.lat, state.lon, 8);
  const rows = total ? items : service.findByText(text).slice(0, 8)
    .map((r) => ({ r, distance: service.distance([state.lat, state.lon], [r.lat, r.lon]) }));
  $("nameHints").innerHTML = rows.map(resultRow).join("") +
    (total > rows.length ? `<li><small>Còn ${total - rows.length} quán khác, gõ thêm để thu hẹp.</small></li>` : "") ||
    "<li><small>Không có quán nào tên như vậy.</small></li>";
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
  wheel.items = mode === "random" ? service.sample(WHEEL_SIZE) : service.top(WHEEL_SIZE, mode);
  drawWheel();
}
function drawWheel() {
  wheel.items = service.wheel(wheel.items); // C++ tính tỉ lệ trúng của từng quán
  wheel.rotation = 0;
  turnWheel(0);
  $("wheel").classList.remove("done");
  $("confetti").innerHTML = "";
  $("wheel").innerHTML = wheelSvg(wheel.items);
  $("wheelResult").innerHTML = "";
  $("wheelList").innerHTML = wheel.items.map((f) => `<li class="manage"><span><b>${escapeHtml(f.r.name)}</b><br>
    <small>${f.distance.toFixed(2)} km, ${ratingText(f.r)}, tỉ lệ ${(f.probability * 100).toFixed(1)}%</small></span>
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
  // C++ chọn quán trúng trước (Roulette Wheel Selection), sau đó cho vòng quay dừng đúng múi đó
  const index = service.spin();
  const win = { ...wheel.items[index], count: wheel.items.length };
  const slices = wheelSlices(wheel.items);
  const from = wheel.rotation;
  const to = targetRotation(from, slices[index]);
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
  const text = normalize($("nameFilter").value), limit = state.manageLimit;
  let shown, total, order = "theo tên A–Z";
  if ($("needHours").checked) { // quán cần bổ sung giờ, gần vị trí đang chọn trước
    const named = new Set(service.findByText(text));
    shown = service.nearest(state.lat, state.lon, service.size, { hours: "guessed" }).map((f) => f.r).filter((r) => named.has(r));
    total = shown.length;
    order = "gần bạn trước";
  } else if (text) {
    shown = service.findByText(text);
    total = shown.length;
  } else { // cây AVL đã giữ sẵn thứ tự A-Z nên chỉ cần lấy đúng số quán cần hiện
    shown = service.page(0, limit);
    total = service.size;
  }
  shown = shown.slice(0, limit);
  $("undo").disabled = !service.undoCount;
  $("undo").textContent = service.undoCount ? `Hoàn tác (${service.undoCount})` : "Hoàn tác";
  $("manageSummary").textContent = `${total} quán, ${order}` + (total > shown.length ? `, đang hiện ${shown.length} quán đầu.` : ".");
  $("moreBox").hidden = total <= shown.length;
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
  const rows = service.top(state.found.length).map(({ distance, r }) =>
    [r.id, q(r.name), q(r.category), distance.toFixed(3), r.rating ?? "", r.priceMin || "", r.priceMax || "", q(r.hours || hoursText(r)), q(r.addr), q(r.platforms.join("; ")), r.lat, r.lon].join(","));
  return "\ufeff" + ["Mã,Tên quán,Loại món,Khoảng cách (km),Điểm,Giá từ,Giá đến,Giờ mở cửa,Địa chỉ,Nền tảng,Vĩ độ,Kinh độ", ...rows].join("\r\n");
}

// ---------- Lịch sử ----------
function drawHistory() {
  const list = service.history.slice(0, 50);
  $("clearHistory").disabled = !list.length;
  $("historyList").innerHTML = list.map((h) => `<li><b>${escapeHtml(h.kind)}</b> <small>${escapeHtml(h.time)}</small><br>${escapeHtml(h.detail)}</li>`).join("")
    || "<li>Chưa có lần tìm nào.</li>";
}

// ---------- Điền sẵn các ô chọn, gắn sự kiện ----------
const options = (list, all) => (all ? `<option value="">${all}</option>` : "") + list.map((x) => `<option>${x}</option>`).join("");
$("place").innerHTML = PLACES.map((p, i) => `<option value="${i}">${p[0]}</option>`).join("") + '<option value="custom" hidden></option>';
$("category").innerHTML = options(CATEGORIES, "Tất cả");
$("platform").innerHTML = options(PLATFORMS, "Tất cả");
$("form").elements.category.innerHTML = options(CATEGORIES);
$("platformBoxes").innerHTML = PLATFORMS.map((p) => `<label><input type="checkbox" value="${p}">${p}</label>`).join("");

setupExplore();
setupAlgorithms();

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
function checkOpening() {
  if (document.querySelector("dialog[open]")) return;
  $("when").options[0].textContent = `Bây giờ (${clock(vietnamNow().minute)})`;
  const ids = (found) => found.map((f) => f.r.id).join();
  if ($("when").value === "now" && ids(searchNow()) !== ids(state.found)) refresh();
}
$("knownOnly").onchange = refresh;
$("sort").onchange = $("k").onchange = refresh;
$("showTree").onchange = drawMap;
$("suggest").onclick = openWheel;
$("spin").onclick = spin;
$("wheelMode").onchange = fillWheel;
$("wheelClose").onclick = () => $("wheelBox").close();
$("wheelBox").onclose = () => { // đóng giữa chừng thì hủy lượt quay
  cancelAnimationFrame(wheel.frame);
  if (state.chosen) { map.focus(state.chosen); $("sign").scrollIntoView({ block: "nearest" }); }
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
    const [near] = service.nearest(state.lat, state.lon, 1);
    if (!near || near.distance > 5)
      text += " Quanh bạn chưa có quán nào trong dữ liệu (dữ liệu chỉ có TP. Hồ Chí Minh). Hãy chọn một địa điểm trong danh sách trên.";
    done(text);
  }, fail, { enableHighAccuracy: true, timeout: 15000, maximumAge: 60000 });
};
$("results").onclick = $("beyondList").onclick = focusFromList;
$("nameSearch").oninput = $("nameSearch").onfocus = drawHints;
$("nameHints").onclick = (e) => { focusFromList(e); $("nameHints").hidden = true; };
document.addEventListener("click", (e) => { if (!e.target.closest(".lookup")) $("nameHints").hidden = true; });
$("nameSearch").onkeydown = (e) => {
  if (e.key === "Escape") $("nameHints").hidden = true;
  if (e.key === "Enter") $("nameHints").querySelector("button")?.click();
};
$("nameFilter").oninput = $("needHours").onchange = () => { state.manageLimit = 100; drawManage(); };
$("more").onclick = () => { state.manageLimit += 100; drawManage(); };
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
  toast(`Đã nạp lại ${service.size} quán`);
};
$("clearHistory").onclick = () => { service.clearHistory(); drawHistory(); };

async function start() {
  try { await startCpp(); }
  catch {
    $("summary").textContent = "Trình duyệt này không chạy được phần C++ của trang (WebAssembly). Hãy cập nhật trình duyệt, hoặc mở bằng Chrome, Edge, Firefox, Safari bản mới.";
    return;
  }
  const sources = { osm: QUAN_OSM, extraHours: GIO_BO_SUNG };
  try { service = new RestaurantService(sources, storage); }
  catch { storage.set("quan_an", null); service = new RestaurantService(sources, storage); } // dữ liệu đã lưu bị hỏng
  map = createMap($("map"), pickPlace, selectFromMap);
  refresh();
  drawHistory();
  setInterval(checkOpening, 20000);
}
start();
