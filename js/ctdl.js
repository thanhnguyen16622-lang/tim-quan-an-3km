// TẦNG CẤU TRÚC DỮ LIỆU: Haversine, KD-Tree, Min-Heap, Hash Table, Linked List, Stack.
// Tất cả tự cài đặt, không dùng thư viện.
"use strict";

// ---------- Khoảng cách địa lý ----------
const R_EARTH = 6371;
const rad = (d) => (d * Math.PI) / 180;
const deg = (r) => (r * 180) / Math.PI;

// Khoảng cách đường chim bay (km). O(1)
function haversine(lat1, lon1, lat2, lon2) {
  const a = Math.sin(rad(lat2 - lat1) / 2) ** 2 +
    Math.cos(rad(lat1)) * Math.cos(rad(lat2)) * Math.sin(rad(lon2 - lon1) / 2) ** 2;
  return 2 * R_EARTH * Math.asin(Math.sqrt(Math.min(1, a)));
}

// Khung chữ nhật chứa trọn hình tròn: low/high = [vĩ độ, kinh độ]
function boundingBox(lat, lon, km) {
  const ang = km / R_EARTH, eps = 1e-9;
  const dLat = deg(ang);
  const ratio = Math.sin(Math.min(ang, Math.PI / 2)) / Math.max(Math.cos(rad(lat)), 1e-12);
  const dLon = ratio < 1 ? deg(Math.asin(ratio)) : 180;
  return { low: [lat - dLat - eps, lon - dLon - eps], high: [lat + dLat + eps, lon + dLon + eps] };
}

// ---------- KD-Tree 2 chiều ----------
// Tầng chẵn chia theo vĩ độ (trục 0), tầng lẻ theo kinh độ (trục 1).
// Bất biến: cây trái < nút, cây phải >= nút (theo trục của nút).
class KDNode {
  constructor(item, axis) {
    this.axis = axis;
    this.left = null;
    this.right = null;
    this.set(item);
  }
  set(item) {
    this.item = item;
    this.point = [item.lat, item.lon];
  }
}

class RestaurantKDTree {
  constructor(items = []) { this.visited = 0; this.build(items); }

  // Dựng cây cân bằng bằng trung vị. O(N log² N)
  build(items) {
    this.size = items.length;
    this.root = this._build([...items], 0);
  }
  _build(items, axis) {
    if (!items.length) return null;
    const v = (r) => (axis === 0 ? r.lat : r.lon);
    items.sort((a, b) => v(a) - v(b));
    let mid = items.length >> 1;
    while (mid > 0 && v(items[mid - 1]) === v(items[mid])) mid--; // giữ bất biến "trái < nút"
    const node = new KDNode(items[mid], axis);
    node.left = this._build(items.slice(0, mid), 1 - axis);
    node.right = this._build(items.slice(mid + 1), 1 - axis);
    return node;
  }

  // Thêm một quán. Trung bình O(log N)
  insert(item) {
    this.size++;
    if (!this.root) { this.root = new KDNode(item, 0); return; }
    const p = [item.lat, item.lon];
    let node = this.root, depth = 2;
    for (;;) {
      const side = p[node.axis] < node.point[node.axis] ? "left" : "right";
      if (!node[side]) { node[side] = new KDNode(item, 1 - node.axis); break; }
      node = node[side];
      depth++;
    }
    // Cây lệch quá nhiều thì dựng lại cho cân bằng
    if (depth > 3 * Math.log2(this.size + 1) + 8) this.build(this.toArray());
  }

  // Xóa một quán theo tọa độ + mã. Trả về true nếu tìm thấy
  remove(item) {
    this._found = false;
    this.root = this._remove(this.root, [item.lat, item.lon], item.id);
    if (this._found) this.size--;
    return this._found;
  }
  _remove(node, p, id) {
    if (!node) return null;
    if (node.item.id === id && node.point[0] === p[0] && node.point[1] === p[1]) {
      this._found = true;
      if (!node.left && !node.right) return null;
      if (!node.right) { node.right = node.left; node.left = null; } // không nối thẳng được như BST
      const m = this._findMin(node.right, node.axis).item;
      node.set(m);
      node.right = this._remove(node.right, [m.lat, m.lon], m.id);
      return node;
    }
    if (p[node.axis] < node.point[node.axis]) node.left = this._remove(node.left, p, id);
    else node.right = this._remove(node.right, p, id);
    return node;
  }
  _findMin(node, axis) {
    let best = node;
    // Nút chia đúng trục cần tìm thì min không thể nằm bên phải
    for (const child of node.axis === axis ? [node.left] : [node.left, node.right]) {
      if (!child) continue;
      const m = this._findMin(child, axis);
      if (m.point[axis] < best.point[axis]) best = m;
    }
    return best;
  }

  // Tìm trong bán kính: cắt tỉa bằng khung chữ nhật, kiểm tra lại bằng Haversine.
  // Trung bình O(√N + k). Trả về [{ distance, r }]
  queryRadius(lat, lon, km) {
    const { low, high } = boundingBox(lat, lon, km);
    const out = [], stack = this.root ? [this.root] : [];
    this.visited = 0;
    while (stack.length) {
      const n = stack.pop(), p = n.point, a = n.axis;
      this.visited++;
      if (low[0] <= p[0] && p[0] <= high[0] && low[1] <= p[1] && p[1] <= high[1]) {
        const distance = haversine(lat, lon, p[0], p[1]);
        if (distance <= km) out.push({ distance, r: n.item });
      }
      if (n.left && low[a] < p[a]) stack.push(n.left);
      if (n.right && high[a] >= p[a]) stack.push(n.right);
    }
    return out;
  }

  toArray() {
    const out = [], stack = this.root ? [this.root] : [];
    while (stack.length) {
      const n = stack.pop();
      out.push(n.item);
      if (n.left) stack.push(n.left);
      if (n.right) stack.push(n.right);
    }
    return out;
  }
  height(n = this.root) { return n ? 1 + Math.max(this.height(n.left), this.height(n.right)) : 0; }

  // Các đoạn thẳng chia không gian, để vẽ minh họa lên bản đồ
  splitLines(low, high, maxDepth) {
    const lines = [];
    const walk = (n, lo, hi, depth) => {
      if (!n || depth >= maxDepth || lo[0] > hi[0] || lo[1] > hi[1]) return;
      const a = n.axis, v = n.point[a];
      if (v > lo[a] && v < hi[a]) {
        const from = [...lo], to = [...hi];
        from[a] = to[a] = v;
        lines.push({ from, to, axis: a, depth });
      }
      const leftHi = [...hi], rightLo = [...lo];
      leftHi[a] = Math.min(hi[a], v);
      rightLo[a] = Math.max(lo[a], v);
      walk(n.left, lo, leftHi, depth + 1);
      walk(n.right, rightLo, hi, depth + 1);
    };
    walk(this.root, low, high, 0);
    return lines;
  }
}

// ---------- Min-Heap ----------
// before(a, b) = true nếu a phải ra trước b
class MinHeap {
  constructor(before, items = []) {
    this.before = before;
    this.a = [...items];
    for (let i = (this.a.length >> 1) - 1; i >= 0; i--) this._down(i); // dựng heap O(n)
  }
  get size() { return this.a.length; }
  _swap(i, j) { [this.a[i], this.a[j]] = [this.a[j], this.a[i]]; }

  push(x) { // O(log n)
    let i = this.a.push(x) - 1;
    while (i > 0) {
      const parent = (i - 1) >> 1;
      if (!this.before(this.a[i], this.a[parent])) break;
      this._swap(i, parent);
      i = parent;
    }
  }
  pop() { // O(log n)
    if (!this.a.length) return undefined;
    this._swap(0, this.a.length - 1);
    const top = this.a.pop();
    this._down(0);
    return top;
  }
  _down(i) {
    for (;;) {
      let s = i;
      for (const c of [2 * i + 1, 2 * i + 2])
        if (c < this.a.length && this.before(this.a[c], this.a[s])) s = c;
      if (s === i) return;
      this._swap(i, s);
      i = s;
    }
  }
}

const scoreOf = (r) => r.rating ?? -1; // quán chưa có điểm xếp sau
const nearerFirst = (a, b) =>
  a.distance !== b.distance ? a.distance < b.distance
    : scoreOf(a.r) !== scoreOf(b.r) ? scoreOf(a.r) > scoreOf(b.r) : a.r.id < b.r.id;
const betterFirst = (a, b) =>
  scoreOf(a.r) !== scoreOf(b.r) ? scoreOf(a.r) > scoreOf(b.r)
    : a.distance !== b.distance ? a.distance < b.distance : a.r.id < b.r.id;

// Lấy K quán đứng đầu. O(n + K log n)
function topK(items, k, by = "distance") {
  const heap = new MinHeap(by === "rating" ? betterFirst : nearerFirst, items);
  const out = [];
  while (out.length < k && heap.size) out.push(heap.pop());
  return out;
}

// ---------- Bảng băm (nối chuỗi) ----------
class HashTable {
  constructor(capacity = 16) {
    this.buckets = Array.from({ length: capacity }, () => []);
    this.size = 0;
  }
  _bucket(key) {
    let h = 0;
    for (let i = 0; i < key.length; i++) h = (Math.imul(h, 31) + key.charCodeAt(i)) >>> 0;
    return this.buckets[h % this.buckets.length];
  }
  put(key, value) { // trung bình O(1)
    const b = this._bucket(key), e = b.find((x) => x[0] === key);
    if (e) { e[1] = value; return; }
    b.push([key, value]);
    if (++this.size > 0.75 * this.buckets.length) this._resize();
  }
  get(key) {
    const e = this._bucket(key).find((x) => x[0] === key);
    return e ? e[1] : undefined;
  }
  has(key) { return this._bucket(key).some((x) => x[0] === key); }
  remove(key) {
    const b = this._bucket(key), i = b.findIndex((x) => x[0] === key);
    if (i < 0) return false;
    b.splice(i, 1);
    this.size--;
    return true;
  }
  values() { return this.buckets.flatMap((b) => b.map((e) => e[1])); }
  _resize() {
    const old = this.buckets.flat();
    this.buckets = Array.from({ length: this.buckets.length * 2 }, () => []);
    for (const e of old) this._bucket(e[0]).push(e);
  }
}

// ---------- Danh sách liên kết & ngăn xếp ----------
class LinkedList {
  constructor() { this.clear(); }
  clear() { this.head = null; this.size = 0; }
  addFirst(data) { this.head = { data, next: this.head }; this.size++; }
  removeFirst() {
    if (!this.head) return undefined;
    const { data, next } = this.head;
    this.head = next;
    this.size--;
    return data;
  }
  first(limit) {
    const out = [];
    for (let n = this.head; n && out.length < limit; n = n.next) out.push(n.data);
    return out;
  }
}

class HistoryStack { // LIFO, push/pop O(1)
  constructor() { this.list = new LinkedList(); }
  push(x) { this.list.addFirst(x); }
  pop() { return this.list.removeFirst(); }
  clear() { this.list.clear(); }
  get size() { return this.list.size; }
}

if (typeof module !== "undefined")
  module.exports = { haversine, boundingBox, RestaurantKDTree, MinHeap, topK, HashTable, LinkedList, HistoryStack };
