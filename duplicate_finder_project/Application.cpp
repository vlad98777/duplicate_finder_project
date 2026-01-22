#include "Application.h"
#include "FileSystemHelper.h"
#include <iostream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <chrono>
#include <iomanip>

using std::cout;
using std::cerr;
using std::endl;
using std::string;
using std::vector;
using std::stringstream;

void Application::run(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage();
        return;
    }

    string directory = argv[1];
    if (!FileSystemHelper::directoryExists(directory)) {
        cerr << "Ошибка: указанная директория не существует" << endl;
        return;
    }

    FilterSettings filters;
    string outputFormat = "console";
    string outputFile;

    for (int i = 2; i < argc; i++) {
        string arg = argv[i];

        if (arg == "--ext" && i + 1 < argc) {
            parseExtensions(argv[++i], filters.extensions);
        }
        else if (arg == "--min-size" && i + 1 < argc) {
            filters.minSize = parseSize(argv[++i]);
        }
        else if (arg == "--max-size" && i + 1 < argc) {
            filters.maxSize = parseSize(argv[++i]);
        }
        else if (arg == "--output" && i + 1 < argc) {
            outputFile = argv[++i];
            size_t dotPos = outputFile.find_last_of('.');
            if (dotPos != string::npos) {
                string ext = outputFile.substr(dotPos);
                if (ext == ".json") {
                    outputFormat = "json";
                }
                else if (ext == ".html") {
                    outputFormat = "html";
                }
            }
        }
        else if (arg == "--skip-hidden") {
            filters.skipHidden = true;
        }
        else if (arg == "--include-hidden") {
            filters.skipHidden = false;
        }
    }

    DuplicateFinder finder(filters);

    cout << "Сканирование директории: " << directory << endl;
    cout << "Применяемые фильтры:\n";
    if (!filters.extensions.empty()) {
        cout << "  Расширения: ";
        for (const auto& ext : filters.extensions) {
            cout << ext << " ";
        }
        cout << endl;
    }
    if (filters.minSize > 0) {
        cout << "  Мин. размер: " << formatSize(filters.minSize) << endl;
    }
    if (filters.maxSize < ULLONG_MAX) {
        cout << "  Макс. размер: " << formatSize(filters.maxSize) << endl;
    }
    cout << endl;

    auto startTime = std::chrono::high_resolution_clock::now();
    auto files = finder.scanDirectory(directory);
    auto scanTime = std::chrono::high_resolution_clock::now();

    cout << "Найдено файлов (после фильтрации): " << files.size() << endl;

    if (files.empty()) {
        cout << "Нет файлов для анализа." << endl;
        return;
    }

    auto duplicates = finder.findDuplicates(files);
    auto findTime = std::chrono::high_resolution_clock::now();

    if (outputFormat == "console") {
        finder.printResults(duplicates);
    }
    else if (outputFormat == "json" && !outputFile.empty()) {
        finder.saveToJson(duplicates, outputFile);
    }
    else if (outputFormat == "html" && !outputFile.empty()) {
        finder.saveToHtml(duplicates, outputFile);
    }

    auto totalDuration = std::chrono::duration_cast<std::chrono::milliseconds>(findTime - startTime);
    auto scanDuration = std::chrono::duration_cast<std::chrono::milliseconds>(scanTime - startTime);
    auto findDuration = std::chrono::duration_cast<std::chrono::milliseconds>(findTime - scanTime);

    cout << "\n=== СТАТИСТИКА ===\n";
    cout << "Время сканирования: " << scanDuration.count() << " мс\n";
    cout << "Время поиска дубликатов: " << findDuration.count() << " мс\n";
    cout << "Общее время: " << totalDuration.count() << " мс" << endl;
}

void Application::printUsage() {
    cout << "Использование: duplicate_finder <директория> [опции]\n\n";
    cout << "Опции:\n";
    cout << "  --ext <список>        Фильтр по расширениям (через запятую)\n";
    cout << "                         Пример: --ext .jpg,.png,.gif\n";
    cout << "  --min-size <размер>   Минимальный размер файла\n";
    cout << "                         Пример: --min-size 1MB\n";
    cout << "  --max-size <размер>   Максимальный размер файла\n";
    cout << "                         Пример: --max-size 100MB\n";
    cout << "  --output <файл>       Сохранить результаты в файл\n";
    cout << "                         Поддерживаются форматы: .json, .html\n";
    cout << "  --skip-hidden         Пропускать скрытые файлы (по умолчанию)\n";
    cout << "  --include-hidden      Включать скрытые файлы\n\n";
    cout << "Примеры:\n";
    cout << "  duplicate_finder C:\\Users\\User\\Documents --ext .txt,.doc\n";
    cout << "  duplicate_finder /home/user/photos --output results.json\n";
}

void Application::parseExtensions(const string& extList, vector<string>& extensions) {
    stringstream ss(extList);
    string ext;
    while (std::getline(ss, ext, ',')) {
        std::transform(ext.begin(), ext.end(), ext.begin(),
            [](unsigned char c) { return std::tolower(c); });
        if (!ext.empty() && ext[0] != '.') {
            ext = "." + ext;
        }
        extensions.push_back(ext);
    }
}

uint64_t Application::parseSize(const string& sizeStr) {
    string numStr;
    string unitStr;

    for (char c : sizeStr) {
        if (std::isdigit(c) || c == '.') {
            numStr += c;
        }
        else if (std::isalpha(c)) {
            unitStr += std::tolower(c);
        }
    }

    if (numStr.empty()) return 0;

    double num = std::stod(numStr);
    uint64_t multiplier = 1;

    if (unitStr == "kb" || unitStr == "k") {
        multiplier = 1024;
    }
    else if (unitStr == "mb" || unitStr == "m") {
        multiplier = 1024 * 1024;
    }
    else if (unitStr == "gb" || unitStr == "g") {
        multiplier = 1024 * 1024 * 1024;
    }
    else if (unitStr == "tb" || unitStr == "t") {
        multiplier = 1024ULL * 1024 * 1024 * 1024;
    }

    return static_cast<uint64_t>(num * multiplier);
}

string Application::formatSize(uint64_t size) {
    const char* units[] = { "B", "KB", "MB", "GB" };
    int unitIndex = 0;
    double sizeFormatted = static_cast<double>(size);

    while (sizeFormatted >= 1024 && unitIndex < 3) {
        sizeFormatted /= 1024;
        unitIndex++;
    }

    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << sizeFormatted << " " << units[unitIndex];
    return oss.str();
}