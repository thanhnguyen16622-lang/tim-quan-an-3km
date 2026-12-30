// QUÁN GẦN ĐÂY - tìm quán ăn trong bán kính 3 km. Điểm khởi chạy chương trình Console.
// Thực hiện: Nguyễn Thành Nguyên, Ngô Phúc Khang
#ifdef _MSC_VER
#pragma execution_character_set("utf-8")
#define _CRT_SECURE_NO_WARNINGS
#endif
// Biên dịch: g++ -std=gnu++11 -O2 -static main.cpp -o quan_gan_day
#include "giao_dien/man_hinh_console.h"

int main() {
    setupConsole();
    if (!enterProjectDir()) {
        std::cout << "Không tìm thấy thư mục data. Hãy giải nén đủ các tệp rồi chạy lại.\n";
        std::cin.get();
        return 1;
    }
    try {
        RestaurantService service("data");
        ConsoleApp(service).run();
    } catch (const std::exception& e) {
        std::cout << "Lỗi: " << e.what() << "\nNếu tệp data/quan_an.json bị hỏng, hãy xóa tệp đó rồi chạy lại.\n";
        std::cin.get();
        return 1;
    }
    return 0;
}
