#include "FilterSettings.h"
#include <algorithm>
#include <cctype>

using std::string;
using std::vector;

bool FilterSettings::passesFilter(const FileInfo& fileInfo) const {
    if (fileInfo.size < minSize || fileInfo.size > maxSize) {
        return false;
    }

    if (!extensions.empty()) {
        bool extMatch = false;
        for (const auto& ext : extensions) {
            if (fileInfo.extension == ext) {
                extMatch = true;
                break;
            }
        }
        if (!extMatch) return false;
    }

    if (filterByDate) {
        if (fileInfo.lastWriteTime < minDate || fileInfo.lastWriteTime > maxDate) {
            return false;
        }
    }

    if (skipHidden) {
        string filename = fileInfo.path;
        size_t slashPos = filename.find_last_of("/\\");
        if (slashPos != string::npos) {
            filename = filename.substr(slashPos + 1);
        }
        if (!filename.empty() && filename[0] == '.') {
            return false;
        }
    }

    return true;
}