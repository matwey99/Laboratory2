#include <chrono>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include "array.h"
#include "slist.h"
#include "dlist.h"
#include "stack.h"
#include "queue.h"
#include "cbtree.h"
#include "expression.h"
#include "hashtable.h"
#include "set.h"
#include "turtles.h"
#include "histogram.h"
#include "avl.h"
#include "roman.h"
#include "lfu.h"
using namespace std;

struct Container {
    string name;
    char type;
    Array* arr;
    FList* flist;
    DList* dlist;
    Stack* stack;
    Queue* queue;
    CbTree* tree;
    Set* set;
    ChainHashTable* hmap;
    CuckooTable* ctab;
    bool cuckoo;
    Container* next;
};

struct Database {
    Container* head;
};

Container* findContainer(Database* db, const string& name) {
    Container* cur = db->head;
    while (cur != nullptr) {
        if (cur->name == name) return cur;
        cur = cur->next;
    }
    return nullptr;
}

Container* getOrCreate(Database* db, const string& name, char type) {
    Container* c = findContainer(db, name);
    if (c != nullptr) {
        if (c->type != type) return nullptr;
        return c;
    }
    c = new Container;
    c->name = name;
    c->type = type;
    c->arr = nullptr;
    c->flist = nullptr;
    c->dlist = nullptr;
    c->stack = nullptr;
    c->queue = nullptr;
    c->tree = nullptr;
    c->set = nullptr;
    c->hmap = nullptr;
    c->ctab = nullptr;
    c->cuckoo = false;
    c->next = nullptr;
    if (type == 'M') c->arr = createArray();
    else if (type == 'F') c->flist = createFList();
    else if (type == 'L') c->dlist = createDList();
    else if (type == 'S') c->stack = createStack();
    else if (type == 'Q') c->queue = createQueue();
    else if (type == 'T') c->tree = createCbTree();
    else if (type == 'E') c->set = createSet();
    else if (type == 'H') c->hmap = createChainTable();

    if (db->head == nullptr) {
        db->head = c;
    } else {
        Container* last = db->head;
        while (last->next != nullptr) last = last->next;
        last->next = c;
    }
    return c;
}

Container* getExisting(Database* db, const string& name, char type) {
    Container* c = findContainer(db, name);
    if (c == nullptr || c->type != type) return nullptr;
    return c;
}

void setHashMethod(Container* c, bool cuckoo) {
    if (c->cuckoo == cuckoo) return;
    if (cuckoo) {
        freeChainTable(c->hmap);
        c->hmap = nullptr;
        c->ctab = createCuckooTable();
    } else {
        freeCuckooTable(c->ctab);
        c->ctab = nullptr;
        c->hmap = createChainTable();
    }
    c->cuckoo = cuckoo;
}

bool hashPut(Container* c, const string& key, const string& value) {
    return c->cuckoo ? cuckooInsert(c->ctab, key, value) : mapPut(c->hmap, key, value);
}

bool hashGet(Container* c, const string& key, string& value) {
    return c->cuckoo ? cuckooFind(c->ctab, key, value) : mapGet(c->hmap, key, value);
}

bool hashDel(Container* c, const string& key) {
    return c->cuckoo ? cuckooRemove(c->ctab, key) : mapRemove(c->hmap, key);
}

vector<pair<string, string>> hashItems(Container* c) {
    vector<pair<string, string>> items;
    if (c->cuckoo) {
        for (const CuckooSlot& s : c->ctab->t1) if (s.used) items.push_back({s.key, s.value});
        for (const CuckooSlot& s : c->ctab->t2) if (s.used) items.push_back({s.key, s.value});
    } else {
        for (FList* b : c->hmap->buckets) {
            for (FNode* cur = b->head; cur != nullptr; cur = cur->next) {
                size_t sp = cur->data.find(' ');
                items.push_back({cur->data.substr(0, sp), cur->data.substr(sp + 1)});
            }
        }
    }
    return items;
}

void freeDatabase(Database* db) {
    Container* cur = db->head;
    while (cur != nullptr) {
        Container* next = cur->next;
        if (cur->type == 'M') freeArray(cur->arr);
        else if (cur->type == 'F') freeList(cur->flist);
        else if (cur->type == 'L') freeList(cur->dlist);
        else if (cur->type == 'S') freeStack(cur->stack);
        else if (cur->type == 'Q') freeQueue(cur->queue);
        else if (cur->type == 'T') freeTree(cur->tree);
        else if (cur->type == 'E') freeSet(cur->set);
        else if (cur->type == 'H') {
            if (cur->cuckoo) freeCuckooTable(cur->ctab);
            else freeChainTable(cur->hmap);
        }
        delete cur;
        cur = next;
    }
    db->head = nullptr;
}

void loadFile(Database* db, const string& filename) {
    ifstream in(filename);
    if (!in.is_open()) return;
    string line;
    while (getline(in, line)) {
        istringstream ss(line);
        string typeStr, name, item;
        if (!(ss >> typeStr >> name)) continue;
        char type = typeStr[0];
        if (type != 'M' && type != 'F' && type != 'L' && type != 'S' && type != 'Q' && type != 'T' && type != 'E' && type != 'H') continue;
        Container* c = getOrCreate(db, name, type);
        if (c == nullptr) continue;
        if (type == 'H') {
            string method, key, value;
            ss >> method;
            if (method == "cuckoo") setHashMethod(c, true);
            while (ss >> key >> value) hashPut(c, key, value);
            continue;
        }
        while (ss >> item) {
            if (type == 'M') pushBack(c->arr, item);
            else if (type == 'F') pushBack(c->flist, item);
            else if (type == 'L') pushBack(c->dlist, item);
            else if (type == 'S') push(c->stack, item);
            else if (type == 'Q') push(c->queue, item);
            else if (type == 'T') insert(c->tree, item);
            else if (type == 'E') setAdd(c->set, item);
        }
    }
}

static void saveStackRec(FNode* node, ofstream& out) {
    if (node == nullptr) return;
    saveStackRec(node->next, out);
    out << " " << node->data;
}

static void saveTreeRec(CbTree* tree, ofstream& out) {
    for (int i = 0; i < tree->size; i++) {
        out << " " << tree->data[i];
    }
}

void saveFile(Database* db, const string& filename) {
    ofstream out(filename);
    Container* c = db->head;
    while (c != nullptr) {
        out << c->type << " " << c->name;
        if (c->type == 'M') {
            for (int i = 0; i < c->arr->size; i++) out << " " << c->arr->data[i];
        }
        else if (c->type == 'F') {
            for (FNode* cur = c->flist->head; cur != nullptr; cur = cur->next) out << " " << cur->data;
        }
        else if (c->type == 'L') {
            for (DNode* cur = c->dlist->head; cur != nullptr; cur = cur->next) out << " " << cur->data;
        }
        else if (c->type == 'S') {
            saveStackRec(c->stack->head, out);
        }
        else if (c->type == 'Q') {
            for (FNode* cur = c->queue->head; cur != nullptr; cur = cur->next) out << " " << cur->data;
        }
        else if (c->type == 'T') {
            saveTreeRec(c->tree, out);
        }
        else if (c->type == 'E') {
            for (const string& item : setItems(c->set)) out << " " << item;
        }
        else if (c->type == 'H') {
            out << (c->cuckoo ? " cuckoo" : " chain");
            for (const auto& pair : hashItems(c)) out << " " << pair.first << " " << pair.second;
        }
        out << endl;
        c = c->next;
    }
}

const int MAX_WORDS = 8;

void printError(const string& msg) {
    cout << "-> ERROR: " << msg << endl;
}

void printBool(bool ok) {
    cout << "-> " << (ok ? "TRUE" : "FALSE") << endl;
}

bool printResult(const string& value, bool ok, const string& errMsg) {
    if (ok) cout << "-> " << value << endl;
    else printError(errMsg);
    return ok;
}

bool runArray(Database* db, string* w, int n) {
    string cmd = w[0];
    if (n < 2) { printError("no name"); return false; }

    if (cmd == "MPUSH" && n == 3) {
        Container* c = getOrCreate(db, w[1], 'M');
        if (c == nullptr) { printError("name used by another type"); return false; }
        pushBack(c->arr, w[2]);
        cout << "-> " << w[2] << endl;
        return true;
    }
    if (cmd == "MINSERT" && n == 4) {
        Container* c = getOrCreate(db, w[1], 'M');
        if (c == nullptr) { printError("name used by another type"); return false; }
        int index = stoi(w[2]);
        return printResult(w[3], insertAt(c->arr, index, w[3]), "bad index");
    }

    Container* c = getExisting(db, w[1], 'M');
    if (c == nullptr) { printError("array not found"); return false; }

    if (cmd == "MLEN" && n == 2) {
        cout << "-> " << length(c->arr) << endl;
        return false;
    }
    if (n < 3) { printError("unknown command or wrong arguments"); return false; }
    int index = stoi(w[2]);

    if (cmd == "MGET" && n == 3) {
        string res;
        if (getAt(c->arr, index, res)) cout << "-> " << res << endl;
        else printError("bad index");
        return false;
    }
    if (cmd == "MSET" && n == 4) {
        return printResult(w[3], setAt(c->arr, index, w[3]), "bad index");
    }
    if (cmd == "MDEL" && n == 3) {
        return printResult("deleted", removeAt(c->arr, index), "bad index");
    }
    printError("unknown command or wrong arguments");
    return false;
}

bool runFList(Database* db, string* w, int n) {
    string cmd = w[0];
    if (n < 2) { printError("no name"); return false; }

    if ((cmd == "FPUSH" || cmd == "FPUSHTAIL" || cmd == "FPUSHHEAD") && n == 3) {
        Container* c = getOrCreate(db, w[1], 'F');
        if (c == nullptr) { printError("name used by another type"); return false; }
        if (cmd == "FPUSHHEAD") pushFront(c->flist, w[2]);
        else pushBack(c->flist, w[2]);
        cout << "-> " << w[2] << endl;
        return true;
    }

    Container* c = getExisting(db, w[1], 'F');
    if (c == nullptr) { printError("list not found"); return false; }
    string res;

    if (cmd == "FPUSHAFTER" && n == 4) {
        return printResult(w[3], pushAfter(c->flist, w[2], w[3]), "target not found");
    }
    if (cmd == "FPUSHBEFORE" && n == 4) {
        return printResult(w[3], pushBefore(c->flist, w[2], w[3]), "target not found");
    }
    if (cmd == "FDELHEAD" && n == 2) {
        string tmp;
        bool ok = popFront(c->flist, tmp);
        return printResult(tmp, ok, "list is empty");
    }
    if (cmd == "FDELTAIL" && n == 2) {
        string tmp;
        bool ok = popBack(c->flist, tmp);
        return printResult(tmp, ok, "list is empty");
    }
    if (cmd == "FDELAFTER" && n == 3) {
        bool ok = removeAfter(c->flist, w[2], res);
        if (!ok) printError("nothing to delete");
        else cout << "-> " << res << endl;
        return ok;
    }
    if (cmd == "FDELBEFORE" && n == 3) {
        bool ok = removeBefore(c->flist, w[2], res);
        if (!ok) printError("nothing to delete");
        else cout << "-> " << res << endl;
        return ok;
    }
    if (cmd == "FDEL" && n == 3) {
        bool ok = removeValue(c->flist, w[2]);
        printBool(ok);
        return ok;
    }
    if (cmd == "FGET" && n == 3) {
        if (getAt(c->flist, stoi(w[2]), res)) cout << "-> " << res << endl;
        else printError("bad index");
        return false;
    }
    if (cmd == "FFIND" && n == 3) {
        printBool(findNode(c->flist, w[2]) != nullptr);
        return false;
    }
    if (cmd == "FPRINTREV" && n == 2) {
        cout << "-> ";
        printReverse(c->flist);
        return false;
    }
    printError("unknown command or wrong arguments");
    return false;
}

bool runDList(Database* db, string* w, int n) {
    string cmd = w[0];
    if (n < 2) { printError("no name"); return false; }

    if ((cmd == "LPUSH" || cmd == "LPUSHTAIL" || cmd == "LPUSHHEAD") && n == 3) {
        Container* c = getOrCreate(db, w[1], 'L');
        if (c == nullptr) { printError("name used by another type"); return false; }
        if (cmd == "LPUSHHEAD") pushFront(c->dlist, w[2]);
        else pushBack(c->dlist, w[2]);
        cout << "-> " << w[2] << endl;
        return true;
    }

    Container* c = getExisting(db, w[1], 'L');
    if (c == nullptr) { printError("list not found"); return false; }
    string res;

    if (cmd == "LPUSHAFTER" && n == 4) {
        return printResult(w[3], pushAfter(c->dlist, w[2], w[3]), "target not found");
    }
    if (cmd == "LPUSHBEFORE" && n == 4) {
        return printResult(w[3], pushBefore(c->dlist, w[2], w[3]), "target not found");
    }
    if (cmd == "LDELHEAD" && n == 2) {
        string tmp;
        bool ok = popFront(c->dlist, tmp);
        return printResult(tmp, ok, "list is empty");
    }
    if (cmd == "LDELTAIL" && n == 2) {
        string tmp;
        bool ok = popBack(c->dlist, tmp);
        return printResult(tmp, ok, "list is empty");
    }
    if (cmd == "LDELAFTER" && n == 3) {
        bool ok = removeAfter(c->dlist, w[2], res);
        if (!ok) printError("nothing to delete");
        else cout << "-> " << res << endl;
        return ok;
    }
    if (cmd == "LDELBEFORE" && n == 3) {
        bool ok = removeBefore(c->dlist, w[2], res);
        if (!ok) printError("nothing to delete");
        else cout << "-> " << res << endl;
        return ok;
    }
    if (cmd == "LDEL" && n == 3) {
        bool ok = removeValue(c->dlist, w[2]);
        printBool(ok);
        return ok;
    }
    if (cmd == "LGET" && n == 3) {
        if (getAt(c->dlist, stoi(w[2]), res)) cout << "-> " << res << endl;
        else printError("bad index");
        return false;
    }
    if (cmd == "LFIND" && n == 3) {
        printBool(findNode(c->dlist, w[2]) != nullptr);
        return false;
    }
    if (cmd == "LPRINTREV" && n == 2) {
        cout << "-> ";
        printReverse(c->dlist);
        return false;
    }
    printError("unknown command or wrong arguments");
    return false;
}

bool runStack(Database* db, string* w, int n) {
    string cmd = w[0];
    if (cmd == "SPUSH" && n == 3) {
        Container* c = getOrCreate(db, w[1], 'S');
        if (c == nullptr) { printError("name used by another type"); return false; }
        push(c->stack, w[2]);
        cout << "-> " << w[2] << endl;
        return true;
    }
    if (cmd == "SPOP" && n == 2) {
        Container* c = getExisting(db, w[1], 'S');
        if (c == nullptr) { printError("stack not found"); return false; }
        string res;
        bool ok = pop(c->stack, res);
        return printResult(res, ok, "stack is empty");
    }
    if (cmd == "SGET" && n == 2) {
        Container* c = getExisting(db, w[1], 'S');
        if (c == nullptr) { printError("stack not found"); return false; }
        string res;
        bool ok = peek(c->stack, res);
        return printResult(res, ok, "stack is empty");
    }
    printError("unknown command or wrong arguments");
    return false;
}

bool runQueue(Database* db, string* w, int n) {
    string cmd = w[0];
    if (cmd == "QPUSH" && n == 3) {
        Container* c = getOrCreate(db, w[1], 'Q');
        if (c == nullptr) { printError("name used by another type"); return false; }
        push(c->queue, w[2]);
        cout << "-> " << w[2] << endl;
        return true;
    }
    if (cmd == "QPOP" && n == 2) {
        Container* c = getExisting(db, w[1], 'Q');
        if (c == nullptr) { printError("queue not found"); return false; }
        string res;
        bool ok = pop(c->queue, res);
        return printResult(res, ok, "queue is empty");
    }
    if (cmd == "QGET" && n == 2) {
        Container* c = getExisting(db, w[1], 'Q');
        if (c == nullptr) { printError("queue not found"); return false; }
        string res;
        bool ok = peek(c->queue, res);
        return printResult(res, ok, "queue is empty");
    }
    printError("unknown command or wrong arguments");
    return false;
}

bool runTree(Database* db, string* w, int n) {
    string cmd = w[0];
    if (cmd == "TINSERT" && n == 3) {
        Container* c = getOrCreate(db, w[1], 'T');
        if (c == nullptr) { printError("name used by another type"); return false; }
        if (search(c->tree, w[2])) { printError("value already exists"); return false; }
        insert(c->tree, w[2]);
        cout << "-> " << w[2] << endl;
        return true;
    }

    if (n < 2) { printError("no name"); return false; }
    Container* c = getExisting(db, w[1], 'T');
    if (c == nullptr) { printError("tree not found"); return false; }

    if ((cmd == "TGET" || cmd == "ISMEMBER") && n == 3) {
        printBool(search(c->tree, w[2]));
        return false;
    }
    if (cmd == "TISCOMPLETE" && n == 2) {
        printBool(isComplete(c->tree));
        return false;
    }
    if (cmd == "TISFULL" && n == 2) {
        printBool(isFull(c->tree));
        return false;
    }
    if (cmd == "TSIZE" && n == 2) {
        cout << "-> " << size(c->tree) << endl;
        return false;
    }
    if (n == 2 && (cmd == "TINORDER" || cmd == "TPREORDER" || cmd == "TPOSTORDER" || cmd == "TBFS")) {
        cout << "-> ";
        if (cmd == "TINORDER") inorder(c->tree);
        else if (cmd == "TPREORDER") preorder(c->tree);
        else if (cmd == "TPOSTORDER") postorder(c->tree);
        else bfs(c->tree);
        cout << endl;
        return false;
    }
    printError("unknown command or wrong arguments");
    return false;
}

bool runSet(Database* db, string* w, int n) {
    string cmd = w[0];
    if (n != 3) { printError("usage: SETADD|SETDEL|SET_AT name value"); return false; }
    if (cmd == "SETADD") {
        Container* c = getOrCreate(db, w[1], 'E');
        if (c == nullptr) { printError("name used by another type"); return false; }
        bool ok = setAdd(c->set, w[2]);
        printBool(ok);
        return ok;
    }
    Container* c = getExisting(db, w[1], 'E');
    if (cmd == "SETDEL") {
        bool ok = c != nullptr && setDel(c->set, w[2]);
        printBool(ok);
        return ok;
    }
    printBool(c != nullptr && setContains(c->set, w[2]));
    return false;
}

bool runHash(Database* db, string* w, int n) {
    string cmd = w[0];
    if (cmd == "HCREATE" && n == 3) {
        if (findContainer(db, w[1]) != nullptr) { printError("name already used"); return false; }
        if (w[2] != "chain" && w[2] != "cuckoo") { printError("method must be chain or cuckoo"); return false; }
        Container* c = getOrCreate(db, w[1], 'H');
        if (c == nullptr) { printError("name used by another type"); return false; }
        setHashMethod(c, w[2] == "cuckoo");
        cout << "-> OK" << endl;
        return true;
    }
    if (n < 2) { printError("no name"); return false; }
    Container* c = getExisting(db, w[1], 'H');
    if (c == nullptr) { printError("table not found"); return false; }
    if (cmd == "HSET" && n == 4) {
        bool ok = hashPut(c, w[2], w[3]);
        printBool(ok);
        return ok;
    }
    if (cmd == "HGET" && n == 3) {
        string value;
        if (hashGet(c, w[2], value)) cout << "-> " << value << endl;
        else printError("key not found");
        return false;
    }
    if (cmd == "HDEL" && n == 3) {
        bool ok = hashDel(c, w[2]);
        printBool(ok);
        return ok;
    }
    printError("unknown command or wrong arguments");
    return false;
}

bool runRoman(Database* db, string* w, int n) {
    if (n != 3) { printError("usage: ROMAN name number"); return false; }
    Container* c = getOrCreate(db, w[1], 'H');
    if (c == nullptr) { printError("name used by another type"); return false; }
    string key = to_string(stoi(w[2]));
    string cached;
    if (hashGet(c, key, cached)) {
        cout << "-> " << cached << " (from table)" << endl;
        return false;
    }
    string roman = toRoman(stoi(w[2]));
    hashPut(c, key, roman);
    cout << "-> " << roman << endl;
    return true;
}

void runPrint(Database* db, string* w, int n) {
    if (n != 2) { printError("usage: PRINT name"); return; }
    Container* c = findContainer(db, w[1]);
    if (c == nullptr) { printError("not found"); return; }
    if (c->type == 'M') { cout << "-> "; print(c->arr); }
    else if (c->type == 'F') { cout << "-> "; print(c->flist); }
    else if (c->type == 'L') { cout << "-> "; print(c->dlist); }
    else if (c->type == 'S') { cout << "-> "; print(c->stack); }
    else if (c->type == 'Q') { cout << "-> "; print(c->queue); }
    else if (c->type == 'T') { cout << "->" << endl; print(c->tree); }
    else if (c->type == 'E') {
        cout << "-> {";
        bool first = true;
        for (const string& item : setItems(c->set)) {
            cout << (first ? " " : ", ") << item;
            first = false;
        }
        cout << " }" << endl;
    }
    else if (c->type == 'H') {
        cout << "-> method: " << (c->cuckoo ? "cuckoo" : "chain") << endl;
        for (const auto& pair : hashItems(c)) cout << "-> " << pair.first << " -> " << pair.second << endl;
    }
}

void runStandalone(const string& query, string* w, int n) {
    string cmd = w[0];
    if (cmd == "LOGIC") {
        int result = 0;
        string error;
        string expr = query.substr(cmd.size());
        if (evaluateLogic(expr, result, error)) cout << "-> " << result << endl;
        else printError(error);
    } else if (cmd == "HIST") {
        string text;
        if (query.size() > cmd.size() + 1) text = query.substr(cmd.size() + 1);
        else getline(cin, text);
        printHistogram(text);
    } else if (cmd == "TURTLES") {
        int count;
        cin >> count;
        vector<pair<int, int>> statements(count);
        for (auto& st : statements) cin >> st.first >> st.second;
        cout << "-> " << maxTruthfulTurtles(statements) << endl;
    } else if (cmd == "AVL") {
        vector<int> values;
        int x;
        while (cin >> x && x != 0) values.push_back(x);
        cout << (isAvlBalanced(values) ? "-> YES" : "-> NO") << endl;
    } else if (cmd == "LFU") {
        size_t capacity;
        int q;
        cin >> capacity >> q;
        LfuCache* cache = createLfu(capacity);
        for (int i = 0; i < q; i++) {
            string op, key, value;
            cin >> op >> key;
            if (op == "SET") {
                cin >> value;
                lfuSet(cache, key, value);
            } else {
                string res;
                cout << (lfuGet(cache, key, res) ? res : string("-1")) << endl;
            }
        }
        freeLfu(cache);
    } else if (cmd == "HASHBENCH" && n == 3) {
        size_t count = stoul(w[2]);
        auto start = chrono::steady_clock::now();
        bool allFound = true;
        if (w[1] == "chain") {
            ChainHashTable* t = createChainTable();
            for (size_t i = 0; i < count; i++) chainInsert(t, "key" + to_string(i));
            for (size_t i = 0; i < count; i++) allFound = allFound && chainContains(t, "key" + to_string(i));
            freeChainTable(t);
        } else if (w[1] == "cuckoo") {
            CuckooTable* t = createCuckooTable();
            for (size_t i = 0; i < count; i++) cuckooInsert(t, "key" + to_string(i), "v");
            for (size_t i = 0; i < count; i++) allFound = allFound && cuckooContains(t, "key" + to_string(i));
            freeCuckooTable(t);
        } else {
            printError("table must be chain or cuckoo");
            return;
        }
        auto end = chrono::steady_clock::now();
        double ms = chrono::duration<double, milli>(end - start).count();
        cout << "-> " << w[1] << ": " << count << " keys, " << ms << " ms, all found: "
             << (allFound ? "YES" : "NO") << endl;
    } else {
        printError("unknown command or wrong arguments");
    }
}

bool execute(Database* db, const string& query) {
    string w[MAX_WORDS];
    int n = 0;
    istringstream ss(query);
    while (n < MAX_WORDS && ss >> w[n]) n++;
    if (n == 0) { printError("empty query"); return false; }

    string cmd = w[0];
    if (cmd == "PRINT") { runPrint(db, w, n); return false; }
    if (cmd == "SETADD" || cmd == "SETDEL" || cmd == "SET_AT") return runSet(db, w, n);
    if (cmd == "ROMAN") return runRoman(db, w, n);
    if (cmd == "HCREATE" || cmd == "HSET" || cmd == "HGET" || cmd == "HDEL") return runHash(db, w, n);
    if (cmd == "LOGIC" || cmd == "HIST" || cmd == "TURTLES" || cmd == "AVL" || cmd == "LFU" || cmd == "HASHBENCH") {
        runStandalone(query, w, n);
        return false;
    }
    if (cmd == "ISMEMBER") return runTree(db, w, n);

    switch (cmd[0]) {
    case 'M': return runArray(db, w, n);
    case 'F': return runFList(db, w, n);
    case 'L': return runDList(db, w, n);
    case 'S': return runStack(db, w, n);
    case 'Q': return runQueue(db, w, n);
    case 'T': return runTree(db, w, n);
    }
    printError("unknown command");
    return false;
}

int main(int argc, char* argv[]) {
    string filename, query;
    for (int i = 1; i < argc - 1; i++) {
        string arg = argv[i];
        if (arg == "--file") filename = argv[i + 1];
        else if (arg == "--query") query = argv[i + 1];
    }
    if (query.empty()) {
        cout << "Usage: ./dbms --file <file> --query '<COMMAND args>'" << endl;
        return 1;
    }

    Database db{nullptr};
    if (!filename.empty()) loadFile(&db, filename);

    bool changed = false;
    try {
        changed = execute(&db, query);
    } catch (const exception& e) {
        printError("number expected");
    }

    if (changed && !filename.empty()) saveFile(&db, filename);
    freeDatabase(&db);
    return 0;
}
