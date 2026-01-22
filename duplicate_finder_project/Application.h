#ifndef APPLICATION_H
#define APPLICATION_H

#include "DuplicateFinder.h"
#include <string>
#include <vector>

class Application {
public:
    void run(int argc, char* argv[]);

private:
    void printUsage();
    void parseExtensions(const std::string& extList, std::vector<std::string>& extensions);
    uint64_t parseSize(const std::string& sizeStr);
    std::string formatSize(uint64_t size);
};

#endif // APPLICATION_H