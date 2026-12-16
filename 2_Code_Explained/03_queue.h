// =====================================================================================
// 03  QUEUE - first in, first out
// =====================================================================================
//
// IN ONE LINE
//   A line at a counter: join at the back, get served from the front.
//
// ITS JOB IN CAMPUSGUARD (two jobs)
//   1. FAIRNESS FOR PEOPLE. When no shelter has room for a group, the group waits in
//      this queue (file 11). When space opens up, the group that waited LONGEST is
//      tried first. This is how the program handles "unserved people" from the brief.
//   2. BFS ORDER. BFS (file 06) keeps the places it still has to visit in a queue.
//      Taking them in the order they were found is what makes BFS spread out evenly.
//
// WHAT DEPENDS ON IT
//   - The "waiting for space" number in the main menu's status line.
//   - The "Unserved people" report (file 25).
//   - The audit's "nobody lost" check (file 14) counts the people in this queue.
//   If it served the wrong group first, the plan would not be fair any more.
//
// HOW IT WORKS: a "circular" array
//   An array plus two numbers: where the front is (head_) and how many items (n_).
//   The back is at (head_ + n_) % cap_. The % makes the position wrap round to the
//   start of the array, so space freed at the front is reused and nothing is shifted.
//
//     cap_ = 8, head_ = 6, n_ = 3:   [ C . . . . . A B ]
//                                      ^ back      ^ front (A is served first)
//
// COST   enqueue, dequeue, front, at(i): O(1)
// REAL CODE: src/ds.h, class Queue.   BRIEF: queue; waiting queue; BFS.

template <class T>
class Queue {
    T* a_;
    int head_;       // index of the front item
    int n_;          // items in use
    int cap_;

    // When full: copy the items, front first, into an array twice as big.
    void grow() {                                // copy items in order, starting at index 0
        int nc = cap_ ? cap_ * 2 : 8;
        T* b = new T[nc];
        for (int i = 0; i < n_; i++) b[i] = a_[(head_ + i) % cap_];
        delete[] a_;
        a_ = b;
        head_ = 0;
        cap_ = nc;
    }
public:
    Queue() : a_(nullptr), head_(0), n_(0), cap_(0) {}
    // Copying a queue copies every item in the same order.
    Queue(const Queue& o) : a_(nullptr), head_(0), n_(0), cap_(0) {
        for (int i = 0; i < o.n_; i++) enqueue(o.at(i));
    }
    Queue& operator=(const Queue& o) {
        if (this != &o) {
            head_ = 0;
            n_ = 0;
            for (int i = 0; i < o.n_; i++) enqueue(o.at(i));
        }
        return *this;
    }
    ~Queue() { delete[] a_; }

    // Look at the i-th item from the front without removing it. Used to PRINT the
    // waiting list and to COUNT waiting people, without changing the queue.
    const T& at(int i) const { return a_[(head_ + i) % cap_]; }   // i-th item from the front
    // Join at the back (a group starts waiting).
    void enqueue(const T& v) {
        if (n_ == cap_) grow();
        a_[(head_ + n_) % cap_] = v;             // wraps around the end of the array
        n_++;
    }
    // Leave from the front (the longest-waiting group gets its turn).
    T dequeue() {
        T v = a_[head_];
        head_ = (head_ + 1) % cap_;
        n_--;
        return v;
    }
    const T& front() const { return a_[head_]; }
    bool empty() const { return n_ == 0; }
    int size() const { return n_; }
};
