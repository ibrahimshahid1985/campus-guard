// =====================================================================================
// 17  INCIDENT RECORDS - what happened, where, how bad, how many people, when
// =====================================================================================
//
// IN ONE LINE
//   The list of incidents (fire, collapse, gas leak ...), each checked before it is
//   accepted.
//
// ITS JOB IN CAMPUSGUARD
//   Incidents are the WORK of Part 3. Each one needs a rescue team. They come from the
//   dataset (I lines) and from Part 3 menu 3 "Report an issue".
//
// WHAT IT CHANGES, AND WHAT THAT AFFECTS
//   add     -> a new WAITING incident: it goes into the priority heap (file 19), the
//              "incidents waiting" number in the status line goes up, and it shows in
//              the incident and high-risk zone reports (file 25)
//   revise  -> new severity / people: its priority score changes, so its place in the
//              heap changes (file 19 updatePriority)
//   Its status is changed by the dispatcher (files 20, 21):
//      WAITING --dispatch--> DISPATCHED --complete--> COMPLETED
//         |                      |
//         +-------cancel---------+-------> CANCELLED
//   Only WAITING incidents are in the heap.
//
// INPUT CHECKS (brief: reject invalid input and say why)
//   ID > 0, a name, a known place, severity 1 to 5, people 1 to 100,000, minute >= 0,
//   and no repeated ID (caught by the AVL index, file 15).
//
// HOW IT IS STORED
//   A DynArray of Incident (file 01) + an AvlTree incident ID -> position (file 15).
//
// COST   add / find / revise O(log n)
// REAL CODE: src/incidents.h, src/incidents.cpp.   BRIEF: incidents with severity,
//            number of people and time received.

enum IncidentStatus { WAITING, DISPATCHED, COMPLETED, CANCELLED };
const int MAX_PEOPLE = 100000;   // most people one incident can affect (the same limit as one evacuation group)

struct Incident {
    int id = 0;
    std::string name;
    int node = 0;              // graph index of the location
    int severity = 1;          // 1 (minor) .. 5 (critical)
    int population = 0;        // affected people
    int received = 0;          // minute the report arrived
    IncidentStatus status = WAITING;
    int team = 0;              // assigned team ID, 0 = none (used from Stage 2)
};

// Add one incident. Any bad value: refused with the reason, nothing added.
bool IncidentStore::add(int id, const std::string& name, int node, int severity, int population,
                        int received, std::string& err) {
    if (id <= 0)                        { err = "incident ID must be positive"; return false; }
    if (name.empty())                   { err = "incident name is empty"; return false; }
    if (node < 0)                       { err = "unknown location"; return false; }
    if (severity < 1 || severity > 5)   { err = "severity must be 1 to 5 (got " + std::to_string(severity) + ")"; return false; }
    if (population <= 0 || population > MAX_PEOPLE) { err = "affected people must be 1 to " + std::to_string(MAX_PEOPLE) + " (got " + std::to_string(population) + ")"; return false; }
    if (received < 0)                   { err = "minute received cannot be negative"; return false; }
    if (find(id) >= 0)                 { err = "duplicate incident ID " + std::to_string(id) + " rejected"; return false; }

    Incident inc;
    inc.id = id; inc.name = name; inc.node = node;
    inc.severity = severity; inc.population = population; inc.received = received;
    items_.push(inc);
    int pos = items_.size() - 1;
    index_.insert(id, pos);
    return true;
}

// Revise a WAITING incident (e.g. more people trapped than first thought).
// The dispatcher then moves it to its new place in the heap (file 21).
bool IncidentStore::revise(int id, int severity, int population, std::string& err) {
    int p = find(id);
    if (p < 0)                          { err = "no incident with ID " + std::to_string(id); return false; }
    if (items_[p].status != WAITING)    { err = "incident " + std::to_string(id) + " is " + incidentStatusName(items_[p].status) + ", only WAITING incidents can be revised"; return false; }
    if (severity < 1 || severity > 5)   { err = "severity must be 1 to 5"; return false; }
    if (population <= 0 || population > MAX_PEOPLE) { err = "affected people must be 1 to " + std::to_string(MAX_PEOPLE); return false; }
    items_[p].severity = severity;
    items_[p].population = population;
    return true;
}

// Find an incident's position by its ID (AVL look-up); -1 if there is none.
int IncidentStore::find(int id) const {
    int pos;
    if (index_.find(id, pos)) return pos;
    return -1;
}
