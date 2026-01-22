#include "Application.h"
#include <iostream>
#include <windows.h>

int main(int argc, char* argv[]) {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    std::cout << "=== Duplicate File Finder ===\n" << std::endl;

    Application app;
    app.run(argc, argv);

    std::cout << "\n=== Программа завершена ===" << std::endl;

    
#ifdef _WIN32
    std::cout << "\nНажмите Enter для выхода...";
    std::cin.get();
#endif

    return 0;
}