// =====================================================================================
// 01  DYNAMIC ARRAY - the list that grows
// =====================================================================================
//
// IN ONE LINE
//   A list of items that gets bigger by itself when it is full.
//
// ITS JOB IN CAMPUSGUARD
//   This is where the program KEEPS its data. Every list in the project is one of these:
//     - the places on the map              (file 05 fills it when the dataset loads)
//     - the shelters and the allocations   (file 10)
//     - the rescue teams                   (file 16)
//     - the incidents                      (file 17)
//     - the heap of waiting incidents      (file 19 is built on top of it)
//     - the rows of every report           (file 25)
//   The brief forbids std::vector, so we wrote our own.
//
// WHAT DEPENDS ON IT
//   Everything. If push() lost an item, a team or an incident would silently vanish.
//   tests/ check the counts after thousands of random operations.
//
// HOW IT WORKS
//   - The items sit side by side in one block of memory, so item i is found at once.
//   - When the block is full, we make a block twice as big and copy the items over.
//     Doubling means copying happens rarely, so adding stays fast on average.
//
// THE FOUR OPERATIONS THE BRIEF ASKS FOR
//   insert    push(x)          add at the end              O(1) on average
//   update    a[i] = x         change an item in place     O(1)
//   delete    removeAt(i)      remove, shift the rest left O(n)
//   traverse  for i in 0..size()-1                         O(n)
//
// REAL CODE: src/ds.h, class DynArray.   BRIEF: arrays; no STL containers.

template <class T>
class DynArray {
    T* a_;           // the memory block holding the items
    int n_;          // items in use
    int cap_;        // allocated slots

    // Called only when the block is full: make one twice as big, copy, free the old one.
    void grow() {
        int nc = cap_ ? cap_ * 2 : 8;
        T* b = new T[nc];
        for (int i = 0; i < n_; i++) b[i] = a_[i];
        delete[] a_;
        a_ = b;
        cap_ = nc;
    }
public:
    // A new list is empty and has no memory yet.
    DynArray() : a_(nullptr), n_(0), cap_(0) {}

    // Copying gives a fully separate list (a "deep copy"). The reports copy lists of
    // rows and sort the copy, so the program's real data is never reordered by a report.
    DynArray(const DynArray& o) : a_(nullptr), n_(0), cap_(0) {
        for (int i = 0; i < o.n_; i++) push(o.a_[i]);
    }
    DynArray& operator=(const DynArray& o) {
        if (this != &o) {
            n_ = 0;
            for (int i = 0; i < o.n_; i++) push(o.a_[i]);
        }
        return *this;
    }
    // Frees the memory when the list is no longer needed (no memory leaks).
    ~DynArray() { delete[] a_; }

    // INSERT: e.g. a new incident is reported -> the incident list gets one more item.
    void push(const T& v) {
        if (n_ == cap_) grow();
        a_[n_++] = v;
    }
    // READ / UPDATE item i directly, e.g. teams[i].available = false when a team is sent out.
    T& operator[](int i) { return a_[i]; }
    const T& operator[](int i) const { return a_[i]; }
    int size() const { return n_; }
    bool empty() const { return n_ == 0; }
    // Forget all items (the memory is kept and reused).
    void clear() { n_ = 0; }
    // DELETE item i, e.g. a rescue team is removed from the records.
    void removeAt(int i) {                       // shifts later items left by one
        for (int k = i; k + 1 < n_; k++) a_[k] = a_[k + 1];
        n_--;
    }
};
