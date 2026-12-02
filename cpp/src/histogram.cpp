#include <iostream>
#include <string>
#include "array.h"
#include "histogram.h"
using namespace std;

static void addChar(Array* chars, Array* counts, char c) {
    string key(1, c), item;
    for (int i = 0; i < length(chars); i++) {
        getAt(chars, i, item);
        if (item == key) {
            getAt(counts, i, item);
            setAt(counts, i, to_string(stoi(item) + 1));
            return;
        }
        if (c < item[0]) {
            insertAt(chars, i, key);
            insertAt(counts, i, "1");
            return;
        }
    }
    pushBack(chars, key);
    pushBack(counts, "1");
}

void printHistogram(const string& text) {
    Array* chars = createArray();
    Array* counts = createArray();
    for (char c : text) {
        if (c == ' ' || c == '\n' || c == '\r' || c == '\t') continue;
        addChar(chars, counts, c);
    }
    int maxCount = 0;
    string item;
    for (int i = 0; i < length(counts); i++) {
        getAt(counts, i, item);
        int v = stoi(item);
        if (v > maxCount) maxCount = v;
    }
    for (int row = maxCount; row >= 1; row--) {
        for (int i = 0; i < length(counts); i++) {
            getAt(counts, i, item);
            cout << (stoi(item) >= row ? '#' : ' ');
        }
        cout << endl;
    }
    for (int i = 0; i < length(chars); i++) {
        getAt(chars, i, item);
        cout << item;
    }
    if (length(chars) > 0) cout << endl;
    freeArray(chars);
    freeArray(counts);
}
