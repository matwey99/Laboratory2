#include <utility>
#include "roman.h"
using namespace std;

string toRoman(int n) {
    static const pair<int, const char*> table[] = {
        {1000, "M"}, {900, "CM"}, {500, "D"}, {400, "CD"}, {100, "C"}, {90, "XC"},
        {50, "L"}, {40, "XL"}, {10, "X"}, {9, "IX"}, {5, "V"}, {4, "IV"}, {1, "I"}
    };
    string result;
    for (const auto& entry : table) {
        while (n >= entry.first) {
            result += entry.second;
            n -= entry.first;
        }
    }
    return result;
}
