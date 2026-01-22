#ifndef FILTERSETTINGS_H
#define FILTERSETTINGS_H

#include "FileInfo.h"
#include <vector>
#include <string>
#include <climits>

class FilterSettings {
public:
    std::vector<std::string> extensions;
    uint64_t minSize = 0;
    uint64_t maxSize = ULLONG_MAX;
    bool filterByDate = false;
    time_t minDate = 0;
    time_t maxDate = 0;
    bool skipHidden = true;

    bool passesFilter(const FileInfo& fileInfo) const;
};

#endif // FILTERSETTINGS_H