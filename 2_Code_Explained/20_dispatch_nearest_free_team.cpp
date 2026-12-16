// =====================================================================================
// 20  DISPATCH - send the nearest free team to the most urgent incident
// =====================================================================================
//
// IN ONE LINE
//   Takes the most urgent incident from the heap and gives it the free rescue team with
//   the cheapest safe route to it.
//
// ITS JOB IN CAMPUSGUARD
//   This is where Part 3 ACTS. It joins everything together:
//     urgency           from the heap (19) and the priority rule (18)
//     location + cost   from Dijkstra (08) over the current road statuses (04)
//     free teams        from the team records (16)
//   Part 3 menu 5 = dispatch one; menu 6 = dispatch all free teams.
//
// WHAT IT CHANGES (in assign)
//   the team      available = false, linked to the incident -> "teams free" goes down,
//                                                             it can't be sent again
//   the incident  status = DISPATCHED, linked to the team    -> leaves the waiting list
//                                                             (taken off the heap)
//   Both show in the reports (25). Completing or cancelling (21) undoes the link.
//
// NO DOUBLE ASSIGNMENT (brief requirement)
//   Only teams with available == true are looked at, and assign() makes the team busy
//   immediately, so one team can never be sent to two incidents. The dispatch check
//   (file 21) proves it after each of 4,000 random test steps.
//
// WHEN THERE IS A PROBLEM, IT SAYS SO
//   - No free team: "Insufficient rescue resources: all 6 teams are busy." The incident
//     stays WAITING at the top until a team completes its task.   (scenario 04)
//   - The top incident can't be reached by any free team (roads blocked): it is skipped
//     for now and put back, so the free teams help the next incident instead of waiting.
//
// WHY GREEDY
//   "Most urgent first, nearest free team" is simple, fast and easy to defend. It does
//   not minimise the TOTAL travel of all teams; that would need a heavier method.
//
// COST   one dispatch: O(log n) to take from the heap + O(V^2) Dijkstra + O(m) teams.
// REAL CODE: src/dispatch.cpp (nearestFreeTeam, assign, dispatchNext, dispatchAll).

// One Dijkstra run FROM the incident gives the cost to every place, so also to every
// team (roads are two-way). Then pick the cheapest free team; the second cheapest is
// only remembered to explain the choice ("next nearest Bravo, cost 410").
int Dispatcher::nearestFreeTeam(int node, double& cost, int& second, double& secondCost) const {
    double* dist = new double[g_.size()];
    int* prev = new int[g_.size()];
    g_.dijkstra(node, dist, prev);
    int best = -1;
    second = -1;
    cost = secondCost = INF;
    for (int t = 0; t < teams_.count(); t++) {
        if (!teams_.team(t).available) continue;               // busy teams are never considered
        double c = dist[teams_.team(t).node];
        if (c >= INF) continue;                                   // no open route
        if (c < cost) { second = best; secondCost = cost; best = t; cost = c; }
        else if (c < secondCost) { second = t; secondCost = c; }
    }
    delete[] dist;
    delete[] prev;
    return best;
}

// Link team and incident, both ways. THIS is the line that changes the program state.
void Dispatcher::assign(int teamPos, int incPos) {
    TeamRec& t = teams_.teamMut(teamPos);
    Incident& in = inc_.atMut(incPos);
    t.available = false;
    t.incident = in.id;
    in.status = DISPATCHED;
    in.team = t.id;
}

// Dispatch the next incident. Returns true if a team was sent.
bool Dispatcher::dispatchNext(int now, std::string& msg) {
    msg.clear();
    HeapItem top;
    if (!queue_.peek(top)) { msg = "  No incidents are waiting.\n"; return false; }
    int free = freeTeams();
    if (free == 0) {
        // Not enough teams: explain, and leave the incident waiting at the top.
        const Incident& in = inc_.at(inc_.find(top.id));
        msg = "  Insufficient rescue resources: all " + num(teams_.count()) + " teams are busy. #" + num(in.id) + " " + in.name +
              " (score " + num(liveScore(in, now)) + ") stays WAITING at the top of the queue until a team completes its task.\n";
        return false;
    }

    DynArray<HeapItem> skipped;                                   // reachable by no free team
    bool sent = false;
    while (!sent && queue_.extractMax(top)) {                     // most urgent first
        int ip = inc_.find(top.id);
        const Incident& in = inc_.at(ip);
        double cost, secondCost;
        int second;
        int best = nearestFreeTeam(in.node, cost, second, secondCost);
        if (best < 0) {
            msg += "  No feasible route: none of the " + num(free) + " free team(s) can reach " + place(in.node) +
                   " (corridors blocked or hazardous). #" + num(in.id) + " " + in.name + " (score " +
                   num(liveScore(in, now)) + ") stays WAITING.\n";
            skipped.push(top);
            continue;
        }
        // The decision, with every reason: score breakdown, team, travel cost, runner-up.
        const TeamRec& t = teams_.team(best);
        msg += "  Dispatch #" + num(in.id) + " " + in.name + " (score " + num(liveScore(in, now)) + ") at " + place(in.node) +
               ": " + scoreBreakdown(in, now) + ".\n" +
               "    -> team " + t.name + " from " + place(t.node) + ", travel cost " + num(cost);
        if (second >= 0) msg += " (nearest of " + num(free) + " free teams; next nearest " + teams_.team(second).name +
                                ", cost " + num(secondCost) + ")";
        else if (free == 1) msg += " (the only free team)";
        else msg += " (the only free team with an open route there)";
        msg += ".\n";
        assign(best, ip);                                         // already off the heap: extractMax took it
        sent = true;
    }
    for (int i = 0; i < skipped.size(); i++) queue_.insert(skipped[i]);   // back on the heap, still WAITING
    return sent;
}

// "Dispatch all free teams": repeat until no free team can reach a waiting incident.
// The last message says why it stopped (all busy, or nothing reachable).
int Dispatcher::dispatchAll(int now, std::string& msg) {
    msg.clear();
    std::string m;
    int sent = 0;
    while (dispatchNext(now, m)) { msg += m; sent++; }
    msg += m + "  Sent " + num(sent) + " team(s); " + num(queue_.size()) + " incident(s) still waiting.\n";
    return sent;
}
