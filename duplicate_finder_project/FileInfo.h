#ifndef FILEINFO_H
#define FILEINFO_H

#include <string>
#include <ctime>

class FileInfo {
public:
    std::string path;
    uint64_t size;
    time_t lastWriteTime;
    std::string hash;
    std::string extension;

    FileInfo(const std::string& p, uint64_t s, time_t time);
    std::string getTimeString() const;
};

#endif // FILEINFO_H