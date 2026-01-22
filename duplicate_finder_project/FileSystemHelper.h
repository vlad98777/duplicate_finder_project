#ifndef FILESYSTEMHELPER_H
#define FILESYSTEMHELPER_H

#include <string>
#include <vector>
#include <ctime>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shlwapi.h>
#else
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cstring>  // для strcmp
#endif

class FileSystemHelper {
public:
    // Информация о файле
    struct FileData {
        std::string path;
        uint64_t size;
        time_t lastWriteTime;
        std::string extension;
    };

    
    static std::vector<FileData> getAllFiles(const std::string& directory);

    
    static bool directoryExists(const std::string& path);

    
    static bool isRegularFile(const std::string& path);

    
    static uint64_t getFileSize(const std::string& path);

    
    static time_t getLastWriteTime(const std::string& path);

    
    static std::string getFileExtension(const std::string& path);

private:
    
    static void findFilesRecursive(const std::string& directory,
        std::vector<FileData>& result);

#ifdef _WIN32
    
    static time_t fileTimeToTimeT(const FILETIME& ft);

    
    static std::string wstringToString(const std::wstring& wstr);

    
    static std::wstring stringToWstring(const std::string& str);
#endif
};

#endif // FILESYSTEMHELPER_H