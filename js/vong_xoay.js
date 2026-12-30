// VÒNG XOAY: vẽ và quay bánh xe. Tỉ lệ trúng của từng quán và quán trúng do C++ tính
// (Roulette Wheel Selection, cpp/thuat_toan/chon_ngau_nhien.h).
"use strict";

const WHEEL_SIZE = 10;
const SPIN_MS = 9000;   // thời gian quay (mili giây): tăng lên để quay lâu hơn
const SPIN_TURNS = 3;   // số vòng quay: giảm xuống để quay chậm hơn
const WHEEL_COLORS = [["#ffd21f", "#17212e"], ["#c8161d", "#fff"], ["#fff", "#17212e"], ["#0b4a8f", "#fff"]];

// Góc bắt đầu, góc kết thúc (độ, theo chiều kim đồng hồ từ đỉnh) của từng quán: múi rộng theo tỉ lệ trúng
function wheelSlices(items) {
  let angle = 0;
  return items.map((f) => ({ f, from: angle, to: (angle += f.probability * 360) }));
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

function wheelSvg(items) {
  const at = (deg, r) => { const a = (deg * Math.PI) / 180; return [r * Math.sin(a), -r * Math.cos(a)].map((x) => x.toFixed(3)).join(" "); };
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

if (typeof module !== "undefined") module.exports = { wheelSlices, targetRotation, spinEase };
