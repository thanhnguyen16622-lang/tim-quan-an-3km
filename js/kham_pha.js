// TAB KHÁM PHÁ: lộ trình ăn uống (Dijkstra) và khu nhiều quán (BFS), kết quả vẽ lên bản đồ.
"use strict";

const STAGES = ["stage1", "stage2", "stage3", "stage4"];
const AREA_GAP_KM = 0.05, AREA_MIN = 3; // hai quán liền nhau trong khu cách nhau tối đa 50 m, khu có từ 3 quán
const AREA_SHOWN = 20;                  // chỉ hiện các khu đông nhất để bản đồ không bị rối

function setupExplore() {
  const list = (first) => (first ? `<option value="">${first}</option>` : "") + CATEGORIES.map((c) => `<option>${c}</option>`).join("");
  $("stage1").innerHTML = $("stage2").innerHTML = list();
  $("stage3").innerHTML = $("stage4").innerHTML = list("Không");
  [$("stage1").value, $("stage2").value, $("stage3").value] = ["Cơm", "Đồ uống", "Ăn vặt/Bánh"];
  $("tourGo").onclick = findTour;
  $("areasGo").onclick = findAreas;
  for (const id of [...STAGES, "backHome"]) $(id).onchange = () => { if ($("tourOut").innerHTML) findTour(); };
  $("areasOut").onclick = (e) => {
    const a = state.areas[e.target.closest("[data-area]")?.dataset.area];
    if (a) map.fit([[a.lat - 0.0012, a.lon - 0.0012], [a.lat + 0.0012, a.lon + 0.0012]]);
  };
}

// Vị trí, bán kính hoặc giờ ăn đổi thì kết quả cũ không còn đúng
function clearExplore() {
  state.tour = null;
  state.areas = [];
  $("tourOut").innerHTML = $("areasOut").innerHTML = "";
  $("areasNote").hidden = true;
  $("exploreWhere").textContent = `Tính quanh ${$("place").selectedOptions[0].textContent}, trong ${kmText(Number($("radius").value))}, lúc ${clock(eatWhen().minute)}. Đổi ở tab Tìm quán.`;
}

const kmText = (km) => `${km.toLocaleString("vi-VN")} km`;
const meters = (km) => (km < 1 ? `${Math.round(km * 1000)} m` : `${km.toFixed(2)} km`);

function findTour() {
  const stages = STAGES.map((id) => $(id).value).filter(Boolean);
  const note = (text) => { state.tour = null; $("tourOut").innerHTML = `<p class="summary">${text}</p>`; drawMap(); };
  if (new Set(stages).size < stages.length) return note("Mỗi chặng chọn một loại món khác nhau.");
  const back = $("backHome").checked, km = Number($("radius").value);
  const t = service.tour(state.lat, state.lon, km, stages, back, { when: eatWhen(), hours: hoursFilter() });
  if (!t.stops.length) return note(`Trong ${kmText(km)} không có đủ quán đang mở cửa cho các món này. Hãy tăng bán kính, đổi món hoặc đổi giờ ăn.`);

  const here = [state.lat, state.lon], points = [here, ...t.stops.map((r) => [r.lat, r.lon]), ...(back ? [here] : [])];
  const legs = points.slice(1).map((p, i) => service.distance(points[i], p));
  state.tour = { points, stops: t.stops.map((r) => ({ r, distance: service.distance(here, [r.lat, r.lon]) })) };
  const saved = t.greedy - t.length;
  $("tourOut").innerHTML = `<p class="summary">Dài ${meters(t.length)} theo đường chim bay${saved > 0.005 ? `, ngắn hơn ${meters(saved)} so với cứ đi tới quán gần nhất` : ""}.
    Dijkstra chạy trên đồ thị ${t.vertices} đỉnh, ${t.edges} cạnh.</p>
    <ol id="tour"><li class="here" data-n="●">Bạn ở đây</li>${t.stops.map((r, i) => `<li data-n="${i + 1}"><button data-stop="${i}">${escapeHtml(r.name)}</button>
      <small>${escapeHtml(r.category)}, đi ${meters(legs[i])}<br>${hoursText(r)}${r.addr ? "<br>" + escapeHtml(r.addr) : ""}</small></li>`).join("")}
      ${back ? `<li class="here" data-n="●">Quay về<small>đi ${meters(legs.at(-1))}</small></li>` : ""}</ol>`;
  $("tour").onclick = (e) => { const f = state.tour.stops[e.target.dataset.stop]; if (f) map.focus(f); };
  service.log("Lộ trình", `${stages.join(", ")}: ${meters(t.length)}`);
  drawHistory();
  drawMap();
  map.fit(points);
}

function findAreas() {
  const all = service.areas(AREA_GAP_KM, AREA_MIN); // C++ đã xếp khu đông nhất lên đầu
  state.areas = all.slice(0, AREA_SHOWN);
  $("areasNote").hidden = false;
  $("areasNote").textContent = all.length
    ? `Có ${all.length} khu trong ${state.found.length} quán đang hiện ở tab Tìm quán${all.length > AREA_SHOWN ? `, dưới đây là ${AREA_SHOWN} khu đông nhất` : ""}. Bấm vào một khu để xem trên bản đồ.`
    : `Quanh đây không có chỗ nào có từ ${AREA_MIN} quán nằm sát nhau. Hãy tăng bán kính hoặc bỏ bớt bộ lọc.`;
  $("areasOut").innerHTML = state.areas.map((a, i) => `<li class="click"><button data-area="${i}">
    <span><b>${a.places} quán</b> quanh ${escapeHtml(a.middle.name)}<br><small>${a.middle.addr ? escapeHtml(a.middle.addr) + "<br>" : ""}Rộng khoảng ${Math.round(a.radius * 2000)} m</small></span>
    <span class="km">${meters(service.distance([state.lat, state.lon], [a.lat, a.lon]))}</span></button></li>`).join("");
  drawMap();
}
