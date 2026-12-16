// =====================================================================================
// 19  BINARY HEAP - the queue of waiting incidents, most urgent always on top
// =====================================================================================
//
// IN ONE LINE
//   Keeps the waiting incidents arranged so the most urgent one (by the rule in file 18)
//   can always be taken straight off the top.
//
// ITS JOB IN CAMPUSGUARD
//   It is the to-do list of the rescue service. Every Part 3 action touches it:
//     load the dataset    -> rebuild()          all waiting incidents at once
//     report an issue     -> insert()           a new incident joins in its right place
//     revise an incident  -> updatePriority()   it moves up or down in place
//     cancel an incident  -> remove()           it leaves the queue
//     dispatch            -> extractMax()       the most urgent one gets a team (file 20)
//     show the queue      -> the dispatch order list (Part 3 menu 1)
//
// WHAT IT CHANGES
//   Only its own array of waiting incidents. The incident records (file 17) and the
//   heap must always agree: the dispatch check (file 21) verifies that the heap holds
//   exactly the WAITING incidents, and verify() checks the heap rule.
//
// WHAT A HEAP IS
//   A tree where every parent is at least as urgent as its children, so the top is the
//   most urgent. It is stored in a plain array, no pointers:
//       the children of slot i are 2i+1 and 2i+2;  the parent of slot i is (i-1)/2
//
//          [0] 306                     array: [306, 250, 280, 120, 200]
//         /      \
//     [1] 250   [2] 280                (the numbers are priority keys, file 18)
//      /   \
//   [3]120 [4]200
//
//   siftUp(i):   while i is more urgent than its parent, swap them
//   siftDown(i): while a child is more urgent than i, swap i with the more urgent child
//
// WHY A HEAP
//   We only ever need "the most urgent one". A sorted list costs O(n) to insert; the heap
//   costs O(log n) to insert and to take the top.
//
// COST
//   insert, extractMax           O(log n)
//   peek                         O(1)
//   updatePriority, remove       O(n + log n): find the incident's slot with a simple
//                                loop, then one sift. Fine for a few dozen incidents.
//   rebuild                      O(n)
// REAL CODE: src/heap.h, src/heap.cpp.   BRIEF: binary heap priority queue with insert,
//            extract, update and rebuild.

// One heap entry: which incident, its fixed priority key, its arrival minute.
struct HeapItem {
    int id = 0;          // incident ID
    double key = 0;      // priorityKey(...) - bigger is more urgent
    int received = 0;    // tie-breaker: earlier report wins
};

void IncidentHeap::swapItems(int i, int j) {
    HeapItem tmp = a_[i];
    a_[i] = a_[j];
    a_[j] = tmp;
}

// Move item i up while it is more urgent than its parent.
void IncidentHeap::siftUp(int i) {
    while (i > 0) {
        int parent = (i - 1) / 2;
        if (!ranksHigher(a_[i], a_[parent])) break;
        swapItems(i, parent);
        i = parent;
    }
}

// Move item i down, swapping with its more urgent child, until both children are less urgent.
void IncidentHeap::siftDown(int i) {
    int n = a_.size();
    for (;;) {
        int left = 2 * i + 1, right = 2 * i + 2, best = i;
        if (left < n && ranksHigher(a_[left], a_[best])) best = left;
        if (right < n && ranksHigher(a_[right], a_[best])) best = right;
        if (best == i) break;
        swapItems(i, best);
        i = best;
    }
}

// Where is incident `id` in the array? Look at every slot. O(n).
int IncidentHeap::indexOf(int id) const {
    for (int i = 0; i < a_.size(); i++)
        if (a_[i].id == id) return i;
    return -1;
}

// A new incident: add it at the bottom, let it rise to its place.
// (Duplicate IDs are already refused by the incident records, file 17.)
void IncidentHeap::insert(const HeapItem& item) {
    a_.push(item);
    siftUp(a_.size() - 1);
}

// Look at the most urgent incident without taking it (slot 0).
bool IncidentHeap::peek(HeapItem& out) const {
    if (a_.empty()) return false;
    out = a_[0];
    return true;
}

// Take the most urgent incident: the last item moves to the top and sinks to its place.
bool IncidentHeap::extractMax(HeapItem& out) {
    if (a_.empty()) return false;
    out = a_[0];
    int last = a_.size() - 1;
    swapItems(0, last);              // put the last item on top
    a_.removeAt(last);               // removing the last slot is O(1)
    if (!a_.empty()) siftDown(0);
    return true;
}

// An incident was revised: change its key where it is, then move it up or down.
// This is "update the priority IN PLACE", so the heap is never rebuilt for a revision.
bool IncidentHeap::updatePriority(int id, double newKey) {
    int i = indexOf(id);
    if (i < 0) return false;
    double oldKey = a_[i].key;
    a_[i].key = newKey;
    if (newKey > oldKey) siftUp(i);  // more urgent: may need to rise
    else siftDown(i);                // less urgent (or same): may need to sink
    return true;
}

// An incident was cancelled: swap it with the last item, drop the last slot, and fix
// the item that moved into its place.
bool IncidentHeap::remove(int id) {
    int i = indexOf(id);
    if (i < 0) return false;
    int last = a_.size() - 1;
    swapItems(i, last);
    a_.removeAt(last);
    if (i < a_.size()) {             // the item moved into slot i may need to go up or down
        siftUp(i);
        siftDown(i);
    }
    return true;
}

// Build the heap from a whole list at once (when a dataset is loaded).
// Bottom-up: sift down every parent, from the last one to the top. Most items are near
// the bottom and move only a little, so the total work is O(n).
void IncidentHeap::rebuild(const DynArray<HeapItem>& items) {
    a_ = items;
    for (int i = a_.size() / 2 - 1; i >= 0; i--) siftDown(i);
}

// Self-check (tests run it after each of 6,000 random operations):
// no item may be more urgent than its parent.
bool IncidentHeap::verify() const {
    for (int i = 1; i < a_.size(); i++)
        if (ranksHigher(a_[i], a_[(i - 1) / 2])) return false;
    return true;
}
