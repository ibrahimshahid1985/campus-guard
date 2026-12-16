// =====================================================================================
// 06  BFS (breadth-first search) - "which shelters can I still reach from here?"
// =====================================================================================
//
// IN ONE LINE
//   Starting from one place, finds every place that can be reached using usable roads,
//   and how many roads away each one is.
//
// ITS JOB IN CAMPUSGUARD
//   Answers the brief's first question: from this building, which shelters can people
//   actually get to? (Part 1, menu 1 -> 3.) After a road is blocked, running it again
//   shows which shelters are now out of reach.
//
// WHAT IT CHANGES
//   Nothing. It only reads the map (file 04) and reports. It is a QUESTION, not an action.
//
// HOW IT CONNECTS TO THE REST
//   It only follows roads whose edgeCost (file 04) is not INF. So the moment a road is
//   marked BLOCKED or HAZARDOUS, BFS stops crossing it, and the answer changes.
//   BFS and DFS (file 07) must always agree on what is reachable; tests check this on
//   thousands of place pairs.
//
// HOW IT WORKS (like a ripple in water)
//   1. The start place is 0 roads away. Put it in a queue (file 03).
//   2. Take the place at the front of the queue. Every neighbour not reached yet is
//      one road further away: record that and put it at the back of the queue.
//   3. Repeat until the queue is empty. Places never reached keep hops = -1.
//   The queue makes it finish all places 1 road away before any place 2 roads away.
//
// EXAMPLE   from Hostel_1:  Hostel_1 = 0;  Hostel_9, Hostel_3 = 1;  Sports_Complex = 2 ...
//
// COST   O(V^2): each place leaves the queue once and checks its whole matrix row.
// REAL CODE: src/graph.cpp (Graph::bfs, Graph::reachableShelters).

// Breadth-first search: hops[v] = fewest corridors from src to v, or -1 if unreachable.
void Graph::bfs(int src, int* hops) const {
    for (int i = 0; i < n_; i++) hops[i] = -1;     // nothing reached yet
    Queue<int> q;
    hops[src] = 0;                                 // the start is 0 roads away
    q.enqueue(src);
    while (!q.empty()) {
        int u = q.dequeue();                       // the place found earliest
        for (int v = 0; v < n_; v++) {
            // v is new, and the road u - v can be used (not blocked or hazardous)
            if (hops[v] < 0 && edgeCost(u, v) < INF) {
                hops[v] = hops[u] + 1;             // one road further than u
                q.enqueue(v);
            }
        }
    }
}

// The answer shown to the user: every SHELTER that BFS reached.
void Graph::reachableShelters(int src, DynArray<int>& out) const {
    int* hops = new int[n_];
    bfs(src, hops);
    for (int i = 0; i < n_; i++)
        if (hops[i] >= 0 && nodes_[i].type == SHELTER) out.push(i);
    delete[] hops;
}
