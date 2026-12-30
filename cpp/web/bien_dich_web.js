// Biên dịch lõi C++ thành WebAssembly cho trang web.
// Cần có Node.js và clang (kèm wasm-ld). Chạy: node cpp/web/bien_dich_web.js
// Kết quả ghi vào js/loi_cpp_wasm.js. Chỉ cần chạy lại khi sửa mã C++.
"use strict";
const { execFileSync } = require("child_process");
const fs = require("fs"), os = require("os"), path = require("path");

const root = path.join(__dirname, "..", "..");
const wasm = path.join(os.tmpdir(), "loi_cpp.wasm");
execFileSync(process.env.CLANG || "clang++", [
  "--target=wasm32", "-std=gnu++11", "-O2", "-ffreestanding", "-nostdlib",
  "-fno-exceptions", "-fno-rtti", "-fno-threadsafe-statics", "-fvisibility=hidden",
  "-Wall", "-Wextra",
  "-Wl,--no-entry", "-Wl,--export-dynamic", "-Wl,--allow-undefined-file=" + path.join(__dirname, "ham_trinh_duyet.txt"),
  "-Wl,--strip-all", "-Wl,-z,stack-size=262144",
  "-o", wasm, path.join(__dirname, "cau_noi_web.cpp"),
], { stdio: "inherit" });

const bytes = fs.readFileSync(wasm);
fs.unlinkSync(wasm);
fs.writeFileSync(path.join(root, "js", "loi_cpp_wasm.js"),
  "// Tệp này do máy tạo ra từ mã C++ trong thư mục cpp (xem cpp/web/bien_dich_web.js), không sửa tay.\n" +
  `const LOI_CPP_WASM = "${bytes.toString("base64")}";\n` +
  'if (typeof module !== "undefined") module.exports = LOI_CPP_WASM;\n');
console.log(`Đã tạo js/loi_cpp_wasm.js từ ${bytes.length} byte WebAssembly.`);
