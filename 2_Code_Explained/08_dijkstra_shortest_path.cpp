// =====================================================================================
// 08  DIJKSTRA - the cheapest safe route
// =====================================================================================
//
// IN ONE LINE
//   Finds the lowest-cost route from one place to every other place, using the road
//   costs of file 04 (congested roads count double, blocked roads are never used).
//
// ITS JOB IN CAMPUSGUARD
//   This is the most-used algorithm in the program. Every "how far" question is one
//   Dijkstra run:
//     - route between two places, evacuation plan     (Part 1, menu 1 -> 5, 6)
//     - which shelter is nearest for a group          (file 10)
//     - which free rescue team is nearest an incident (file 20)
//     - did a group's route change after a road closed (file 13)
//     - the cost column and bottlenecks in the reports (file 25)
//
// WHAT IT CHANGES
//   Nothing in the program state. It fills two answer arrays:
//     dist[v]  the cheapest cost to reach v (INF = cannot be reached)
//     prev[v]  the place just before v on that cheapest route (used by file 09)
//
// HOW IT WORKS
//   At the start only the source is known (cost 0); everything else is INF.
//   Repeat:
//     1. Pick the unfinished place u with the smallest cost. Its cost is now final,
//        because every road costs more than 0, so no other way can be cheaper.
//     2. For each road u -> v: if going through u is cheaper than what v had, update v
//        ("relax" the road) and remember prev[v] = u.
//
// WHY THE SIMPLE VERSION (no heap inside Dijkstra)
//   With a matrix we must scan a whole row to find neighbours anyway, so scanning for
//   the closest place costs no extra. One run on the 41-place GIKI map takes about
//   5 microseconds, so the program simply runs it whenever it needs a distance.
//
// COST   O(V^2) time, O(V) memory.
// REAL CODE: src/graph.cpp (dijkstraCore, dijkstra, distance).

// Dijkstra: repeatedly finalise the unfinished node with the smallest distance, then relax
// its neighbours. Stops early when target is finalised (target = -1 means "all nodes").
double Graph::dijkstraCore(int s, int target, double* dist, int* prev, int* expanded) const {
    bool* done = new bool[n_];
    for (int i = 0; i < n_; i++) { dist[i] = INF; prev[i] = -1; done[i] = false; }
    dist[s] = 0;                                       // the start costs nothing
    int count = 0;
    for (;;) {
        // Step 1: the closest place not finished yet.
        int u = -1;                                    // closest unfinished node, O(V) scan
        for (int i = 0; i < n_; i++)
            if (!done[i] && dist[i] < INF && (u < 0 || dist[i] < dist[u])) u = i;
        if (u < 0) break;                              // everything reachable is finished
        done[u] = true;
        count++;
        if (u == target) break;                        // only one destination wanted: done
        // Step 2: try every road out of u.
        for (int v = 0; v < n_; v++) {
            double c = edgeCost(u, v);                 // INF for a blocked road: skipped below
            if (!done[v] && c < INF && dist[u] + c < dist[v]) {
                dist[v] = dist[u] + c;                 // a cheaper way to v, through u
                prev[v] = u;
            }
        }
    }
    delete[] done;
    if (expanded) *expanded = count;
    if (target >= 0) return dist[target];
    return 0;
}

// One run -> cost to EVERY place. Used when many destinations are compared at once:
// all shelters for a group (file 10), all teams for an incident (file 20).
double Graph::dijkstra(int src, double* dist, int* prev) const {
    return dijkstraCore(src, -1, dist, prev, nullptr);
}

// Cost of the best route from s to t, or INF if every route is blocked.
// Cost of the shortest route from s to t (Dijkstra, stops at t). O(V^2).
double Graph::distance(int s, int t) const {
    DynArray<int> path;
    double cost = INF;
    return shortestPath(s, t, path, cost) ? cost : INF;
}
