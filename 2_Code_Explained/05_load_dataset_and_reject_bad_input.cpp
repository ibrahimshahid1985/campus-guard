// =====================================================================================
// 05  LOADING THE CAMPUS FROM A FILE - and refusing bad files
// =====================================================================================
//
// IN ONE LINE
//   Reads data/campus_small.txt into the map (file 04), refusing any bad line with
//   its line number and the reason.
//
// ITS JOB IN CAMPUSGUARD
//   It is the START of everything: no map, no routes, no shelters, no teams.
//   It runs when the program opens, and again for main menu 5 (Load another dataset).
//
// WHAT IT CHANGES
//   On success it REPLACES the whole map: places, roads, statuses. After that the
//   program also rebuilds the shelters (10), the teams (16) and the incidents (17)
//   from the same file. On failure it changes NOTHING (see "all or nothing" below).
//
// WHY IT MATTERS FOR THE BRIEF ("reject invalid input, never crash")
//   A bad file is the easiest way to crash a program. Every value is checked:
//     wrong record type, missing number, ID <= 0, duplicate ID or name, road to an
//     unknown place, road from a place to itself, duplicate road, length <= 0,
//     capacity on a non-shelter, a shelter with no capacity, unknown status ...
//   tests/test_part1.cpp feeds it 19 kinds of bad file and checks each message.
//
// ALL OR NOTHING
//   Everything is read into LOCAL variables first. Only when the whole file is fine is
//   the old map replaced. So loading a broken file in the middle of an emergency
//   cannot wreck the plan that is running (scenario 06 does exactly this).
//
// THE FILE FORMAT
//   N id name type(B|G|S) x y shelterCapacity       a place (B building, G gate, S shelter)
//   E idA idB distance corridorCapacity status      a road
//   T ... / I ...                                   teams and incidents (read by 16, 17)
//   # ...                                           a comment
//
// COST   O(L + V^2): one pass over the L lines, plus building the V x V matrix.
// REAL CODE: src/graph.cpp (parseNode, parseEdge, Graph::load).

// Reads one place line. Returns false, with the reason in `problem`, if it is bad.
static bool parseNode(std::istringstream& s, Node& nd, std::string& problem) {
    std::string type;
    // ">>" fails if a value is missing or is not a number.
    if (!(s >> nd.id >> nd.name >> type >> nd.x >> nd.y >> nd.capacity)) {
        problem = "malformed location (expected: N id name B|G|S x y capacity)";
        return false;
    }
    if (type == "B")      nd.type = BUILDING;
    else if (type == "G") nd.type = GATE;
    else if (type == "S") nd.type = SHELTER;
    else { problem = "unknown location type '" + type + "' (use B, G or S)"; return false; }

    // Numbers that make no sense for the program are refused too.
    if (nd.id <= 0)                              { problem = "location ID must be positive"; return false; }
    if (nd.capacity < 0)                         { problem = "negative capacity"; return false; }
    if (nd.type == SHELTER && nd.capacity == 0)  { problem = "shelter needs capacity > 0"; return false; }
    if (nd.type != SHELTER && nd.capacity != 0)  { problem = "only shelters can have a capacity (use 0)"; return false; }
    return true;
}

// Reads one road line.
static bool parseEdge(std::istringstream& s, int& idA, int& idB, Edge& ed, std::string& problem) {
    std::string status;
    if (!(s >> idA >> idB >> ed.dist >> ed.capacity >> status)) {
        problem = "malformed corridor (expected: E idA idB distance capacity status)";
        return false;
    }
    if (ed.dist <= 0)                    { problem = "distance must be positive"; return false; }
    if (ed.capacity <= 0)                { problem = "corridor capacity must be positive"; return false; }
    if (!parseStatus(status, ed.status)) { problem = "invalid status '" + status + "'"; return false; }
    ed.exists = true;
    return true;
}

// Loads a dataset. Everything is read into local variables first, and the graph is only
// replaced at the very end. So a rejected file leaves the current campus exactly as it was.
bool Graph::load(const std::string& path, std::string& err) {
    std::ifstream in(path.c_str());
    if (!in) { err = "cannot open file '" + path + "'"; return false; }
    DynArray<std::string> lines;
    std::string ln;
    while (std::getline(in, ln)) lines.push(ln);
    // Notepad can save a 3-byte "byte order mark" at the start of the file: ignore it.
    if (!lines.empty() && lines[0].compare(0, 3, "\xEF\xBB\xBF") == 0) lines[0].erase(0, 3);

    // ---- pass 1: the places. They come first because road lines refer to them by ID.
    DynArray<Node> nodes;
    for (int i = 0; i < lines.size(); i++) {
        std::istringstream s(lines[i]);
        std::string tag, problem;
        s >> tag;
        if (tag.empty() || tag[0] == '#') continue;    // blank line or comment
        if (tag != "N" && tag != "E" && tag != "T" && tag != "I")
            return lineError(err, i + 1, "unknown record type '" + tag + "'");
        if (tag != "N") continue;

        Node nd;
        if (!parseNode(s, nd, problem)) return lineError(err, i + 1, problem);
        // Two places with the same ID or name would make "which place?" ambiguous.
        if (nodes.size() > 0 && findId(&nodes[0], nodes.size(), nd.id) >= 0) return lineError(err, i + 1, "duplicate ID " + std::to_string(nd.id) + " rejected");
        for (int j = 0; j < nodes.size(); j++)
            if (lower(nodes[j].name) == lower(nd.name))
                return lineError(err, i + 1, "duplicate name '" + nd.name + "' rejected");
        nodes.push(nd);
    }
    if (nodes.empty()) { err = "file has no locations (N lines)"; return false; }

    // ---- pass 2: the roads, into a NEW matrix (the old one is still in use).
    int n = nodes.size();
    Edge* m = new Edge[n * n];
    for (int i = 0; i < lines.size(); i++) {
        std::istringstream s(lines[i]);
        std::string tag, problem;
        s >> tag;
        if (tag != "E") continue;

        int idA = 0, idB = 0, a = -1, b = -1;
        Edge ed;
        bool ok = parseEdge(s, idA, idB, ed, problem);
        if (ok) { a = findId(&nodes[0], n, idA); b = findId(&nodes[0], n, idB); }
        if (ok && (a < 0 || b < 0))                       { ok = false; problem = "corridor refers to unknown location ID"; }
        if (ok && a == b)                                 { ok = false; problem = "self-loop not allowed"; }
        if (ok && m[a * n + b].exists)                    { ok = false; problem = "duplicate corridor"; }
        // A bad road: throw away the new matrix and stop. The program keeps the old map.
        if (!ok) { delete[] m; return lineError(err, i + 1, problem); }
        m[a * n + b] = ed;                             // undirected: store both directions
        m[b * n + a] = ed;
    }

    // ---- the whole file was fine: only NOW is the old map replaced.
    delete[] nodes_;
    delete[] m_;
    n_ = n;
    nodes_ = new Node[n];
    for (int i = 0; i < n; i++) nodes_[i] = nodes[i];
    m_ = m;
    return true;
}
