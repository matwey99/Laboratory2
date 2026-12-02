#pragma once
#include <cstddef>
#include <string>
#include <vector>
#include "slist.h"

std::size_t keyToInt(const std::string& key);
std::size_t hashDivision(const std::string& key, std::size_t m);
std::size_t hashMultiplication(const std::string& key, std::size_t m);

struct ChainHashTable {
    std::vector<FList*> buckets;
    std::size_t count;
};

ChainHashTable* createChainTable(std::size_t capacity = 16);
bool chainInsert(ChainHashTable* t, const std::string& key);
bool chainContains(ChainHashTable* t, const std::string& key);
bool chainRemove(ChainHashTable* t, const std::string& key);
void freeChainTable(ChainHashTable* t);
bool mapGet(ChainHashTable* t, const std::string& key, std::string& value);
bool mapPut(ChainHashTable* t, const std::string& key, const std::string& value);
bool mapRemove(ChainHashTable* t, const std::string& key);

struct CuckooSlot {
    std::string key;
    std::string value;
    bool used;
};

struct CuckooTable {
    std::vector<CuckooSlot> t1;
    std::vector<CuckooSlot> t2;
    std::size_t count;
};

CuckooTable* createCuckooTable(std::size_t capacity = 16);
bool cuckooInsert(CuckooTable* t, const std::string& key, const std::string& value);
bool cuckooFind(CuckooTable* t, const std::string& key, std::string& value);
bool cuckooContains(CuckooTable* t, const std::string& key);
bool cuckooRemove(CuckooTable* t, const std::string& key);
void freeCuckooTable(CuckooTable* t);
