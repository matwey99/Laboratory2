#include <string>
#include "set.h"
#include "turtles.h"
using namespace std;

int maxTruthfulTurtles(const vector<pair<int, int>>& statements) {
    int n = (int)statements.size();
    Set* positions = createSet();
    int truthful = 0;
    for (const auto& st : statements) {
        int ahead = st.first;
        int behind = st.second;
        if (ahead >= 0 && behind >= 0 && ahead + behind == n - 1) {
            if (setAdd(positions, to_string(ahead))) truthful++;
        }
    }
    freeSet(positions);
    return truthful;
}
