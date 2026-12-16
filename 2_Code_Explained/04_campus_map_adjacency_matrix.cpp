// =====================================================================================
// 04  THE CAMPUS MAP - places, roads, and what a road "costs"
// =====================================================================================
//
// IN ONE LINE
//   The map of GIKI: every place, every road between two places, and the status of
//   each road (OPEN, CONGESTED, BLOCKED, HAZARDOUS).
//
// ITS JOB IN CAMPUSGUARD
//   This is the ground truth that every decision stands on. Routes, shelter choices,
//   team travel costs, zones and reports are all worked out from this map.
//
// WHAT IT CHANGES
//   setStatus() changes ONE road's status. That single change spreads through the
//   whole program, because every algorithm asks edgeCost() about each road:
//     road BLOCKED -> BFS (06) and DFS (07) can't pass  -> places can be cut off
//                  -> Dijkstra (08) finds a detour      -> routes get longer
//                  -> shelter choice (10) may change    -> groups are rerouted (13)
//                  -> dispatch (20) may pick another team, or none can reach
//                  -> reports (25) show new bottlenecks and cut-off zones
//
// THE KEY IDEA: the cost model (edgeCost)
//   OPEN road       cost = its length in metres
//   CONGESTED road  cost = 2 x its length (slow, so avoid it if there is another way)
//   BLOCKED or HAZARDOUS, or no road at all: cost = INF (never used)
//   So "the shortest route" in this program always means "the shortest SAFE route".
//
// HOW THE ROADS ARE STORED: an adjacency matrix
//   A V x V table (V = number of places). Cell [i][j] holds the road from i to j.
//            Hostel_1  Hostel_9  Helipad
//   Hostel_1    -        80m       -
//   Hostel_9   80m        -      300m
//   Helipad     -       300m       -
//   Roads are two-way, so [i][j] and [j][i] always hold the same road.
//   WHY: "is there a usable road between a and b?" is answered at once, O(1), and
//   statuses change often in an emergency. 41 places -> 1,681 cells: tiny.
//
// COST   edgeCost O(1),  setStatus O(1),  memory O(V^2)
// REAL CODE: src/graph.h, src/graph.cpp.   BRIEF: campus model; adjacency matrix.

// ---- the data (src/graph.h) -----------------------------------------------------------

// The kinds of place, and the four road statuses named in the brief.
enum NodeType { BUILDING, GATE, SHELTER };
enum Status { OPEN, CONGESTED, BLOCKED, HAZARDOUS };

// One place on campus. capacity is only used by shelters (how many people fit).
struct Node {
    int id = 0; std::string name; NodeType type = BUILDING;
    double x = 0, y = 0;
    int capacity = 0;     // shelter capacity (used by Part 2)
    int occupancy = 0;    // shelter occupancy (used by Part 2)
};
// One road (one cell of the matrix). exists = false means "no road between these two".
// capacity = how many people the road can carry; the bottleneck report (25) uses it.
struct Edge {
    bool exists = false; double dist = 0; int capacity = 0; Status status = OPEN;
};

// "Infinity": the cost of a road that cannot be used.
const double INF = 1e18;

// Inside the Graph class the matrix is one array of V*V roads, row after row:
//   int n_; Node* nodes_; Edge* m_;
//   Edge& at(int i, int j) { return m_[i * n_ + j]; }      <- cell [i][j]

// ---- the cost of a road (src/graph.cpp) -----------------------------------------------

// Every route-finding algorithm in the project calls this for each road it looks at.
// OPEN = distance, CONGESTED = 2 x distance, BLOCKED / HAZARDOUS / no corridor = INF (impassable)
double Graph::edgeCost(int i, int j) const {
    const Edge& e = at(i, j);
    if (!e.exists || e.status == BLOCKED || e.status == HAZARDOUS) return INF;
    if (e.status == CONGESTED) return e.dist * 2.0;
    return e.dist;
}

// ---- changing a road (a live update) --------------------------------------------------

// Called when a road is reported blocked / congested / hazardous / cleared (file 13).
// A wrong request is refused with a reason and nothing changes.
bool Graph::setStatus(int i, int j, Status s, std::string& err) {
    if (i < 0 || j < 0 || i >= n_ || j >= n_ || i == j) { err = "invalid locations"; return false; }
    if (!at(i, j).exists) { err = "no corridor between these locations"; return false; }
    // Both directions change: the road is blocked for people going either way.
    at(i, j).status = s;
    at(j, i).status = s;
    return true;
}

// ---- finding a place by its ID --------------------------------------------------------

// Turns a place ID (from the file or typed by the user) into its row in the matrix.
// It looks at each place in turn, O(V). That is fine: it only runs when a file is
// loaded or a user types an ID, never inside the route algorithms.
int Graph::indexOfId(int id) const { return findId(nodes_, n_, id); }   // O(V)
