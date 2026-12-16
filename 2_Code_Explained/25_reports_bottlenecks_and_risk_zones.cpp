// =====================================================================================
// 25  REPORTS - the tables the staff read, including bottlenecks and high-risk zones
// =====================================================================================
//
// IN ONE LINE
//   Turns the program's live state into sorted tables (main menu 4).
//
// ITS JOB IN CAMPUSGUARD
//   This is where all the other parts SHOW their results. Each report reads one part:
//     report                 reads                       sorted by              sort used
//     evacuation assignments allocations (10)            shelter, then ID       merge (22)
//     unserved people        waiting queue (11)          queue order (FIFO)     -
//     shelter utilisation    shelters (10, 12)           fullest first          merge (22)
//     resource status        teams (16)                  busy first, then ID    quick (23)
//     incidents              incidents (17) + score (18) open first, top score  quick (23)
//     bottleneck corridors   routes (09) + roads (04)    most overloaded first  merge (22)
//     high-risk zones        incidents + DFS zones (07)  riskiest first         quick (23)
//
// WHAT CHANGES THE REPORTS
//   Everything. Place or cancel a group -> assignments, utilisation and bottlenecks change.
//   Block a road -> routes change, so bottlenecks change; a cut-off area shows in risk zones.
//   Report or dispatch an incident -> incidents, resource status and risk zones change.
//
// WHAT THE REPORTS CHANGE
//   Nothing. They only read, copy the rows and sort the copy.
//
// HOW EVERY REPORT WORKS
//   1. Build one row per record (shelter, team, incident, road ...).
//   2. Sort the rows with OUR sort and a "before" function that gives the order.
//   3. Print them as a table (the print functions are left out of this folder).

// ---- the "before" functions (true when a must be printed before b) --------------------
// These ARE the orders in the table above. Change one, and that report's order changes.
bool utilBefore(const UtilRow& a, const UtilRow& b) {
    if (a.percent != b.percent) return a.percent > b.percent;          // fullest first
    return a.name < b.name;
}
static bool isActive(IncidentStatus s) { return s == WAITING || s == DISPATCHED; }
bool incidentBefore(const IncidentRow& a, const IncidentRow& b) {
    if (isActive(a.status) != isActive(b.status)) return isActive(a.status);   // open incidents first
    if (a.score != b.score) return a.score > b.score;                  // then highest score
    return a.id < b.id;
}
bool corridorBefore(const CorridorRow& a, const CorridorRow& b) {
    if (a.ratio != b.ratio) return a.ratio > b.ratio;                  // most overloaded first
    if (a.load != b.load) return a.load > b.load;
    if (a.from != b.from) return a.from < b.from;
    return a.to < b.to;
}
bool riskBefore(const RiskRow& a, const RiskRow& b) {
    if (a.risk != b.risk) return a.risk > b.risk;                      // riskiest first
    return a.place < b.place;
}

// ---- SHELTER UTILISATION (merge sort) -------------------------------------------------
void buildUtilisation(ReportContext& c, DynArray<UtilRow>& rows) {
    rows.clear();
    for (int i = 0; i < c.shelters.shelterCount(); i++) {
        const ShelterRec& s = c.shelters.shelter(i);
        UtilRow r;
        r.name = c.g.node(s.node).name;
        r.capacity = s.capacity;
        r.occupancy = s.occupancy;
        r.percent = 100.0 * s.occupancy / s.capacity;
        r.unsafe = s.unsafe;
        rows.push(r);
    }
    mergeSort(rows, utilBefore);
}

// ---- INCIDENTS (quick sort), each with its live score (file 18) ----------------------
void buildIncidents(ReportContext& c, DynArray<IncidentRow>& rows) {
    rows.clear();
    for (int i = 0; i < c.incidents.count(); i++) {
        const Incident& in = c.incidents.at(i);
        IncidentRow r;
        r.id = in.id;
        r.name = in.name;
        r.place = c.g.node(in.node).name;
        r.severity = in.severity;
        r.people = in.population;
        r.score = liveScore(in, c.now);
        r.status = in.status;
        if (in.status == DISPATCHED) {
            int tp = c.teams.findTeam(in.team);
            r.team = tp >= 0 ? c.teams.team(tp).name : "?";
        }
        rows.push(r);
    }
    quickSort(rows, incidentBefore);
}

// ---- BOTTLENECK CORRIDORS (merge sort) ------------------------------------------------
// QUESTION IT ANSWERS: which roads will be overloaded by the evacuation?
//   Each placed group walks its route (Dijkstra + stack, file 09). Every road on that
//   route gets the group's people added to its LOAD. Then ratio = load / road capacity:
//   above 1.0 means more people than the road can carry -> a bottleneck, where the staff
//   should send marshals or move a group (file 12) to another shelter.
//   load is a V x V table like the map matrix; each road is counted once (u < v).
//   O(A x route length + V^2).
int buildBottlenecks(ReportContext& c, DynArray<CorridorRow>& rows) {
    rows.clear();
    int n = c.g.size();
    int* load = new int[n * n];
    for (int i = 0; i < n * n; i++) load[i] = 0;
    int skipped = 0;
    for (int i = 0; i < c.shelters.allocCount(); i++) {
        const Allocation& a = c.shelters.alloc(i);
        if (!a.active) continue;
        DynArray<int> route;
        if (!c.g.shortestPath(a.origin, a.shelter, route)) { skipped++; continue; }
        for (int s = 0; s + 1 < route.size(); s++) {
            int u = route[s], v = route[s + 1];
            if (u > v) { int t = u; u = v; v = t; }             // store each corridor once (u < v)
            load[u * n + v] += a.people;
        }
    }
    for (int u = 0; u < n; u++)
        for (int v = u + 1; v < n; v++) {
            if (load[u * n + v] == 0) continue;
            CorridorRow r;
            r.from = c.g.node(u).name;
            r.to = c.g.node(v).name;
            r.load = load[u * n + v];
            r.capacity = c.g.edge(u, v).capacity;
            r.ratio = (double)r.load / r.capacity;              // capacity > 0 is checked by the loader
            r.status = c.g.edge(u, v).status;
            rows.push(r);
        }
    delete[] load;
    mergeSort(rows, corridorBefore);
    return skipped;
}

// ---- HIGH-RISK ZONES (quick sort) -----------------------------------------------------
// QUESTION IT ANSWERS: where is the danger concentrated, and is anyone cut off?
//   risk of a place = the sum of the live scores (file 18) of its open incidents
//   (waiting or dispatched). The DFS zones (file 07) tell which places are cut off:
//   a place whose zone contains no shelter is flagged "CUT OFF from every shelter"
//   (scenario 05), so the staff know a road must be opened there first.
int buildRiskZones(ReportContext& c, DynArray<RiskRow>& rows) {
    rows.clear();
    int n = c.g.size();
    int* comp = new int[n];
    int zones = c.g.findZones(comp);
    bool* zoneHasShelter = new bool[zones];
    for (int z = 0; z < zones; z++) zoneHasShelter[z] = false;
    for (int i = 0; i < n; i++) if (c.g.node(i).type == SHELTER) zoneHasShelter[comp[i]] = true;

    double* risk = new double[n];
    int* count = new int[n];
    for (int i = 0; i < n; i++) { risk[i] = 0; count[i] = 0; }
    for (int i = 0; i < c.incidents.count(); i++) {
        const Incident& in = c.incidents.at(i);
        if (!isActive(in.status)) continue;
        risk[in.node] += liveScore(in, c.now);
        count[in.node]++;
    }
    for (int i = 0; i < n; i++) {
        if (count[i] == 0) continue;
        RiskRow r;
        r.place = c.g.node(i).name;
        r.zone = comp[i] + 1;
        r.incidents = count[i];
        r.risk = risk[i];
        r.cutOff = !zoneHasShelter[comp[i]];
        rows.push(r);
    }
    delete[] comp; delete[] zoneHasShelter; delete[] risk; delete[] count;
    quickSort(rows, riskBefore);
    return zones;
}
