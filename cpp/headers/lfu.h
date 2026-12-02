#pragma once
#include <cstddef>
#include <string>
#include <vector>

struct LfuEntry {
    std::string key;
    std::string value;
    int freq;
    long long lastUse;
};

struct LfuCache {
    std::size_t capacity;
    long long tick;
    std::vector<LfuEntry> entries;
};

LfuCache* createLfu(std::size_t capacity);
void lfuSet(LfuCache* c, const std::string& key, const std::string& value);
bool lfuGet(LfuCache* c, const std::string& key, std::string& result);
void freeLfu(LfuCache* c);
