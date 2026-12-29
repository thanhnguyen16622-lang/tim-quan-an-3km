// Tìm quán ăn trong bán kính 3 km - điểm khởi chạy.
#ifdef _MSC_VER
#pragma execution_character_set("utf-8")
#define _CRT_SECURE_NO_WARNINGS
#endif
// Biên dịch: g++ -std=gnu++11 -O2 -static main.cpp -o tim_quan_an
#include "giao_dien/console.h"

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
