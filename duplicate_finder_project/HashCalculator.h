#ifndef HASHCALCULATOR_H
#define HASHCALCULATOR_H

#include <string>

class HashCalculator {
private:
    static const size_t BUFFER_SIZE = 8192;

public:
    static std::string calculateHash(const std::string& path);
    static bool compareFiles(const std::string& path1, const std::string& path2);
};

#endif // HASHCALCULATOR_H