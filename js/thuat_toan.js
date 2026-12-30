// TAB THUẬT TOÁN: liệt kê thuật toán theo nhóm, cho biết dùng ở đâu, và đo tốc độ ngay trên máy người dùng.
"use strict";

// [tên, độ phức tạp, dùng để làm gì]
const ALGORITHMS = [
  { name: "Tìm kiếm", files: "thuat_toan/tim_kiem.h và các cây trong ctdl", items: [
    ["Tìm trong bán kính trên KD-Tree", "O(√N + k)", "Tìm quán quanh bạn mà không phải xét hết cả thành phố."],
    ["Tìm K quán gần nhất trên KD-Tree", "O(log N + K log K)", "Gợi ý quán ngoài bán kính khi quanh bạn có ít quán."],
    ["Tìm theo tiền tố trên cây Trie", "O(số chữ đã gõ)", "Gợi ý tên quán khi bạn đang gõ."],
    ["Tìm chuỗi con KMP", "O(n + m)", "Tìm một đoạn bất kỳ trong tên quán ở tab Quản lý."],
    ["Tra bảng băm", "O(1)", "Tìm quán theo mã, lọc theo loại món và nền tảng."],
    ["Tìm kiếm nhị phân", "O(log n)", "Xác định múi vòng xoay mà kim chỉ vào."],
    ["Tìm kiếm tuần tự", "O(n)", "Chỉ dùng làm mốc để so tốc độ với KD-Tree."],
  ], test: ["So KD-Tree với tìm tuần tự", testSearchSpeed] },
  { name: "Sắp xếp", files: "thuat_toan/sap_xep.h, ctdl/heap.h, ctdl/cay_avl.h", items: [
    ["Min-Heap lấy Top-K", "O(n + K log n)", "Chọn K quán gần nhất hoặc điểm cao nhất để hiển thị."],
    ["Cây AVL", "O(log n)", "Giữ danh sách quán theo thứ tự A–Z mỗi khi thêm, xóa."],
    ["Merge Sort", "O(n log n)", "Xếp các khu nhiều quán từ đông tới ít."],
    ["Quickselect", "O(n)", "Lấy trung vị khi dựng KD-Tree và khi ước tính giờ mở cửa."],
    ["Quick Sort", "O(n log n)", "Xếp quán theo mã khi bản Console lưu tệp."],
    ["Insertion Sort", "O(n²)", "Xếp các đoạn ngắn bên trong Quick Sort."],
    ["Heap Sort", "O(n log n)", "So tốc độ với các cách trên."],
  ], test: ["So 4 thuật toán sắp xếp", testSortSpeed] },
  { name: "Đồ thị", files: "ctdl/do_thi.h, thuat_toan/duyet_do_thi.h", items: [
    ["Dijkstra", "O((V + E) log V)", "Tìm lộ trình ăn uống ngắn nhất ở tab Khám phá. Dùng Min-Heap."],
    ["Duyệt theo chiều rộng (BFS)", "O(V + E)", "Gom các quán nằm sát nhau thành khu. Dùng hàng đợi."],
  ] },
  { name: "So khớp tên quán", files: "thuat_toan/so_khop_ten.h", items: [
    ["Khoảng cách Levenshtein", "O(|a| · |b|)", "Quy hoạch động, đo hai từ khác nhau mấy ký tự."],
    ["Hệ số Dice", "O(số từ)", "Đo độ giống nhau của hai tên để gộp quán bị ghi trùng."],
  ] },
  { name: "Chọn ngẫu nhiên và khoảng cách", files: "thuat_toan/chon_ngau_nhien.h, thuat_toan/khoang_cach.h", items: [
    ["Roulette Wheel Selection", "O(n)", "Vòng xoay: quán gần và điểm cao dễ trúng hơn."],
    ["Haversine", "O(1)", "Khoảng cách đường chim bay giữa hai tọa độ."],
  ] },
  { name: "Quản lý dữ liệu", files: "ctdl/ngan_xep.h, ctdl/danh_sach_lien_ket.h, ctdl/mang_dong.h", items: [
    ["Ngăn xếp trên danh sách liên kết", "O(1)", "Hoàn tác thêm, sửa, xóa."],
    ["Mảng động", "O(1) khi thêm cuối", "Chứa mọi danh sách trong phần C++."],
  ] },
];

function setupAlgorithms() {
  $("algorithms").innerHTML = ALGORITHMS.map((g, i) => `<div class="group"><h2>${g.name}</h2>
    <ul class="list">${g.items.map(([name, cost, use]) => `<li><b>${name}</b><code>${cost}</code><small>${use}</small></li>`).join("")}
      <li><small>Mã nguồn: ${g.files}</small></li></ul>
    ${g.test ? `<div class="controls"><button class="primary" data-test="${i}">${g.test[0]}</button></div><div id="test${i}" aria-live="polite"></div>` : ""}</div>`).join("");
  $("algorithms").onclick = (e) => {
    const i = e.target.dataset.test;
    if (!i) return;
    e.target.disabled = true;
    $("test" + i).innerHTML = '<p class="summary">Đang đo...</p>';
    setTimeout(() => { // nhường trình duyệt vẽ chữ "Đang đo"
      $("test" + i).innerHTML = ALGORITHMS[i].test[1]();
      e.target.disabled = false;
    }, 50);
  };
}

// Thời gian trung bình (micro giây) của một lần chạy: lặp nhiều lần vì đồng hồ của trình duyệt chỉ chính xác tới 0,1–1 ms
function timeOf(run, minMs = 40) {
  let times = 1;
  while (true) {
    const start = performance.now();
    for (let i = 0; i < times; i++) run();
    const ms = performance.now() - start;
    if (ms >= minMs) return (ms * 1000) / times;
    times *= ms > 1 ? Math.ceil(minMs / ms) + 1 : 8;
  }
}
const numberText = (x) => x.toLocaleString("vi-VN", { maximumFractionDigits: x < 100 ? 1 : 0 });

function testSearchSpeed() {
  const queries = 300;
  const rows = [1000, 2000, 5000, 10000].map((n) => {
    cpp.prepareSearchTest(n, queries, 42);
    const linear = timeOf(cpp.runLinearSearch) / queries, expect = cpp.averageFound();
    const tree = timeOf(cpp.runTreeSearch) / queries;
    if (cpp.averageFound() !== expect) throw new Error("Hai cách tìm cho kết quả khác nhau");
    return `<tr><td>${numberText(n)}</td><td>${numberText(tree)}</td><td>${numberText(linear)}</td><td>${numberText(linear / tree)} lần</td><td>${numberText(cpp.averageVisited())}</td></tr>`;
  });
  return `<table><tr><th>Số quán</th><th>KD-Tree (µs)</th><th>Tuần tự (µs)</th><th>Nhanh hơn</th><th>Quán phải xét</th></tr>${rows.join("")}</table>
    <div class="controls"><p class="hint">Tìm trong 3 km trên dữ liệu ngẫu nhiên rộng 40 × 40 km, trung bình ${queries} lần tìm. Hai cách luôn ra cùng kết quả.</p></div>`;
}

function testSortSpeed() {
  const kinds = ["ngẫu nhiên", "gần đúng thứ tự", "ngược thứ tự"];
  const rows = [[1000, 0], [5000, 0], [5000, 1], [5000, 2], [20000, 0]].map(([n, kind]) => {
    cpp.prepareSortTest(n, kind, 7);
    const copy = timeOf(cpp.resetSortTest, 10); // thời gian chép lại dữ liệu chưa xếp, trừ ra khỏi kết quả
    const cells = [0, 1, 2, 3].map((algorithm) => {
      const us = timeOf(() => { cpp.resetSortTest(); cpp.runSortTest(algorithm); }, 25) - copy;
      if (!cpp.isSorted()) throw new Error("Kết quả sắp xếp sai");
      return `<td>${numberText(Math.max(us, 0))}</td>`;
    });
    return `<tr><td>${numberText(n)}<br><small>${kinds[kind]}</small></td>${cells.join("")}</tr>`;
  });
  return `<table><tr><th>Số quán</th><th>Insertion (µs)</th><th>Merge (µs)</th><th>Quick (µs)</th><th>Heap (µs)</th></tr>${rows.join("")}</table>
    <div class="controls"><p class="hint">Thời gian xếp các quán theo khoảng cách (µs = phần triệu giây). Insertion Sort rất chậm khi có nhiều quán, nhưng nhanh nhất khi dữ liệu đã gần đúng thứ tự.</p></div>`;
}
