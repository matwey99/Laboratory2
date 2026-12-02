#include "set.h"
using namespace std;

Set* createSet() {
    Set* s = new Set;
    s->table = createChainTable();
    return s;
}

bool setAdd(Set* s, const string& value) {
    return chainInsert(s->table, value);
}

bool setDel(Set* s, const string& value) {
    return chainRemove(s->table, value);
}

bool setContains(Set* s, const string& value) {
    return chainContains(s->table, value);
}

size_t setSize(Set* s) {
    return s->table->count;
}

vector<string> setItems(Set* s) {
    vector<string> items;
    for (FList* b : s->table->buckets) {
        for (FNode* cur = b->head; cur != nullptr; cur = cur->next) {
            items.push_back(cur->data);
        }
    }
    return items;
}

void freeSet(Set* s) {
    freeChainTable(s->table);
    delete s;
}
