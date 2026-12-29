// VÒNG XOAY: hình ảnh hóa Roulette Wheel Selection.
// Mỗi quán chiếm một múi, độ rộng múi tỉ lệ với trọng số rating² / (1 + khoảng cách).
"use strict";

const WHEEL_SIZE = 10;
const SPIN_MS = 9000;   // thời gian quay (mili giây): tăng lên để quay lâu hơn
const SPIN_TURNS = 3;   // số vòng quay: giảm xuống để quay chậm hơn
const WHEEL_COLORS = [["#ffd21f", "#17212e"], ["#c8161d", "#fff"], ["#fff", "#17212e"], ["#0b4a8f", "#fff"]];

// Tính góc bắt đầu, góc kết thúc (độ, theo chiều kim đồng hồ từ đỉnh) của từng quán
function wheelSlices(items) {
  const total = items.reduce((s, f) => s + rouletteWeight(f), 0);
  let angle = 0;
  return items.map((f) => {
    const from = angle;
    angle += (rouletteWeight(f) / total) * 360;
    return { f, from, to: angle };
  });
}

// Góc cần quay tới để kim (ở đỉnh) chỉ vào múi trúng, quay thêm ít nhất SPIN_TURNS vòng
function targetRotation(current, slice, random = Math.random) {
  const stop = slice.from + (slice.to - slice.from) * (0.15 + 0.7 * random()); // tránh sát mép múi
  const base = Math.ceil(current / 360) * 360;
  return base + SPIN_TURNS * 360 + (360 - stop);
}

// Phần quãng đường đã quay (0..1) tại thời điểm t (0..1):
// tăng tốc êm trong 15% đầu, sau đó chậm dần đều tới khi dừng hẳn
function spinEase(t) {
  const a = 0.15, total = a / 2 + (1 - a) / 3;
  if (t <= a) return (t * t) / (2 * a) / total;
  const left = (1 - t) / (1 - a);
  return 1 - ((1 - a) / 3) * left ** 3 / total;
}

// Lấy ngẫu nhiên n quán khác nhau, vẫn ưu tiên theo trọng số
function sampleDistinct(items, n) {
  const rest = [...items], out = [];
  while (rest.length && out.length < n) {
    const pick = rouletteSelect(rest);
    const i = rest.findIndex((f) => f.r.id === pick.r.id);
    out.push(rest.splice(i, 1)[0]);
  }
  return out;
}

function wheelSvg(items) {
  const at = (deg, r) => [r * Math.sin(rad(deg)), -r * Math.cos(rad(deg))].map((x) => x.toFixed(3)).join(" ");
  const short = (s) => (s.length > 19 ? s.slice(0, 18) + "…" : s);
  return wheelSlices(items).map(({ f, from, to }, i) => {
    // Múi cuối không được trùng màu với múi đầu
    const c = i > 0 && i === items.length - 1 && i % 4 === 0 ? 2 : i % 4;
    const [fill, text] = WHEEL_COLORS[c];
    const shape = items.length === 1 ? `<circle r="96" fill="${fill}"/>`
      : `<path d="M0 0L${at(from, 96)}A96 96 0 ${to - from > 180 ? 1 : 0} 1 ${at(to, 96)}Z" fill="${fill}" stroke="#17212e" stroke-width=".8"/>`;
    return `<g class="slice" data-id="${escapeHtml(f.r.id)}">${shape}<text transform="rotate(${(from + to) / 2 - 90})" x="91" text-anchor="end" dominant-baseline="central" fill="${text}">${escapeHtml(short(f.r.name))}</text></g>`;
  }).join("");
}

if (typeof module !== "undefined") module.exports = { wheelSlices, targetRotation, spinEase, sampleDistinct };
