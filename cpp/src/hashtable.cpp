#include "hashtable.h"
using namespace std;

size_t keyToInt(const string& key) {
    unsigned long long h = 0;
    for (unsigned char c : key) h = h * 131 + c;
    return (size_t)h;
}

size_t hashDivision(const string& key, size_t m) {
    return keyToInt(key) % m;
}

size_t hashMultiplication(const string& key, size_t m) {
    const unsigned long long knuthA = 0x9E3779B97F4A7C15ULL;
    unsigned long long prod = keyToInt(key) * knuthA;
    return (size_t)(((unsigned __int128)prod * m) >> 64);
}

ChainHashTable* createChainTable(size_t capacity) {
    ChainHashTable* t = new ChainHashTable;
    t->count = 0;
    t->buckets.resize(capacity);
    for (FList*& b : t->buckets) b = createFList();
    return t;
}

static void rehashChain(ChainHashTable* t) {
    vector<FList*> old = t->buckets;
    t->buckets.assign(old.size() * 2, nullptr);
    for (FList*& b : t->buckets) b = createFList();
    for (FList* b : old) {
        for (FNode* cur = b->head; cur != nullptr; cur = cur->next) {
            string key = cur->data.substr(0, cur->data.find(' '));
            pushBack(t->buckets[hashDivision(key, t->buckets.size())], cur->data);
        }
        freeList(b);
    }
}

bool chainContains(ChainHashTable* t, const string& key) {
    FList* b = t->buckets[hashDivision(key, t->buckets.size())];
    return findNode(b, key) != nullptr;
}

bool chainInsert(ChainHashTable* t, const string& key) {
    if (chainContains(t, key)) return false;
    if (t->count + 1 > t->buckets.size()) rehashChain(t);
    pushBack(t->buckets[hashDivision(key, t->buckets.size())], key);
    t->count++;
    return true;
}

bool chainRemove(ChainHashTable* t, const string& key) {
    FList* b = t->buckets[hashDivision(key, t->buckets.size())];
    if (!removeValue(b, key)) return false;
    t->count--;
    return true;
}

void freeChainTable(ChainHashTable* t) {
    for (FList* b : t->buckets) freeList(b);
    delete t;
}

bool mapGet(ChainHashTable* t, const string& key, string& value) {
    FList* b = t->buckets[hashDivision(key, t->buckets.size())];
    string prefix = key + " ";
    for (FNode* cur = b->head; cur != nullptr; cur = cur->next) {
        if (cur->data.compare(0, prefix.size(), prefix) == 0) {
            value = cur->data.substr(prefix.size());
            return true;
        }
    }
    return false;
}

bool mapPut(ChainHashTable* t, const string& key, const string& value) {
    string existing;
    if (mapGet(t, key, existing)) return false;
    if (t->count + 1 > t->buckets.size()) rehashChain(t);
    pushBack(t->buckets[hashDivision(key, t->buckets.size())], key + " " + value);
    t->count++;
    return true;
}

bool mapRemove(ChainHashTable* t, const string& key) {
    FList* b = t->buckets[hashDivision(key, t->buckets.size())];
    string prefix = key + " ";
    for (FNode* cur = b->head; cur != nullptr; cur = cur->next) {
        if (cur->data.compare(0, prefix.size(), prefix) == 0) {
            string data = cur->data;
            removeValue(b, data);
            t->count--;
            return true;
        }
    }
    return false;
}

CuckooTable* createCuckooTable(size_t capacity) {
    CuckooTable* t = new CuckooTable;
    t->count = 0;
    t->t1.assign(capacity, CuckooSlot{"", "", false});
    t->t2.assign(capacity, CuckooSlot{"", "", false});
    return t;
}

static bool placeCuckoo(CuckooTable* t, CuckooSlot& entry) {
    const size_t cap = t->t1.size();
    const size_t limit = 2 * cap + 1;
    size_t side = 0;
    for (size_t i = 0; i < limit; i++) {
        vector<CuckooSlot>& table = side == 0 ? t->t1 : t->t2;
        size_t pos = side == 0 ? hashDivision(entry.key, cap) : hashMultiplication(entry.key, cap);
        if (!table[pos].used) {
            table[pos] = entry;
            return true;
        }
        swap(table[pos], entry);
        side ^= 1;
    }
    return false;
}

static void rebuildCuckoo(CuckooTable* t, CuckooSlot pending) {
    vector<CuckooSlot> items;
    for (const CuckooSlot& s : t->t1) if (s.used) items.push_back(s);
    for (const CuckooSlot& s : t->t2) if (s.used) items.push_back(s);
    items.push_back(pending);

    size_t cap = t->t1.size();
    while (true) {
        cap *= 2;
        t->t1.assign(cap, CuckooSlot{"", "", false});
        t->t2.assign(cap, CuckooSlot{"", "", false});
        bool ok = true;
        for (CuckooSlot item : items) {
            if (!placeCuckoo(t, item)) { ok = false; break; }
        }
        if (ok) return;
    }
}

static CuckooSlot* findCuckoo(CuckooTable* t, const string& key) {
    const size_t cap = t->t1.size();
    CuckooSlot& s1 = t->t1[hashDivision(key, cap)];
    if (s1.used && s1.key == key) return &s1;
    CuckooSlot& s2 = t->t2[hashMultiplication(key, cap)];
    if (s2.used && s2.key == key) return &s2;
    return nullptr;
}

bool cuckooContains(CuckooTable* t, const string& key) {
    return findCuckoo(t, key) != nullptr;
}

bool cuckooFind(CuckooTable* t, const string& key, string& value) {
    CuckooSlot* s = findCuckoo(t, key);
    if (s == nullptr) return false;
    value = s->value;
    return true;
}

bool cuckooInsert(CuckooTable* t, const string& key, const string& value) {
    if (cuckooContains(t, key)) return false;
    CuckooSlot entry{key, value, true};
    if (!placeCuckoo(t, entry)) rebuildCuckoo(t, entry);
    t->count++;
    return true;
}

bool cuckooRemove(CuckooTable* t, const string& key) {
    CuckooSlot* s = findCuckoo(t, key);
    if (s == nullptr) return false;
    s->used = false;
    s->key.clear();
    s->value.clear();
    t->count--;
    return true;
}

void freeCuckooTable(CuckooTable* t) {
    delete t;
}
