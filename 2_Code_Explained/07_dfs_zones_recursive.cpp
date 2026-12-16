// =====================================================================================
// 07  RECURSIVE DFS (depth-first search) - "has the campus been cut into pieces?"
// =====================================================================================
//
// IN ONE LINE
//   Splits the campus into ZONES: groups of places that can all reach each other.
//
// ITS JOB IN CAMPUSGUARD
//   Normally all of GIKI is one zone. When a road is blocked, part of the campus can be
//   cut off. DFS finds those pieces, and the program uses that to:
//     - print the number of zones when a dataset is loaded ("...; 1 zone(s).")
//     - list the zones, and warn about a zone with NO shelter   (Part 1, menu 1 -> 4)
//     - flag incidents in such a zone as "CUT OFF from every shelter" in the
//       high-risk zones report (file 25)
//
// WHAT IT CHANGES
//   Nothing. It reads the map (file 04) and labels each place with a zone number.
//
// EXAMPLE (scenario 05)
//   The road Medical_Centre - Colony_Gate becomes HAZARDOUS. DFS now finds 2 zones:
//   the main campus, and the colony (Colony_Gate, Residential_Mosque, Officers_Hostel,
//   C_Type_Villas). The colony has no shelter, so its people are cut off.
//   Opening the road again -> DFS finds 1 zone.
//
// HOW IT WORKS
//   From a place, go to an unvisited neighbour, then to ITS unvisited neighbour, and so
//   on, as deep as possible; when stuck, go back one step and try the next neighbour.
//   Everything reached from one start is one zone. A place still unvisited after that
//   starts the next zone.
//
// WHY RECURSION (the brief asks for it)
//   "Mark me, then do the same for each unvisited neighbour" is a function calling
//   itself. The computer's call stack remembers where to come back to.
//
// COST   O(V^2): each place is visited once and checks its matrix row.
// REAL CODE: src/graph.cpp (dfsVisit, findZones, zoneCount).

// Recursive depth-first search: gives every location reachable from u the zone number id.
void Graph::dfsVisit(int u, int* comp, int id) const {
    comp[u] = id;                       // u belongs to zone `id` (and is now visited)
    for (int v = 0; v < n_; v++)
        // an unvisited neighbour over a usable road: visit it, and everything behind it
        if (comp[v] < 0 && edgeCost(u, v) < INF) dfsVisit(v, comp, id);
}

// Labels every place with its zone (comp[i]) and returns how many zones there are.
int Graph::findZones(int* comp) const {
    for (int i = 0; i < n_; i++) comp[i] = -1;    // -1 = not visited yet
    int zones = 0;
    for (int i = 0; i < n_; i++)
        if (comp[i] < 0) dfsVisit(i, comp, zones++);   // an unvisited place starts a new zone
    return zones;
}

// Just the number of zones: printed when a dataset loads and in menu 1 -> 4.
int Graph::zoneCount() const {                         // O(V^2)
    int* comp = new int[n_];
    int zones = findZones(comp);
    delete[] comp;
    return zones;
}
