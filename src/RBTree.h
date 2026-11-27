#pragma once

#include <functional>

#include "Student.h"

// Red-black tree keyed by student ID (STU_ID).
//
// Invariants:
//   1. Every node is RED or BLACK.
//   2. The root and every leaf (the shared NIL sentinel) are BLACK.
//   3. A RED node never has a RED child.
//   4. Every path from a node down to a leaf has the same number of BLACK nodes.
// Together these keep the height <= 2*log2(n+1), so search / insert / erase are O(log n).
class RBTree {
public:
    enum class Color { Red, Black };

    struct Node {
        int stu_id;
        Student s;
        Color color;
        Node* left;
        Node* right;
        Node* parent;

        Node(int key, const Student& st, Color col,
             Node* l = nullptr, Node* r = nullptr, Node* p = nullptr);
    };

    RBTree();
    ~RBTree();
    RBTree(const RBTree&) = delete;              // the tree owns raw pointers: no copying
    RBTree& operator=(const RBTree&) = delete;

    Node* search(int key) const;                 // O(log n); nullptr if not found
    bool insert(int key, const Student& st);     // O(log n); false if the key already exists
    bool erase(int key);                         // O(log n); false if the key does not exist

    // Visit every node in increasing key order: O(n)
    void inorder(const std::function<void(const Node*)>& visit) const;

    const Node* minNode() const;                 // nullptr if the tree is empty
    const Node* maxNode() const;
    bool empty() const { return root == NIL; }
    void clearAll();

    // Checks invariants 2-4 and the BST ordering (used by the tests)
    bool isValid() const;

private:
    Node* root;
    Node* NIL;                                   // shared black sentinel used for all leaves

    void clear(Node* n);
    void inorder_rec(Node* n, const std::function<void(const Node*)>& visit) const;
    Node* minimum(Node* n) const;
    Node* maximum(Node* n) const;

    void leftRotate(Node* x);
    void rightRotate(Node* y);
    void insertFixup(Node* z);
    void transplant(Node* u, Node* v);           // replace subtree u with subtree v
    void deleteFixup(Node* x);

    int blackHeight(const Node* n, long long lo, long long hi, bool& ok) const;
};
