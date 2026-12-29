// BẢN ĐỒ: dùng Leaflet + OpenStreetMap khi có mạng; mất mạng thì tự vẽ sơ đồ bằng SVG.
"use strict";

const COLORS = { "Cơm": "#c2410c", "Bún/Phở": "#15803d", "Đồ uống": "#1d4ed8", "Fastfood": "#be123c",
  "Lẩu/Nướng": "#7e22ce", "Ăn vặt": "#a16207", "Khác": "#475569" };
const escapeHtml = (s) => String(s).replace(/[&<>"']/g, (c) => `&#${c.charCodeAt(0)};`);

// view = { lat, lon, km, found, chosenId, lines }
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
  const map = L.map(el).setView([10.8506, 106.7719], 14);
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
          .bindPopup(`<b>${escapeHtml(r.name)}</b><br>${escapeHtml(r.category)}, ${r.rating}/5 điểm<br>Cách ${distance.toFixed(2)} km, giá ${priceText(r)}<br>Mở cửa ${hoursText(r)}<br>${escapeHtml(r.platforms.join(", "))}`)
          .on("click", () => onSelect(r.id)).addTo(layer);
      }
      L.marker([v.lat, v.lon], { title: "Vị trí của bạn", interactive: false }).addTo(layer);
      const area = [v.lat, v.lon, v.km].join();
      if (area !== lastArea) { map.fitBounds(circle.getBounds()); lastArea = area; }
    },
    focus(id) {
      const m = markers[id];
      if (m) { map.setView(m.getLatLng(), Math.max(map.getZoom(), 16)); m.bringToFront(); m.openPopup(); }
    },
  };
}

function offlineMap(el, onPick, onSelect) {
  let v = null, focused = null;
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
    const order = [...v.found].sort((a, b) => (a.r.id === focused || a.r.id === v.chosenId) - (b.r.id === focused || b.r.id === v.chosenId));
    el.innerHTML = `<svg class="offline" viewBox="${-s} ${-s} ${2 * s} ${2 * s}" role="img" aria-label="Sơ đồ quán ăn">
      <circle r="${v.km}" fill="#fff" stroke="#0b4a8f" stroke-width="${u}"/>
      ${v.lines.map(line).join("")}${order.map(dot).join("")}
      <path d="M0 ${-3 * u}V${3 * u}M${-3 * u} 0H${3 * u}" stroke="#17212e" stroke-width="${u * 1.4}"/></svg>
      <p class="offline-note">Không tải được bản đồ nền, đang hiện sơ đồ vị trí. Kết nối Internet rồi tải lại trang để xem bản đồ.</p>`;
  }
  el.addEventListener("click", (e) => {
    const id = e.target.dataset?.id, svg = el.querySelector("svg");
    if (id) { focused = id; render(); onSelect(id); return; }
    const p = new DOMPoint(e.clientX, e.clientY).matrixTransform(svg.getScreenCTM().inverse());
    onPick(v.lat - deg(p.y / R_EARTH), v.lon + deg(p.x / R_EARTH / Math.cos(rad(v.lat))));
  });
  return { draw(view) { v = view; focused = null; render(); }, focus(id) { focused = id; render(); } };
}
