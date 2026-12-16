// =====================================================================================
// 10  CHOOSING A SHELTER - nearest one that is reachable, safe and has room
// =====================================================================================
//
// IN ONE LINE
//   Sends a whole group to the nearest shelter that can take ALL of them, and writes
//   down why every nearer shelter was skipped.
//
// ITS JOB IN CAMPUSGUARD
//   This is the heart of Part 2: it turns "300 people must leave Hostel_3" into
//   "300 people go to Central_Mess by this route, because ...".
//
// WHAT IT CHANGES
//   When a shelter is chosen:
//     - that shelter's occupancy goes up         -> it has fewer free places for the
//                                                   NEXT group, which may now be sent
//                                                   somewhere else
//     - a new allocation record is added         -> it appears in the assignments and
//                                                   utilisation reports (file 25) and
//                                                   in the "people placed" status line
//     - the allocation's ID goes in an AVL index -> so cancel / revise (file 12) can
//                                                   find it quickly
//   If no shelter fits, it changes nothing and returns false; file 11 then puts the
//   group in the waiting queue.
//
// THE RULE AND WHY
//   - WHOLE group only: families are not split, and because a group only goes where it
//     fits completely, a shelter can NEVER go over capacity (brief requirement).
//   - NEAREST by safe route cost (Dijkstra, file 08): people walk the least.
//   - A shelter is skipped if it is unreachable, marked unsafe, full, or too small for
//     the group, and the reason is kept: "Central_Mess has only 20 free, rerouted to
//     Main_Ground" (brief: "choose an alternative and print the reason").
//
// WHAT IT DEPENDS ON
//   The map's road statuses (04) through Dijkstra (08); the shelters' capacity and
//   unsafe flags, which file 12 can change. So blocking a road or marking a shelter
//   unsafe changes where the NEXT group is sent.
//
// COST   O(V^2 + S^2): one Dijkstra, then sorting the S shelters (only 5 on campus).
// REAL CODE: src/shelters.h, src/shelters.cpp (sortSheltersByDistance, place).

// ---- the records Part 2 keeps (src/shelters.h) ----------------------------------------

// One shelter's live state. occupancy changes with every placement, cancel and move.
struct ShelterRec { int node = 0; int capacity = 0; int occupancy = 0; bool unsafe = false; };
// One decision "these people go to this shelter", with the reason shown to the user.
// active becomes false when it is cancelled (the record is kept for history).
struct Allocation { int id = 0; int origin = 0; int shelter = 0; int people = 0; bool active = true; std::string reason; };
// One group still waiting for space. seq is its place in line ("queued #3").
struct WaitEntry  { int origin = 0; int people = 0; int seq = 0; };

// Everything that changes in Part 2: shelters, allocations and the waiting queue.
struct ShelterState {
    DynArray<ShelterRec> shelters;
    DynArray<Allocation> allocs;
    Queue<WaitEntry> waiting;          // FIFO: groups that could not be placed yet
    int nextAllocId = 1;
    int nextWaitSeq = 1;
    int evacuees = 0;                  // people in the system = placed + waiting (checked by audit)
};
// The class also keeps two AVL indexes (file 15) to find a record by its ID in O(log n):
//   shelterIdx_ : shelter place ID -> position in shelters
//   allocIdx_   : allocation ID    -> position in allocs

// ---- choosing (src/shelters.cpp) ------------------------------------------------------

// Adds one more skip reason to the list, e.g. "Central_Mess full, Helipad unsafe".
static void addReason(std::string& why, const std::string& text) {
    if (!why.empty()) why += ", ";
    why += text;
}

// Puts the shelters in order, nearest first, for this group's building.
// One Dijkstra run gives the cost to every shelter at once; then a small insertion
// sort orders them (unreachable shelters have cost INF, so they end up last).
void ShelterSystem::sortSheltersByDistance(int origin, int* order, double* dist) const {
    int m = s_.shelters.size();
    double* all = new double[g_.size()];
    int* prev = new int[g_.size()];
    g_.dijkstra(origin, all, prev);
    for (int i = 0; i < m; i++) {
        order[i] = i;
        dist[i] = all[s_.shelters[i].node];
    }
    delete[] all;
    delete[] prev;
    // Insertion sort: slide each shelter left past every shelter that is farther away.
    for (int i = 1; i < m; i++) {
        int key = order[i];
        int j = i - 1;
        while (j >= 0) {
            int other = order[j];
            bool after = dist[other] > dist[key] ||
                         (dist[other] == dist[key] && s_.shelters[other].node > s_.shelters[key].node);
            if (!after) break;
            order[j + 1] = order[j];
            j--;
        }
        order[j + 1] = key;
    }
}

// Tries the shelters nearest first and places the group in the first one that fits.
// Returns true if placed; false (and nothing changed) if no shelter can take it now.
bool ShelterSystem::place(int origin, int people, std::string& msg, std::string& why) {
    int m = s_.shelters.size();
    int* order = new int[m];
    double* dist = new double[m];
    sortSheltersByDistance(origin, order, dist);

    bool placed = false;
    why.clear();
    for (int q = 0; q < m && !placed; q++) {
        ShelterRec& sh = s_.shelters[order[q]];
        double cost = dist[order[q]];
        const std::string& name = g_.node(sh.node).name;
        // The four reasons to skip a shelter. Each one is remembered for the message.
        if (cost >= INF) { addReason(why, name + " unreachable"); continue; }   // roads blocked (04)
        if (sh.unsafe)   { addReason(why, name + " unsafe"); continue; }        // marked unsafe (12)
        int freeSpots = sh.capacity - sh.occupancy;
        if (freeSpots <= 0) { addReason(why, name + " full"); continue; }
        if (freeSpots < people) { addReason(why, name + " has only " + num(freeSpots) + " free"); continue; }

        // This shelter fits everyone: record the decision.
        int take = people;                                            // it fits, so capacity is never exceeded
        Allocation a;
        a.id = s_.nextAllocId++;
        a.origin = origin;
        a.shelter = sh.node;
        a.people = take;
        a.reason = why.empty() ? "nearest feasible shelter" : why + ", rerouted to " + name;
        sh.occupancy += take;                     // fewer free places for the next group
        placed = true;
        s_.allocs.push(a);                        // now shows in the reports and status line
        allocIdx_.insert(a.id, s_.allocs.size() - 1);   // so cancel / revise can find it

        // Tell the user: who goes where, by which route (file 09), at what cost, and why.
        DynArray<int> route;
        g_.shortestPath(origin, sh.node, route);
        msg += "  #" + num(a.id) + ": " + num(take) + " from " + g_.node(origin).name + " -> " + name + " (route ";
        for (int i = 0; i < route.size(); i++) {
            msg += g_.node(route[i]).name;
            if (i + 1 < route.size()) msg += ">";
        }
        msg += ", cost " + num(cost) + "). Reason: " + a.reason + "\n";
    }
    delete[] order;
    delete[] dist;
    return placed;
}
