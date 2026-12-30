// LÕI C++: nạp mã C++ đã biên dịch (WebAssembly) và trao đổi dữ liệu với nó.
// Các hàm gọi được qua biến "cpp" được viết trong cpp/web/cau_noi_web.cpp.
"use strict";
if (typeof module !== "undefined") globalThis.LOI_CPP_WASM = require("./loi_cpp_wasm.js");

async function startCpp() {
  const bytes = Uint8Array.from(atob(LOI_CPP_WASM), (c) => c.charCodeAt(0));
  // C++ mượn ba hàm lượng giác của trình duyệt
  const { instance } = await WebAssembly.instantiate(bytes, { env: { sin: Math.sin, cos: Math.cos, asin: Math.asin } });
  globalThis.cpp = instance.exports;
  cpp.start();
}

// Ghi các chuỗi nối tiếp nhau vào bộ nhớ của C++. Trả về độ dài (byte) của từng chuỗi.
function sendText(...texts) {
  const parts = texts.map((t) => new TextEncoder().encode(t));
  const sizes = parts.map((p) => p.length), total = sizes.reduce((a, b) => a + b, 0);
  const at = cpp.textBuffer(total);
  let from = 0;
  for (const p of parts) {
    new Uint8Array(cpp.memory.buffer, at + from, p.length).set(p);
    from += p.length;
  }
  return sizes;
}

// Đọc n số mà C++ vừa trả về
function readNumbers(n) {
  return Array.from(new Float64Array(cpp.memory.buffer, cpp.output(), n));
}

if (typeof module !== "undefined") module.exports = { startCpp, sendText, readNumbers };
