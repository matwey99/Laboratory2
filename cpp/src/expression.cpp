#include <iostream>
#include <string>
#include <vector>
#include "expression.h"
#include "stack.h"
using namespace std;

static int precedence(const string& op) {
    if (op == "!") return 3;
    if (op == "&") return 2;
    return 1;
}

static bool toRpn(const string& expr, vector<string>& output, string& error) {
    Stack* ops = createStack();
    for (char c : expr) {
        if (c == ' ' || c == '\t') continue;
        string tok(1, c);
        if (c == '0' || c == '1') {
            output.push_back(tok);
        } else if (c == '(' || c == '!') {
            push(ops, tok);
        } else if (c == ')') {
            string top;
            bool found = false;
            while (pop(ops, top)) {
                if (top == "(") { found = true; break; }
                output.push_back(top);
            }
            if (!found) {
                error = "unbalanced ')'";
                freeStack(ops);
                return false;
            }
        } else if (c == '&' || c == '|' || c == '^') {
            string top;
            while (peek(ops, top) && top != "(" && precedence(top) >= precedence(tok)) {
                pop(ops, top);
                output.push_back(top);
            }
            push(ops, tok);
        } else {
            error = string("bad character '") + c + "'";
            freeStack(ops);
            return false;
        }
    }
    string top;
    while (pop(ops, top)) {
        if (top == "(") {
            error = "unbalanced '('";
            freeStack(ops);
            return false;
        }
        output.push_back(top);
    }
    freeStack(ops);
    return true;
}

static bool evalRpn(const vector<string>& rpn, int& result, string& error) {
    Stack* vals = createStack();
    bool ok = true;
    for (const string& tok : rpn) {
        string a, b;
        if (tok == "0" || tok == "1") {
            push(vals, tok);
        } else if (tok == "!") {
            if (!pop(vals, a)) { ok = false; break; }
            push(vals, a == "1" ? "0" : "1");
        } else {
            if (!pop(vals, b) || !pop(vals, a)) { ok = false; break; }
            bool x = a == "1", y = b == "1", r;
            if (tok == "&") r = x && y;
            else if (tok == "|") r = x || y;
            else r = x != y;
            push(vals, r ? "1" : "0");
        }
    }
    string res;
    if (ok) {
        ok = pop(vals, res);
        string extra;
        if (ok && pop(vals, extra)) ok = false;
    }
    if (!ok) error = "malformed expression";
    else result = res == "1" ? 1 : 0;
    freeStack(vals);
    return ok;
}

bool evaluateLogic(const string& expr, int& result, string& error) {
    vector<string> rpn;
    if (!toRpn(expr, rpn, error)) return false;
    return evalRpn(rpn, result, error);
}
