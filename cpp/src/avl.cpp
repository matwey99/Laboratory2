#include <algorithm>
#include "avl.h"
using namespace std;

struct AvlNode {
    int key;
    int height;
    AvlNode* left;
    AvlNode* right;
};

static int heightOf(AvlNode* n) {
    return n != nullptr ? n->height : 0;
}

static void updateHeight(AvlNode* n) {
    n->height = 1 + max(heightOf(n->left), heightOf(n->right));
}

static AvlNode* rotateRight(AvlNode* y) {
    AvlNode* x = y->left;
    y->left = x->right;
    x->right = y;
    updateHeight(y);
    updateHeight(x);
    return x;
}

static AvlNode* rotateLeft(AvlNode* x) {
    AvlNode* y = x->right;
    x->right = y->left;
    y->left = x;
    updateHeight(x);
    updateHeight(y);
    return y;
}

static AvlNode* insertNode(AvlNode* n, int key) {
    if (n == nullptr) return new AvlNode{key, 1, nullptr, nullptr};
    if (key < n->key) n->left = insertNode(n->left, key);
    else if (key > n->key) n->right = insertNode(n->right, key);
    else return n;

    updateHeight(n);
    int balance = heightOf(n->left) - heightOf(n->right);
    if (balance > 1 && key < n->left->key) return rotateRight(n);
    if (balance < -1 && key > n->right->key) return rotateLeft(n);
    if (balance > 1 && key > n->left->key) {
        n->left = rotateLeft(n->left);
        return rotateRight(n);
    }
    if (balance < -1 && key < n->right->key) {
        n->right = rotateRight(n->right);
        return rotateLeft(n);
    }
    return n;
}

static bool checkBalance(AvlNode* n) {
    if (n == nullptr) return true;
    int diff = heightOf(n->left) - heightOf(n->right);
    if (diff < -1 || diff > 1) return false;
    return checkBalance(n->left) && checkBalance(n->right);
}

static void freeNodes(AvlNode* n) {
    if (n == nullptr) return;
    freeNodes(n->left);
    freeNodes(n->right);
    delete n;
}

bool isAvlBalanced(const vector<int>& values) {
    AvlNode* root = nullptr;
    for (int v : values) root = insertNode(root, v);
    bool ok = checkBalance(root);
    freeNodes(root);
    return ok;
}
