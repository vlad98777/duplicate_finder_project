#include "DuplicateFinder.h"
#include <iostream>
#include <fstream>
#include <algorithm>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <cstring>
#include <ctime>

using std::cout;
using std::cerr;
using std::endl;
using std::string;
using std::vector;
using std::unordered_map;
using std::ofstream;
using std::ostringstream;

DuplicateFinder::DuplicateFinder(const FilterSettings& filterSettings)
    : filters(filterSettings) {
}

vector<FileInfo> DuplicateFinder::scanDirectory(const string& directory) {
    vector<FileInfo> files;

    if (!FileSystemHelper::directoryExists(directory)) {
        cerr << "Ошибка: директория не существует: " << directory << endl;
        return files;
    }

    auto fileDataList = FileSystemHelper::getAllFiles(directory);

    for (const auto& fileData : fileDataList) {
        FileInfo fileInfo(
            fileData.path,
            fileData.size,
            fileData.lastWriteTime
        );

        if (filters.passesFilter(fileInfo)) {
            files.push_back(fileInfo);
        }
    }

    return files;
}

unordered_map<string, vector<string>>
DuplicateFinder::findDuplicates(const vector<FileInfo>& files) {
    unordered_map<uint64_t, vector<FileInfo>> filesBySize;

    for (const auto& fileInfo : files) {
        filesBySize[fileInfo.size].push_back(fileInfo);
    }


    for (auto it = filesBySize.begin(); it != filesBySize.end(); ) {
        if (it->second.size() < 2) {
            it = filesBySize.erase(it);
        }
        else {
            ++it;
        }
    }

    unordered_map<string, vector<string>> duplicates;

    for (const auto& sizeGroup : filesBySize) {
        const auto& fileGroup = sizeGroup.second;
        unordered_map<string, vector<string>> hashMap;

        for (const auto& fileInfo : fileGroup) {
            string hash = HashCalculator::calculateHash(fileInfo.path);
            if (!hash.empty()) {
                hashMap[hash].push_back(fileInfo.path);
            }
        }

        for (const auto& hashGroup : hashMap) {
            const auto& paths = hashGroup.second;
            if (paths.size() > 1) {
                if (verifyDuplicates(paths)) {
                    duplicates[hashGroup.first] = paths;
                }
            }
        }
    }

    return duplicates;
}

bool DuplicateFinder::verifyDuplicates(const vector<string>& paths) {
    if (paths.size() < 2) return false;

    for (size_t i = 1; i < paths.size(); i++) {
        if (!HashCalculator::compareFiles(paths[0], paths[i])) {
            return false;
        }
    }

    return true;
}

void DuplicateFinder::printResults(const unordered_map<string,
    vector<string>>&duplicates) {
    if (duplicates.empty()) {
        cout << "Дубликаты не найдены." << endl;
        return;
    }

    cout << "\n=== НАЙДЕННЫЕ ДУБЛИКАТЫ ===\n" << endl;

    int groupNum = 1;
    for (const auto& hashGroup : duplicates) {
        const auto& hash = hashGroup.first;
        const auto& paths = hashGroup.second;

        cout << "Группа " << groupNum++ << " (хэш: " << hash.substr(0, 12) << "...):\n";
        for (const auto& path : paths) {
            uint64_t size = FileSystemHelper::getFileSize(path);
            cout << "  " << path
                << " [" << formatSize(size) << "]\n";
        }
        cout << endl;
    }

    cout << "Всего групп дубликатов: " << duplicates.size() << endl;
}

void DuplicateFinder::saveToJson(const unordered_map<string,
    vector<string>>&duplicates,
    const string& outputPath) {
    ofstream jsonFile(outputPath);
    if (!jsonFile) {
        cerr << "Ошибка при создании JSON файла" << endl;
        return;
    }

    jsonFile << "{\n";
    jsonFile << "  \"scan_date\": \"" << getCurrentDateTime() << "\",\n";
    jsonFile << "  \"total_groups\": " << duplicates.size() << ",\n";
    jsonFile << "  \"duplicates\": [\n";

    bool firstGroup = true;
    for (const auto& hashGroup : duplicates) {
        const auto& hash = hashGroup.first;
        const auto& paths = hashGroup.second;

        if (!firstGroup) {
            jsonFile << ",\n";
        }
        firstGroup = false;

        jsonFile << "    {\n";
        jsonFile << "      \"hash\": \"" << hash << "\",\n";
        jsonFile << "      \"files\": [\n";

        bool firstFile = true;
        for (const auto& path : paths) {
            if (!firstFile) {
                jsonFile << ",\n";
            }
            firstFile = false;

            uint64_t size = FileSystemHelper::getFileSize(path);
            jsonFile << "        {\n";
            jsonFile << "          \"path\": \"" << escapeJson(path) << "\",\n";
            jsonFile << "          \"size\": " << size << ",\n";
            jsonFile << "          \"size_human\": \"" << formatSize(size) << "\"\n";
            jsonFile << "        }";
        }

        jsonFile << "\n      ]\n";
        jsonFile << "    }";
    }

    jsonFile << "\n  ]\n";
    jsonFile << "}\n";

    cout << "Результаты сохранены в " << outputPath << endl;
}

void DuplicateFinder::saveToHtml(const unordered_map<string,
    vector<string>>&duplicates,
    const string& outputPath) {
    ofstream htmlFile(outputPath);
    if (!htmlFile) {
        cerr << "Ошибка при создании HTML файла" << endl;
        return;
    }

    htmlFile << "<!DOCTYPE html>\n";
    htmlFile << "<html>\n";
    htmlFile << "<head>\n";
    htmlFile << "  <meta charset=\"UTF-8\">\n";
    htmlFile << "  <title>Отчет о дубликатах файлов</title>\n";
    htmlFile << "  <style>\n";
    htmlFile << "    body { font-family: Arial, sans-serif; margin: 40px; }\n";
    htmlFile << "    .group { margin-bottom: 30px; border: 1px solid #ddd; padding: 15px; }\n";
    htmlFile << "    .hash { color: #666; font-size: 0.9em; margin-bottom: 10px; }\n";
    htmlFile << "    .file { margin-left: 20px; margin-bottom: 5px; }\n";
    htmlFile << "    .size { color: #888; font-size: 0.9em; }\n";
    htmlFile << "    h1 { color: #333; }\n";
    htmlFile << "    .summary { background-color: #f5f5f5; padding: 10px; margin-bottom: 20px; }\n";
    htmlFile << "  </style>\n";
    htmlFile << "</head>\n";
    htmlFile << "<body>\n";
    htmlFile << "  <h1>Отчет о дубликатах файлов</h1>\n";
    htmlFile << "  <div class=\"summary\">\n";
    htmlFile << "    <p>Дата сканирования: " << getCurrentDateTime() << "</p>\n";
    htmlFile << "    <p>Всего групп дубликатов: " << duplicates.size() << "</p>\n";
    htmlFile << "  </div>\n";

    int groupNum = 1;
    for (const auto& hashGroup : duplicates) {
        const auto& hash = hashGroup.first;
        const auto& paths = hashGroup.second;

        htmlFile << "  <div class=\"group\">\n";
        htmlFile << "    <h3>Группа " << groupNum++ << "</h3>\n";
        htmlFile << "    <div class=\"hash\">Хэш: " << hash.substr(0, 12) << "...</div>\n";

        for (const auto& path : paths) {
            uint64_t size = FileSystemHelper::getFileSize(path);
            htmlFile << "    <div class=\"file\">\n";
            htmlFile << "      " << path << "\n";
            htmlFile << "      <span class=\"size\">[" << formatSize(size) << "]</span>\n";
            htmlFile << "    </div>\n";
        }

        htmlFile << "  </div>\n";
    }

    htmlFile << "</body>\n";
    htmlFile << "</html>\n";

    cout << "Отчет сохранен в " << outputPath << endl;
}


string DuplicateFinder::formatSize(uint64_t size) {
    const char* units[] = { "B", "KB", "MB", "GB" };
    int unitIndex = 0;
    double sizeFormatted = static_cast<double>(size);

    while (sizeFormatted >= 1024 && unitIndex < 3) {
        sizeFormatted /= 1024;
        unitIndex++;
    }

    ostringstream oss;
    oss << std::fixed << std::setprecision(2) << sizeFormatted << " " << units[unitIndex];
    return oss.str();
}

string DuplicateFinder::getCurrentDateTime() {
    time_t now = time(0);
    struct tm timeinfo;
#ifdef _WIN32
    localtime_s(&timeinfo, &now);
#else
    localtime_r(&now, &timeinfo);
#endif

    char buffer[80];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &timeinfo);
    return string(buffer);
}

string DuplicateFinder::escapeJson(const string& str) {
    ostringstream oss;
    for (char c : str) {
        switch (c) {
        case '"': oss << "\\\""; break;
        case '\\': oss << "\\\\"; break;
        case '\b': oss << "\\b"; break;
        case '\f': oss << "\\f"; break;
        case '\n': oss << "\\n"; break;
        case '\r': oss << "\\r"; break;
        case '\t': oss << "\\t"; break;
        default: oss << c;
        }
    }
    return oss.str();
}