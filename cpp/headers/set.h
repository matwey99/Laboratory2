#pragma once
#include <cstddef>
#include <string>
#include <vector>
#include "hashtable.h"

struct Set {
    ChainHashTable* table;
};

Set* createSet();
bool setAdd(Set* s, const std::string& value);
bool setDel(Set* s, const std::string& value);
bool setContains(Set* s, const std::string& value);
std::size_t setSize(Set* s);
std::vector<std::string> setItems(Set* s);
void freeSet(Set* s);
