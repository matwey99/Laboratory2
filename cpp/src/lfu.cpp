#include "lfu.h"
using namespace std;

LfuCache* createLfu(size_t capacity) {
    return new LfuCache{capacity, 0, {}};
}

static LfuEntry* findEntry(LfuCache* c, const string& key) {
    for (LfuEntry& e : c->entries) {
        if (e.key == key) return &e;
    }
    return nullptr;
}

void lfuSet(LfuCache* c, const string& key, const string& value) {
    if (c->capacity == 0) return;
    c->tick++;
    LfuEntry* e = findEntry(c, key);
    if (e != nullptr) {
        e->value = value;
        e->lastUse = c->tick;
        return;
    }
    if (c->entries.size() == c->capacity) {
        size_t victim = 0;
        for (size_t i = 1; i < c->entries.size(); i++) {
            const LfuEntry& a = c->entries[i];
            const LfuEntry& b = c->entries[victim];
            if (a.freq < b.freq || (a.freq == b.freq && a.lastUse < b.lastUse)) victim = i;
        }
        c->entries.erase(c->entries.begin() + victim);
    }
    c->entries.push_back(LfuEntry{key, value, 0, c->tick});
}

bool lfuGet(LfuCache* c, const string& key, string& result) {
    c->tick++;
    LfuEntry* e = findEntry(c, key);
    if (e == nullptr) return false;
    e->freq++;
    e->lastUse = c->tick;
    result = e->value;
    return true;
}

void freeLfu(LfuCache* c) {
    delete c;
}
