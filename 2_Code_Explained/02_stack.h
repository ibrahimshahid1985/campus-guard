// =====================================================================================
// 02  STACK - last in, first out
// =====================================================================================
//
// IN ONE LINE
//   A pile: you add on top and take from the top, so the last thing in comes out first.
//
// ITS JOB IN CAMPUSGUARD
//   It puts every route the right way round. Dijkstra (file 08) finds the best route
//   but can only give it BACKWARDS (from the shelter back to the building). File 09
//   pushes those places on this stack and pops them, which reverses the order.
//
// WHAT DEPENDS ON IT
//   Every route the user ever sees:
//     - "Route Hostel_10 -> ... -> Helipad"           (Part 1, menu 1 -> 5)
//     - the route printed with every shelter placement (file 10)
//     - the new route after a road is blocked         (file 13)
//     - the roads counted in the bottleneck report    (file 25)
//   If the stack were wrong, every route would be printed backwards.
//
// HOW IT WORKS
//   It is a DynArray (file 01). The top of the stack is the last item of the array,
//   so adding and removing never moves the other items.
//
// COST   push, pop, top: O(1)
// REAL CODE: src/ds.h, class Stack.   BRIEF: stack; route reconstruction.

template <class T>
class Stack {
    DynArray<T> d_;
public:
    // Put an item on top.
    void push(const T& v) { d_.push(v); }
    // Take the top item off and return it. (Callers check empty() first.)
    T pop() {
        T v = d_[d_.size() - 1];
        d_.removeAt(d_.size() - 1);
        return v;
    }
    // Look at the top item without taking it.
    const T& top() const { return d_[d_.size() - 1]; }
    bool empty() const { return d_.empty(); }
    int size() const { return d_.size(); }
    void clear() { d_.clear(); }
};
