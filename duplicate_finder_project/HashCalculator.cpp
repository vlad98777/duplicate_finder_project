#include "HashCalculator.h"
#include <fstream>
#include <iomanip>
#include <sstream>
#include <cstring>

using std::string;
using std::ifstream;
using std::ostringstream;

string HashCalculator::calculateHash(const string& path) {
    ifstream file(path, std::ios::binary);
    if (!file) {
        return "";
    }

    char buffer[BUFFER_SIZE];
    file.read(buffer, BUFFER_SIZE);
    std::streamsize bytesRead = file.gcount();

    uint64_t hash = 0;
    for (int i = 0; i < bytesRead; i++) {
        hash = hash * 31 + static_cast<unsigned char>(buffer[i]);
    }

   
    file.seekg(0, std::ios::end);
    uint64_t fileSize = file.tellg();
    hash = hash * 31 + (fileSize & 0xFFFFFFFF);
    hash = hash * 31 + (fileSize >> 32);

    ostringstream oss;
    oss << std::hex << std::setfill('0') << std::setw(16) << hash;
    return oss.str();
}

bool HashCalculator::compareFiles(const string& path1, const string& path2) {
    ifstream file1(path1, std::ios::binary | std::ios::ate);
    ifstream file2(path2, std::ios::binary | std::ios::ate);

    if (!file1 || !file2) {
        return false;
    }

    // Проверяем размеры
    if (file1.tellg() != file2.tellg()) {
        return false;
    }

    
    file1.seekg(0, std::ios::beg);
    file2.seekg(0, std::ios::beg);

    char buffer1[BUFFER_SIZE];
    char buffer2[BUFFER_SIZE];

    while (file1 && file2) {
        file1.read(buffer1, BUFFER_SIZE);
        file2.read(buffer2, BUFFER_SIZE);

        if (file1.gcount() != file2.gcount() ||
            std::memcmp(buffer1, buffer2, file1.gcount()) != 0) {
            return false;
        }
    }

    return true;
}