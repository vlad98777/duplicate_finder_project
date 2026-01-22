#ifndef DUPLICATEFINDER_H
#define DUPLICATEFINDER_H

#include "FileInfo.h"
#include "FilterSettings.h"
#include "HashCalculator.h"
#include "FileSystemHelper.h"
#include <unordered_map>
#include <vector>
#include <string>

class DuplicateFinder {
private:
    FilterSettings filters;

    std::string formatSize(uint64_t size);
    std::string getCurrentDateTime();
    std::string escapeJson(const std::string& str);

public:
    DuplicateFinder(const FilterSettings& filterSettings = FilterSettings());

    std::vector<FileInfo> scanDirectory(const std::string& directory);

    std::unordered_map<std::string, std::vector<std::string>>
        findDuplicates(const std::vector<FileInfo>& files);

    bool verifyDuplicates(const std::vector<std::string>& paths);

    void printResults(const std::unordered_map<std::string,
        std::vector<std::string>>&duplicates);

    void saveToJson(const std::unordered_map<std::string,
        std::vector<std::string>>&duplicates,
        const std::string& outputPath);

    void saveToHtml(const std::unordered_map<std::string,
        std::vector<std::string>>&duplicates,
        const std::string& outputPath);
};

#endif // DUPLICATEFINDER_H