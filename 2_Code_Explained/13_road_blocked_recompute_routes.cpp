// =====================================================================================
// 13  A ROAD IS BLOCKED OR OPENED - the whole plan reacts
// =====================================================================================
//
// IN ONE LINE
//   Changes one road's status, then re-checks every group's route and the waiting queue,
//   and tells the user exactly what changed.
//
// ITS JOB IN CAMPUSGUARD
//   This is the brief's "blockage" update and "recompute routes after a corridor changes".
//   It runs from Part 1 menu 1 -> 7 and from Part 3 "Report an issue" (blocked /
//   congested / hazardous road, or road cleared).
//
// WHAT IT CHANGES, STEP BY STEP
//   1. Remember every group's route cost BEFORE the change.
//   2. Change the road in the map (file 04). From this moment, every algorithm sees it:
//        BFS (06), DFS zones (07), Dijkstra (08), shelter choice (10), dispatch (20).
//   3. Work out every group's route again. Print each group whose route changed:
//        "Allocation #2 (200 people) rerouted: Hostel_3>...>Sports_Complex, cost 261 -> 313"
//   4. Retry the waiting queue (file 11): an OPENED road may let a waiting group through.
//   5. Warn about any group that now has NO route at all to its shelter, so the staff
//      can move it (revise, file 12).
//   Also affected without any extra code: the zone count (menu 1 -> 4), which teams
//   can reach which incidents, and the bottleneck and risk reports (25).
//
// THERE IS NO UNDO
//   To go back, open the road again: the same steps run and the routes return.
//   (Scenario 01 blocks two roads, then opens them, and the first route comes back.)
//
// COST   O(A x V^2): one Dijkstra per group, before and after.
// REAL CODE: src/shelters.cpp (changeCorridor, routeCosts, routeChanges, routeWarnings).

bool changeCorridor(Graph& g, ShelterSystem& ss, int a, int b, Status s, std::string& msg) {
    msg.clear();
    // Refuse a road that does not exist, or a change to the status it already has.
    if (a < 0 || b < 0 || a >= g.size() || b >= g.size() || a == b || !g.hasEdge(a, b)) {
        msg = "  ! No corridor between those locations.\n";
        return false;
    }
    Status old = g.edge(a, b).status;
    if (old == s) { msg = std::string("  ! Corridor is already ") + statusName(s) + ".\n"; return false; }
    DynArray<double> costsBefore = ss.routeCosts();    // step 1
    std::string err;
    g.setStatus(a, b, s, err);                         // step 2: the map changes here
    msg = "  Corridor " + g.node(a).name + " - " + g.node(b).name + ": " + statusName(old) + " -> " + statusName(s) +
          "; routes recomputed.\n";
    msg += ss.routeChanges(costsBefore);               // groups whose best route is now different
    ss.retryWaiting(msg);                              // an opened corridor may let waiting groups through
    msg += ss.routeWarnings();                         // a closed one may cut existing allocations off
    return true;
}

// Step 1: every group's current route cost (INF if it has no route).
// Route cost of every allocation right now (INF if no route). One Dijkstra per allocation, O(A x V^2).
DynArray<double> ShelterSystem::routeCosts() {
    DynArray<double> costs;
    for (int i = 0; i < s_.allocs.size(); i++) costs.push(g_.distance(s_.allocs[i].origin, s_.allocs[i].shelter));
    return costs;
}

// Step 3: compare before and after, and describe each new route.
// After a corridor change: tells which active groups now take a different route, and the new one.
// (Groups with no route at all are reported by routeWarnings.)
std::string ShelterSystem::routeChanges(const DynArray<double>& before) {
    std::string w;
    for (int i = 0; i < s_.allocs.size() && i < before.size(); i++) {
        const Allocation& a = s_.allocs[i];
        double now = g_.distance(a.origin, a.shelter);
        if (!a.active || now >= INF || now == before[i]) continue;   // nothing to report
        DynArray<int> route;
        g_.shortestPath(a.origin, a.shelter, route);
        w += "  Allocation #" + num(a.id) + " (" + num(a.people) + " people) rerouted: ";
        for (int k = 0; k < route.size(); k++) w += g_.node(route[k]).name + (k + 1 < route.size() ? ">" : "");
        w += ", cost " + (before[i] >= INF ? std::string("none") : num(before[i])) + " -> " + num(now) + ".\n";
    }
    return w;
}

// Step 5: groups that can no longer reach their shelter at all.
std::string ShelterSystem::routeWarnings() {
    std::string w;
    for (int i = 0; i < s_.allocs.size(); i++) {
        const Allocation& a = s_.allocs[i];
        if (a.active && g_.distance(a.origin, a.shelter) >= INF)
            w += "  WARNING: allocation #" + num(a.id) + " (" + g_.node(a.origin).name + " -> " + g_.node(a.shelter).name +
                 ") has no open route any more; consider revising it.\n";
    }
    return w;
}
