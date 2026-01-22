#include "FileSystemHelper.h"
#include <algorithm>
#include <cctype>
#include <iostream>

#ifdef _WIN32
#pragma comment(lib, "shlwapi.lib")
#endif

using std::string;
using std::vector;

#ifdef _WIN32
time_t FileSystemHelper::fileTimeToTimeT(const FILETIME& ft) {
    ULARGE_INTEGER ull;
    ull.LowPart = ft.dwLowDateTime;
    ull.HighPart = ft.dwHighDateTime;

    // Конвертируем из 100-наносекундных интервалов с 1601-01-01
    // в секунды с 1970-01-01
    return static_cast<time_t>(ull.QuadPart / 10000000ULL - 11644473600ULL);
}

string FileSystemHelper::wstringToString(const std::wstring& wstr) {
    if (wstr.empty())
        return "";

    int size_needed = WideCharToMultiByte(CP_UTF8, 0, &wstr[0],
        static_cast<int>(wstr.size()),
        NULL, 0, NULL, NULL);
    string str(size_needed, 0);
    WideCharToMultiByte(CP_UTF8, 0, &wstr[0], static_cast<int>(wstr.size()),
        &str[0], size_needed, NULL, NULL);
    return str;
}

std::wstring FileSystemHelper::stringToWstring(const string& str) {
    if (str.empty())
        return L"";

    int size_needed = MultiByteToWideChar(CP_UTF8, 0, &str[0],
        static_cast<int>(str.size()), NULL, 0);
    std::wstring wstr(size_needed, 0);
    MultiByteToWideChar(CP_UTF8, 0, &str[0], static_cast<int>(str.size()),
        &wstr[0], size_needed);
    return wstr;
}
#endif

bool FileSystemHelper::directoryExists(const string& path) {
#ifdef _WIN32
    DWORD dwAttrib = GetFileAttributes(stringToWstring(path).c_str());
    return (dwAttrib != INVALID_FILE_ATTRIBUTES &&
        (dwAttrib & FILE_ATTRIBUTE_DIRECTORY));
#else
    struct stat info;
    if (stat(path.c_str(), &info) != 0)
        return false;
    return (info.st_mode & S_IFDIR) != 0;
#endif
}

bool FileSystemHelper::isRegularFile(const string& path) {
#ifdef _WIN32
    DWORD dwAttrib = GetFileAttributes(stringToWstring(path).c_str());
    return (dwAttrib != INVALID_FILE_ATTRIBUTES &&
        !(dwAttrib & FILE_ATTRIBUTE_DIRECTORY));
#else
    struct stat info;
    if (stat(path.c_str(), &info) != 0)
        return false;
    return S_ISREG(info.st_mode);
#endif
}

uint64_t FileSystemHelper::getFileSize(const string& path) {
#ifdef _WIN32
    WIN32_FILE_ATTRIBUTE_DATA fad;
    if (!GetFileAttributesEx(stringToWstring(path).c_str(),
        GetFileExInfoStandard, &fad))
        return 0;

    ULARGE_INTEGER size;
    size.HighPart = fad.nFileSizeHigh;
    size.LowPart = fad.nFileSizeLow;
    return size.QuadPart;
#else
    struct stat info;
    if (stat(path.c_str(), &info) != 0)
        return 0;
    return static_cast<uint64_t>(info.st_size);
#endif
}

time_t FileSystemHelper::getLastWriteTime(const string& path) {
#ifdef _WIN32
    WIN32_FILE_ATTRIBUTE_DATA fad;
    if (!GetFileAttributesEx(stringToWstring(path).c_str(),
        GetFileExInfoStandard, &fad))
        return 0;

    return fileTimeToTimeT(fad.ftLastWriteTime);
#else
    struct stat info;
    if (stat(path.c_str(), &info) != 0)
        return 0;
    return info.st_mtime;
#endif
}

string FileSystemHelper::getFileExtension(const string& path) {
    size_t dotPos = path.find_last_of('.');
    if (dotPos == string::npos)
        return "";

    string ext = path.substr(dotPos);
    std::transform(ext.begin(), ext.end(), ext.begin(),
        [](unsigned char c) { return std::tolower(c); });
    return ext;
}

void FileSystemHelper::findFilesRecursive(const string& directory,
    vector<FileData>& result) {
#ifdef _WIN32
    // Для Windows
    std::wstring searchPath = stringToWstring(directory + "\\*");

    WIN32_FIND_DATAW findData;
    HANDLE hFind = FindFirstFileW(searchPath.c_str(), &findData);

    if (hFind == INVALID_HANDLE_VALUE)
        return;

    do {
        // Пропускаем . и ..
        if (wcscmp(findData.cFileName, L".") == 0 ||
            wcscmp(findData.cFileName, L"..") == 0)
            continue;

        std::wstring wfilename = findData.cFileName;
        string filename = wstringToString(wfilename);
        string fullPath = directory + "\\" + filename;

        if (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
          
            findFilesRecursive(fullPath, result);
        }
        else {
           
            FileData fileData;
            fileData.path = fullPath;
            fileData.size = (static_cast<uint64_t>(findData.nFileSizeHigh) << 32) |
                findData.nFileSizeLow;
            fileData.lastWriteTime = fileTimeToTimeT(findData.ftLastWriteTime);
            fileData.extension = getFileExtension(filename);

            result.push_back(fileData);
        }
    } while (FindNextFileW(hFind, &findData) != 0);

    FindClose(hFind);
#else
    
    DIR* dir = opendir(directory.c_str());
    if (!dir)
        return;

    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL) {
     
        if (strcmp(entry->d_name, ".") == 0 ||
            strcmp(entry->d_name, "..") == 0)
            continue;

        string fullPath = directory + "/" + entry->d_name;

        struct stat statbuf;
        if (stat(fullPath.c_str(), &statbuf) != 0)
            continue;

        if (S_ISDIR(statbuf.st_mode)) {
           
            findFilesRecursive(fullPath, result);
        }
        else if (S_ISREG(statbuf.st_mode)) {
            
            FileData fileData;
            fileData.path = fullPath;
            fileData.size = static_cast<uint64_t>(statbuf.st_size);
            fileData.lastWriteTime = statbuf.st_mtime;
            fileData.extension = getFileExtension(entry->d_name);

            result.push_back(fileData);
        }
    }

    closedir(dir);
#endif
}

vector<FileSystemHelper::FileData> FileSystemHelper::getAllFiles(const string& directory) {
    vector<FileData> result;
    findFilesRecursive(directory, result);
    return result;
}