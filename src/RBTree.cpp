#include "RBTree.h"

#include <climits>

using Color = RBTree::Color;

RBTree::Node::Node(int key, const Student& st, Color col, Node* l, Node* r, Node* p)
    : stu_id(key), s(st), color(col), left(l), right(r), parent(p) {}

RBTree::RBTree() {
    // The sentinel is black and points to itself, so fix-up code never dereferences nullptr
    NIL = new Node(0, Student{}, Color::Black);
    NIL->left = NIL->right = NIL->parent = NIL;
    root = NIL;
}

RBTree::~RBTree() {
    clear(root);
    delete NIL;
}

// ============================ Public operations ============================

RBTree::Node* RBTree::search(int key) const {
    Node* x = root;
    while (x != NIL) {
        if (key == x->stu_id) return x;
        x = (key < x->stu_id) ? x->left : x->right;
    }
    return nullptr;
}

bool RBTree::insert(int key, const Student& st) {
    if (search(key) != nullptr) return false;     // keys are unique

    // 1. Ordinary BST insert of a RED node
    Node* z = new Node(key, st, Color::Red, NIL, NIL, NIL);
    Node* parent = NIL;
    Node* x = root;
    while (x != NIL) {
        parent = x;
        x = (z->stu_id < x->stu_id) ? x->left : x->right;
    }
    z->parent = parent;
    if (parent == NIL)                 root = z;
    else if (z->stu_id < parent->stu_id) parent->left = z;
    else                               parent->right = z;

    // 2. Restore the red-black properties
    insertFixup(z);
    return true;
}

bool RBTree::erase(int key) {
    Node* z = search(key);
    if (!z) return false;

    Node* y = z;                       // node actually removed from its position
    Color yOriginalColor = y->color;
    Node* x = nullptr;                 // node that moves into y's position

    if (z->left == NIL) {              // case A: no left child
        x = z->right;
        transplant(z, z->right);
    } else if (z->right == NIL) {      // case B: no right child
        x = z->left;
        transplant(z, z->left);
    } else {                           // case C: two children -> use the in-order successor
        y = minimum(z->right);
        yOriginalColor = y->color;
        x = y->right;
        if (y->parent == z) {
            x->parent = y;             // x may be NIL: the sentinel's parent is needed by deleteFixup
        } else {
            transplant(y, y->right);
            y->right = z->right;
            y->right->parent = y;
        }
        transplant(z, y);
        y->left = z->left;
        y->left->parent = y;
        y->color = z->color;
    }

    delete z;

    // Removing a BLACK node breaks the black-height property -> fix it
    if (yOriginalColor == Color::Black) deleteFixup(x);
    return true;
}

void RBTree::inorder(const std::function<void(const Node*)>& visit) const {
    inorder_rec(root, visit);
}

const RBTree::Node* RBTree::minNode() const { return root == NIL ? nullptr : minimum(root); }
const RBTree::Node* RBTree::maxNode() const { return root == NIL ? nullptr : maximum(root); }

void RBTree::clearAll() {
    clear(root);
    root = NIL;
}

bool RBTree::isValid() const {
    if (root->color != Color::Black) return false;
    bool ok = true;
    blackHeight(root, LLONG_MIN, LLONG_MAX, ok);
    return ok;
}

// ============================ Helpers ============================

void RBTree::clear(Node* n) {
    if (n == NIL) return;
    clear(n->left);
    clear(n->right);
    delete n;
}

void RBTree::inorder_rec(Node* n, const std::function<void(const Node*)>& visit) const {
    if (n == NIL) return;
    inorder_rec(n->left, visit);
    visit(n);
    inorder_rec(n->right, visit);
}

RBTree::Node* RBTree::minimum(Node* n) const {
    while (n->left != NIL) n = n->left;
    return n;
}

RBTree::Node* RBTree::maximum(Node* n) const {
    while (n->right != NIL) n = n->right;
    return n;
}

// Returns the black height of subtree n, and sets ok = false if any invariant is broken.
// lo/hi are the allowed key range (exclusive) given by the ancestors.
int RBTree::blackHeight(const Node* n, long long lo, long long hi, bool& ok) const {
    if (n == NIL) return 1;
    if (n->stu_id <= lo || n->stu_id >= hi) ok = false;                     // BST order
    if (n->color == Color::Red &&
        (n->left->color == Color::Red || n->right->color == Color::Red)) ok = false;   // red-red
    if (n->left != NIL && n->left->parent != n) ok = false;                 // parent links
    if (n->right != NIL && n->right->parent != n) ok = false;
    int lh = blackHeight(n->left, lo, n->stu_id, ok);
    int rh = blackHeight(n->right, n->stu_id, hi, ok);
    if (lh != rh) ok = false;                                               // equal black height
    return lh + (n->color == Color::Black ? 1 : 0);
}

// ============================ Rotations ============================
/*
         x                  y
        / \     left       / \
       a   y   ------>    x   c
          / \  <------   / \
         b   c   right  a   b
*/

void RBTree::leftRotate(Node* x) {
    Node* y = x->right;
    x->right = y->left;
    if (y->left != NIL) y->left->parent = x;
    y->parent = x->parent;
    if (x->parent == NIL)             root = y;
    else if (x == x->parent->left)    x->parent->left = y;
    else                              x->parent->right = y;
    y->left = x;
    x->parent = y;
}

void RBTree::rightRotate(Node* y) {
    Node* x = y->left;
    y->left = x->right;
    if (x->right != NIL) x->right->parent = y;
    x->parent = y->parent;
    if (y->parent == NIL)             root = x;
    else if (y == y->parent->right)   y->parent->right = x;
    else                              y->parent->left = x;
    x->right = y;
    y->parent = x;
}

// ============================ Fix-ups ============================

void RBTree::insertFixup(Node* z) {
    // Only invariant 3 (no red-red) can be broken, between z and its parent
    while (z->parent->color == Color::Red) {
        if (z->parent == z->parent->parent->left) {
            Node* uncle = z->parent->parent->right;
            if (uncle->color == Color::Red) {
                // Case 1: red uncle -> recolor and move the problem two levels up
                z->parent->color = Color::Black;
                uncle->color = Color::Black;
                z->parent->parent->color = Color::Red;
                z = z->parent->parent;
            } else {
                if (z == z->parent->right) {
                    // Case 2: black uncle, z is an inner child -> rotate into case 3
                    z = z->parent;
                    leftRotate(z);
                }
                // Case 3: black uncle, z is an outer child -> recolor and rotate the grandparent
                z->parent->color = Color::Black;
                z->parent->parent->color = Color::Red;
                rightRotate(z->parent->parent);
            }
        } else {                                  // mirror image of the cases above
            Node* uncle = z->parent->parent->left;
            if (uncle->color == Color::Red) {
                z->parent->color = Color::Black;
                uncle->color = Color::Black;
                z->parent->parent->color = Color::Red;
                z = z->parent->parent;
            } else {
                if (z == z->parent->left) {
                    z = z->parent;
                    rightRotate(z);
                }
                z->parent->color = Color::Black;
                z->parent->parent->color = Color::Red;
                leftRotate(z->parent->parent);
            }
        }
    }
    root->color = Color::Black;                   // invariant 2
}

void RBTree::transplant(Node* u, Node* v) {
    if (u->parent == NIL)             root = v;
    else if (u == u->parent->left)    u->parent->left = v;
    else                              u->parent->right = v;
    v->parent = u->parent;
}

void RBTree::deleteFixup(Node* x) {
    // x carries an "extra black"; push it up the tree or remove it with rotations
    while (x != root && x->color == Color::Black) {
        if (x == x->parent->left) {
            Node* w = x->parent->right;           // sibling
            if (w->color == Color::Red) {
                // Case 1: red sibling -> rotate so the sibling becomes black (cases 2-4)
                w->color = Color::Black;
                x->parent->color = Color::Red;
                leftRotate(x->parent);
                w = x->parent->right;
            }
            if (w->left->color == Color::Black && w->right->color == Color::Black) {
                // Case 2: black sibling with two black children -> recolor, move up
                w->color = Color::Red;
                x = x->parent;
            } else {
                if (w->right->color == Color::Black) {
                    // Case 3: sibling's far child is black -> rotate the sibling into case 4
                    w->left->color = Color::Black;
                    w->color = Color::Red;
                    rightRotate(w);
                    w = x->parent->right;
                }
                // Case 4: sibling's far child is red -> rotate the parent, done
                w->color = x->parent->color;
                x->parent->color = Color::Black;
                w->right->color = Color::Black;
                leftRotate(x->parent);
                x = root;
            }
        } else {                                  // mirror image of the cases above
            Node* w = x->parent->left;
            if (w->color == Color::Red) {
                w->color = Color::Black;
                x->parent->color = Color::Red;
                rightRotate(x->parent);
                w = x->parent->left;
            }
            if (w->right->color == Color::Black && w->left->color == Color::Black) {
                w->color = Color::Red;
                x = x->parent;
            } else {
                if (w->left->color == Color::Black) {
                    w->right->color = Color::Black;
                    w->color = Color::Red;
                    leftRotate(w);
                    w = x->parent->left;
                }
                w->color = x->parent->color;
                x->parent->color = Color::Black;
                w->left->color = Color::Black;
                rightRotate(x->parent);
                x = root;
            }
        }
    }
    x->color = Color::Black;
}
