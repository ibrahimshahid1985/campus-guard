// =====================================================================================
// 15  AVL TREE - a search tree that keeps itself balanced
// =====================================================================================
//
// IN ONE LINE
//   Stores ID -> position pairs so a record can be found by its ID quickly, however many
//   records there are.
//
// ITS JOB IN CAMPUSGUARD: the program's INDEX
//   Four AVL trees answer "where is record number X?":
//     teams        team ID       -> position in the team list      (file 16)
//     incidents    incident ID   -> position in the incident list  (file 17)
//     allocations  allocation ID -> position in the allocation list (file 10)
//     shelters     shelter ID    -> position in the shelter list    (file 10)
//   They are used every time the user types an ID: cancel allocation 3, complete
//   incident 7, move team 103 ... and by the dispatcher to follow team <-> incident links.
//   Because insert() refuses a key that is already there, the same tree also catches a
//   DUPLICATE team or incident ID (brief: reject invalid input).
//
// WHAT IT CHANGES
//   Only its own tree: a key is added when a record is created, removed when a team is
//   deleted. If the index pointed to the wrong position, cancel / complete would act on
//   the wrong record; the audits (14, 21) check the indexes stay correct.
//
// THE TWO RULES
//   - Search-tree rule: smaller keys to the left, bigger keys to the right. A search
//     goes left or right at each step and skips half of what is left.
//   - AVL rule: at every node, the left and right sides differ in height by at most 1.
//     So the tree stays short (about log2 n levels) and every operation is O(log n).
//     A plain search tree given IDs 1, 2, 3, ... in order would become a long chain: O(n).
//     Measured: 100,000 keys -> height 20.
//
// HOW IT STAYS BALANCED: rotations
//   After an insert or delete, each node on the way back up is checked. If one side is
//   2 levels taller, a rotation (drawn below) moves a node up and fixes it.
//
// COST   find / insert / erase O(log n);  traversals O(n)
// REAL CODE: src/avl.h, src/avl.cpp.   BRIEF: AVL search, insert, delete, traversals,
//            rotations; recursion.

// One node: key, value, its height, its left and right children.
struct AvlNode { int key, val, h; AvlNode* l; AvlNode* r; };

// Recomputes a node's height from its two children.
void AvlTree::fix(AvlNode* t) {
    int a = height(t->l), b = height(t->r);
    t->h = 1 + (a > b ? a : b);
}

// Right rotation at y (x is y's left child):
//      y            x
//     / \          / \    .
//    x   C  ->    A   y
//   / \              / \  .
//  A   B            B   C
// The left-to-right order A < x < B < y < C is unchanged (still a valid search tree),
// but the left side is now one level shorter.
AvlNode* AvlTree::rotR(AvlNode* y) {
    AvlNode* x = y->l;
    y->l = x->r;
    x->r = y;
    fix(y);
    fix(x);
    rotations_++;
    return x;
}

// Mirror image of rotR.
AvlNode* AvlTree::rotL(AvlNode* x) {
    AvlNode* y = x->r;
    x->r = y->l;
    y->l = x;
    fix(x);
    fix(y);
    rotations_++;
    return y;
}

// Four cases, named by where the extra height is:
//   Left-Left   -> one right rotation        Left-Right  -> left rotation on child, then right
//   Right-Right -> one left rotation         Right-Left  -> right rotation on child, then left
// Example: insert 1, 2, 3 -> Right-Right at 1 -> one left rotation -> 2 becomes the root.
AvlNode* AvlTree::rebalance(AvlNode* t) {
    fix(t);
    int balance = height(t->l) - height(t->r);
    if (balance > 1) {                                       // left side too tall
        if (height(t->l->l) < height(t->l->r)) t->l = rotL(t->l);   // Left-Right: straighten first
        return rotR(t);
    }
    if (balance < -1) {                                      // right side too tall
        if (height(t->r->r) < height(t->r->l)) t->r = rotR(t->r);   // Right-Left: straighten first
        return rotL(t);
    }
    return t;
}

// INSERT (recursive): walk down like a search, add the new node at the empty spot,
// then rebalance each node on the way back up. A repeated key is refused.
AvlNode* AvlTree::ins(AvlNode* t, int k, int v, bool& added) {
    if (!t) { added = true; return new AvlNode{k, v, 1, nullptr, nullptr}; }
    if (k < t->key)      t->l = ins(t->l, k, v, added);
    else if (k > t->key) t->r = ins(t->r, k, v, added);
    else { added = false; return t; }                       // key already present
    return rebalance(t);
}

// DELETE (recursive): find the node, then
//   no child or one child: put that child in its place;
//   two children: copy in the next bigger key (the smallest on the right side),
//                 then delete that key from the right side.
// Rebalance on the way back up.
AvlNode* AvlTree::del(AvlNode* t, int k, bool& removed) {
    if (!t) return nullptr;                                  // key not found
    if (k < t->key)      t->l = del(t->l, k, removed);
    else if (k > t->key) t->r = del(t->r, k, removed);
    else {
        removed = true;
        if (!t->l || !t->r) {                                // zero or one child: replace by that child
            AvlNode* child = t->l ? t->l : t->r;
            delete t;
            return child;
        }
        AvlNode* m = t->r;                                   // two children: copy the in-order
        while (m->l) m = m->l;                               // successor here, then delete it below
        t->key = m->key;
        t->val = m->val;
        bool dummy;
        t->r = del(t->r, m->key, dummy);
    }
    return rebalance(t);
}

// SEARCH: walk down, left or right, until the key is found or the path ends.
bool AvlTree::find(int key, int& val) const {               // iterative, O(log n)
    const AvlNode* t = root_;
    while (t) {
        if (key < t->key) t = t->l;
        else if (key > t->key) t = t->r;
        else { val = t->val; return true; }
    }
    return false;
}

// TRAVERSALS (recursive), each visits every node once:
//   in-order   left, node, right  -> the keys come out sorted
//   pre-order  node, left, right
//   post-order left, right, node
void AvlTree::in(const AvlNode* t, DynArray<int>& o)   { if (!t) return; in(t->l, o);   o.push(t->key); in(t->r, o); }
void AvlTree::pre(const AvlNode* t, DynArray<int>& o)  { if (!t) return; o.push(t->key); pre(t->l, o);  pre(t->r, o); }
void AvlTree::post(const AvlNode* t, DynArray<int>& o) { if (!t) return; post(t->l, o);  post(t->r, o); o.push(t->key); }

// Self-check used by the audits and tests: every node balanced, every height correct.
bool AvlTree::check(const AvlNode* t, int& h) {
    if (!t) { h = 0; return true; }
    int a, b;
    if (!check(t->l, a) || !check(t->r, b)) return false;
    h = 1 + (a > b ? a : b);
    int diff = a - b;
    return diff >= -1 && diff <= 1 && t->h == h;
}
