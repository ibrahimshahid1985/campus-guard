// =====================================================================================
// 16  RESCUE TEAM RECORDS - who the teams are, where they are, are they free
// =====================================================================================
//
// IN ONE LINE
//   The list of rescue teams, with add, move, remove and look-up by ID.
//
// ITS JOB IN CAMPUSGUARD
//   The teams are the LIMITED RESOURCE of Part 3. The dispatcher (file 20) reads this
//   list to find the nearest FREE team for each incident.
//   Part 2 menu 9 lets the staff add, move, remove and list teams.
//
// WHAT IT CHANGES, AND WHAT THAT AFFECTS
//   add a team      -> one more free team: more incidents can be served
//   move a team     -> its travel cost to every incident changes (file 20 picks by cost)
//   remove a team   -> one fewer team: "insufficient rescue resources" comes sooner
//   Other parts change a team too:
//     dispatch (20)  sets available = false and links it to an incident
//     complete (21)  sets available = true and moves it to where the incident was
//   The "teams free" number in the status line and the resource report (25) read it.
//
// PROTECTION
//   A busy team cannot be moved or removed: that would break the link between the team
//   and its incident (and the "no double assignment" check, file 21).
//
// HOW IT IS STORED (the brief's "arrays: insert, update, delete, traverse")
//   teams_  a DynArray (file 01) of TeamRec        insert push, update [i], delete removeAt
//   idx_    an AvlTree (file 15): team ID -> position, so findTeam is O(log n)
//   traverse: the menu and reports loop over team(0) .. team(count() - 1)
//
// COST   findTeam / addTeam O(log n);  removeTeam O(n log n) (positions are re-indexed)
// REAL CODE: src/records.h, src/records.cpp.

// One team. available = false while it works on incident number `incident`.
struct TeamRec { int id = 0; std::string name; int node = 0; bool available = true; int incident = 0; };

// Find a team's position by its ID (AVL look-up); -1 if there is no such team.
//   DynArray<TeamRec> teams_; AvlTree idx_;     // idx_: team ID -> position in teams_
int findTeam(int id) const { int p; return idx_.find(id, p) ? p : -1; }     // O(log n)

// After a removal the positions shift, so the index is rebuilt.
void RecordStore::reindex() { idx_.clear(); for (int i = 0; i < teams_.size(); i++) idx_.insert(teams_[i].id, i); }

// INSERT a team. Every value is checked; a repeated ID is refused.
bool RecordStore::addTeam(int id, const std::string& name, int node, std::string& err) {
    if (id <= 0) { err = "team ID must be positive"; return false; }
    if (name.empty()) { err = "team name is empty"; return false; }
    if (node < 0) { err = "unknown location"; return false; }
    if (findTeam(id) >= 0) { err = "duplicate team ID " + std::to_string(id) + " rejected"; return false; }
    TeamRec t; t.id = id; t.name = name; t.node = node;
    teams_.push(t); idx_.insert(id, teams_.size() - 1);
    return true;
}
// UPDATE: move a free team to another place (changes its travel costs).
bool RecordStore::updateTeamLocation(int id, int node, std::string& err) {
    int p = findTeam(id);
    if (p < 0) { err = "no such team"; return false; }
    if (node < 0) { err = "unknown location"; return false; }
    if (!teams_[p].available) {   // a busy team moves to its incident when the task is completed
        err = "team is busy with incident #" + std::to_string(teams_[p].incident) + "; complete or cancel that task first";
        return false;
    }
    teams_[p].node = node; return true;
}
// DELETE a free team.
bool RecordStore::removeTeam(int id, std::string& err) {
    int p = findTeam(id);
    if (p < 0) { err = "no such team"; return false; }
    if (!teams_[p].available) { err = "team is assigned to an incident; complete or release it first"; return false; }
    teams_.removeAt(p); reindex(); return true;
}
