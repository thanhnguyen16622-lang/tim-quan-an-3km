// BẢN ĐỒ: dùng Leaflet + OpenStreetMap khi có mạng; mất mạng thì tự vẽ sơ đồ bằng SVG.
"use strict";

const COLORS = { "Cơm": "#c2410c", "Bún/Phở": "#15803d", "Đồ uống": "#1d4ed8", "Fastfood": "#be123c",
  "Lẩu/Nướng": "#7e22ce", "Hải sản": "#0e7490", "Món chay": "#4d7c0f", "Món nước ngoài": "#c026a3", "Ăn vặt/Bánh": "#a16207", "Khác": "#475569" };
const R_EARTH = 6371; // km
const rad = (deg) => (deg * Math.PI) / 180, deg = (rad) => (rad * 180) / Math.PI;
const escapeHtml = (s) => String(s).replace(/[&<>"']/g, (c) => `&#${c.charCodeAt(0)};`);

// view = { lat, lon, km, found, chosenId, lines, tour, areas }
//   lines: đường chia của KD-Tree; tour: { points, stops } của lộ trình; areas: các khu nhiều quán
function createMap(el, onPick, onSelect) {
  return window.L ? leafletMap(el, onPick, onSelect) : offlineMap(el, onPick, onSelect);
}

// Các nguồn ảnh nền, thử lần lượt: nguồn nào không tải được thì chuyển sang nguồn kế tiếp
const BASEMAPS = [
  ["OpenStreetMap", "https://tile.openstreetmap.org/{z}/{x}/{y}.png", "&copy; OpenStreetMap contributors"],
  ["CARTO", "https://{s}.basemaps.cartocdn.com/rastertiles/voyager/{z}/{x}/{y}{r}.png", "&copy; OpenStreetMap contributors &copy; CARTO"],
  ["Esri", "https://server.arcgisonline.com/ArcGIS/rest/services/World_Street_Map/MapServer/tile/{z}/{y}/{x}", "Tiles &copy; Esri"],
];
const BASEMAP_WAIT_MS = 5000;

function addBasemap(map, el) {
  const layers = BASEMAPS.map(([, url, attribution]) => L.tileLayer(url, { maxZoom: 19, attribution }));
  L.control.layers(Object.fromEntries(BASEMAPS.map(([name], i) => [name, layers[i]]))).addTo(map);
  const note = document.createElement("p");
  note.className = "offline-note map-note";
  note.textContent = "Mạng này không tải được ảnh nền bản đồ. Vị trí các quán vẫn đúng; hãy thử mạng khác để xem đường phố.";
  note.hidden = true;
  el.append(note);

  const tryLayer = (i) => {
    const layer = layers[i];
    let settled = false, errors = 0;
    const next = () => {
      if (settled) return;
      settled = true;
      clearTimeout(timer);
      if (!map.hasLayer(layer)) return; // người dùng đã tự chọn nguồn khác
      if (i + 1 === layers.length) { note.hidden = false; return; }
      map.removeLayer(layer);
      tryLayer(i + 1);
    };
    const timer = setTimeout(next, BASEMAP_WAIT_MS);
    layer.on("tileload", () => { settled = true; clearTimeout(timer); note.hidden = true; });
    layer.on("tileerror", () => { if (++errors >= 3) next(); });
    layer.addTo(map);
  };
  // OpenStreetMap có thể từ chối trang mở dạng file://, khi đó bắt đầu từ CARTO
  tryLayer(location.protocol === "file:" ? 1 : 0);
}

function leafletMap(el, onPick, onSelect) {
  const map = L.map(el, { preferCanvas: true, zoomSnap: 0.5 }).setView([10.8506, 106.7719], 14);
  addBasemap(map, el);
  const layer = L.layerGroup().addTo(map);
  let markers = {}, lastArea = "";
  map.on("click", (e) => onPick(e.latlng.lat, e.latlng.lng));
  return {
    draw(v) {
      layer.clearLayers();
      markers = {};
      const circle = L.circle([v.lat, v.lon], { radius: v.km * 1000, color: "#0b4a8f", weight: 2, fillOpacity: 0.05, interactive: false }).addTo(layer);
      for (const l of v.lines)
        L.polyline([l.from, l.to], { color: l.axis ? "#c8161d" : "#0b4a8f", weight: Math.max(1, 4 - l.depth / 2), opacity: 0.6, interactive: false }).addTo(layer);
      for (const { distance, r } of v.found) {
        const chosen = r.id === v.chosenId;
        markers[r.id] = L.circleMarker([r.lat, r.lon], { radius: chosen ? 13 : 7, weight: chosen ? 4 : 1.5, bubblingMouseEvents: false,
          color: chosen ? "#c8161d" : "#fff", fillColor: chosen ? "#ffd21f" : COLORS[r.category], fillOpacity: 1 })
          .bindPopup(() => popupHtml(r, distance))
          .on("click", () => onSelect(r.id)).addTo(layer);
      }
      for (const a of v.areas)
        L.circle([a.lat, a.lon], { radius: a.radius * 1000 + 20, color: "#c8161d", weight: 2, fillColor: "#ffd21f", fillOpacity: 0.3, interactive: false })
          .bindTooltip(`${a.places} quán`, { permanent: true, direction: "center" }).addTo(layer);
      if (v.tour) {
        L.polyline(v.tour.points, { color: "#c8161d", weight: 4, dashArray: "8 7", interactive: false }).addTo(layer);
        v.tour.stops.forEach((f, i) => L.marker([f.r.lat, f.r.lon], { icon: L.divIcon({ className: "stop", html: i + 1, iconSize: [26, 26] }), zIndexOffset: 500 })
          .bindPopup(() => popupHtml(f.r, f.distance)).addTo(layer));
      }
      L.marker([v.lat, v.lon], { title: "Vị trí của bạn", interactive: false }).addTo(layer);
      const area = [v.lat, v.lon, v.km].join();
      if (area !== lastArea) { map.fitBounds(circle.getBounds()); lastArea = area; }
    },
    // Đưa một quán ra giữa bản đồ, kể cả quán nằm ngoài kết quả tìm
    focus({ r, distance }) {
      const m = markers[r.id] ||= L.circleMarker([r.lat, r.lon], { radius: 7, weight: 1.5, color: "#fff", fillColor: COLORS[r.category], fillOpacity: 1 })
        .bindPopup(() => popupHtml(r, distance)).addTo(layer);
      map.setView(m.getLatLng(), Math.max(map.getZoom(), 16));
      m.bringToFront();
      m.openPopup();
    },
    // Phóng tới vừa khung chứa các điểm [vĩ độ, kinh độ]
    fit(points) { map.fitBounds(L.latLngBounds(points), { padding: [40, 40], maxZoom: 18 }); },
  };
}

function offlineMap(el, onPick, onSelect) {
  let v = null, focused = null, extra = null;
  const toXY = (lat, lon) => { // tọa độ phẳng tính bằng km quanh người dùng
    const k = Math.cos(rad(v.lat));
    return [rad(lon - v.lon) * k * R_EARTH, -rad(lat - v.lat) * R_EARTH];
  };
  function render() {
    const s = v.km * 1.12, u = s / 100;
    const line = (l) => {
      const [x1, y1] = toXY(...l.from), [x2, y2] = toXY(...l.to);
      return `<line x1="${x1}" y1="${y1}" x2="${x2}" y2="${y2}" stroke="${l.axis ? "#c8161d" : "#0b4a8f"}" stroke-width="${u * Math.max(0.25, 1 - l.depth / 8)}" opacity=".6"/>`;
    };
    const dot = ({ r, distance }) => {
      const [x, y] = toXY(r.lat, r.lon), big = r.id === v.chosenId || r.id === focused;
      return `<circle data-id="${escapeHtml(r.id)}" cx="${x}" cy="${y}" r="${u * (big ? 3.6 : 1.7)}" fill="${big ? "#ffd21f" : COLORS[r.category]}" stroke="${big ? "#c8161d" : "#fff"}" stroke-width="${u * (big ? 1.1 : 0.4)}"><title>${escapeHtml(r.name)}, ${distance.toFixed(2)} km</title></circle>`;
    };
    const seen = extra && !v.found.some((f) => f.r.id === extra.r.id) ? [...v.found, extra] : v.found;
    const xy = (p) => toXY(p[0], p[1]).join();
    const areas = v.areas.map((a) => { const [x, y] = toXY(a.lat, a.lon); return `<circle cx="${x}" cy="${y}" r="${a.radius + 0.02}" fill="#ffd21f" fill-opacity=".4" stroke="#c8161d" stroke-width="${u * 0.6}"/>`; }).join("");
    const tour = v.tour ? `<polyline points="${v.tour.points.map(xy).join(" ")}" fill="none" stroke="#c8161d" stroke-width="${u * 1.2}"/>` +
      v.tour.stops.map(({ r }, i) => { const [x, y] = toXY(r.lat, r.lon); return `<circle cx="${x}" cy="${y}" r="${u * 3.6}" fill="#c8161d"/><text x="${x}" y="${y}" font-size="${u * 5}" fill="#fff" text-anchor="middle" dominant-baseline="central">${i + 1}</text>`; }).join("") : "";
    const order = [...seen].sort((a, b) => (a.r.id === focused || a.r.id === v.chosenId) - (b.r.id === focused || b.r.id === v.chosenId));
    el.innerHTML = `<svg class="offline" viewBox="${-s} ${-s} ${2 * s} ${2 * s}" role="img" aria-label="Sơ đồ quán ăn">
      <circle r="${v.km}" fill="#fff" stroke="#0b4a8f" stroke-width="${u}"/>
      ${areas}${v.lines.map(line).join("")}${order.map(dot).join("")}${tour}
      <path d="M0 ${-3 * u}V${3 * u}M${-3 * u} 0H${3 * u}" stroke="#17212e" stroke-width="${u * 1.4}"/></svg>
      <p class="offline-note">Không tải được bản đồ nền, đang hiện sơ đồ vị trí. Kết nối Internet rồi tải lại trang để xem bản đồ.</p>`;
  }
  el.addEventListener("click", (e) => {
    const id = e.target.dataset?.id, svg = el.querySelector("svg");
    if (id) { focused = id; render(); onSelect(id); return; }
    const p = new DOMPoint(e.clientX, e.clientY).matrixTransform(svg.getScreenCTM().inverse());
    onPick(v.lat - deg(p.y / R_EARTH), v.lon + deg(p.x / R_EARTH / Math.cos(rad(v.lat))));
  });
  return {
    draw(view) { v = view; focused = extra = null; render(); },
    focus(f) { extra = f; focused = f.r.id; render(); },
    fit() {},
  };
}
