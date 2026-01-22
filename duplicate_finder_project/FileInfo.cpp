#include "FileInfo.h"
#include <algorithm>
#include <cctype>
#include <iomanip>
#include <sstream>
#include <ctime>

using std::string;
using std::transform;

FileInfo::FileInfo(const string& p, uint64_t s, time_t time)
    : path(p), size(s), lastWriteTime(time) {

    
    size_t dotPos = p.find_last_of('.');
    if (dotPos != string::npos) {
        extension = p.substr(dotPos);
        transform(extension.begin(), extension.end(), extension.begin(),
            [](unsigned char c) { return std::tolower(c); });
    }
}

string FileInfo::getTimeString() const {
    struct tm timeinfo;
#ifdef _WIN32
    localtime_s(&timeinfo, &lastWriteTime);
#else
    localtime_r(&lastWriteTime, &timeinfo);
#endif

    char buffer[80];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &timeinfo);
    return string(buffer);
}