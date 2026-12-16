// =====================================================================================
// 09  BUILDING THE ROUTE - turning Dijkstra's answer into "A -> B -> C"
// =====================================================================================
//
// IN ONE LINE
//   Turns Dijkstra's prev[] array (file 08) into the list of places to walk through,
//   in the right order, using a stack (file 02).
//
// ITS JOB IN CAMPUSGUARD
//   It is what lets the program SHOW a route, not just its cost. Every route printed
//   comes from here:
//     - "Dijkstra: Hostel_10 -> Hostel_2 -> ... -> Helipad (cost 839)"   (menu 1 -> 5)
//     - the nearest shelter for each building, the evacuation plan     (menu 1 -> 6)
//     - "#1: 330 from Hostel_3 -> Central_Mess (route ...)"            (file 10)
//     - "Allocation #2 rerouted: ..."                                  (file 13)
//     - the roads each group walks, for the bottleneck report          (file 25)
//
// WHAT IT CHANGES
//   Nothing in the program state: it only builds the route list.
//
// HOW IT WORKS
//   prev[v] says where we came from to reach v. Starting at the destination t and
//   following prev gives the route BACKWARDS:  t, prev[t], prev[prev[t]], ..., s
//   Push each place on a stack, then pop them all: a stack gives them back in reverse,
//   so the route comes out forwards:  s, ..., t
//
// EXAMPLE   Hostel_10 -> Helipad
//   following prev:  Helipad, Faculty_Club, Hostel_12, ..., Hostel_2, Hostel_10  (push)
//   popping:         Hostel_10 -> Hostel_2 -> ... -> Faculty_Club -> Helipad
//
// COST   buildPath O(route length);  shortestPath O(V^2) because of Dijkstra.
// REAL CODE: src/graph.cpp (buildPath, shortestPath, nearestShelter).

// Route reconstruction: follow prev[] back from t to s pushing onto a stack,
// then pop to read the route forwards (s first).
void Graph::buildPath(const int* prev, int s, int t, DynArray<int>& path) const {
    Stack<int> st;
    for (int v = t; v != -1; v = prev[v]) {
        st.push(v);
        if (v == s) break;
    }
    path.clear();
    while (!st.empty()) path.push(st.pop());
}

// "Give me the route from s to t": Dijkstra (stopping at t), then the stack.
// false + an empty route means every way is blocked; the caller then says
// "No feasible route" instead of printing one.
bool Graph::shortestPath(int s, int t, DynArray<int>& path, double& cost, SearchStats* stats) const {
    double* dist = new double[n_];
    int* prev = new int[n_];
    int count = 0;
    double c = dijkstraCore(s, t, dist, prev, &count);
    bool ok = c < INF;
    if (ok) { buildPath(prev, s, t, path); cost = c; }
    else path.clear();
    if (stats) stats->expanded = count;
    delete[] dist;
    delete[] prev;
    return ok;
}

// Nearest shelter from src, for the Part 1 evacuation plan (it ignores shelter space;
// file 10 is the version that also checks room and safety).
int Graph::nearestShelter(int src, DynArray<int>& path, double& cost) const {
    double* dist = new double[n_];
    int* prev = new int[n_];
    dijkstra(src, dist, prev);
    int best = -1;
    for (int i = 0; i < n_; i++)
        if (nodes_[i].type == SHELTER && dist[i] < INF && (best < 0 || dist[i] < dist[best])) best = i;
    if (best >= 0) { buildPath(prev, src, best, path); cost = dist[best]; }
    delete[] dist;
    delete[] prev;
    return best;
}
