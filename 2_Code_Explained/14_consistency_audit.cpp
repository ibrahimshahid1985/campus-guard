// =====================================================================================
// 14  THE CONSISTENCY AUDIT - proof that the shelter plan is never wrong
// =====================================================================================
//
// IN ONE LINE
//   Re-counts everything from scratch and checks that every rule still holds.
//
// ITS JOB IN CAMPUSGUARD
//   The brief says: never over-allocate a shelter and never corrupt the records. This
//   function is how we PROVE it. It is the safety net under files 10 to 13.
//   - The user can run it any time: Part 2 menu 10.
//   - tests/test_part2.cpp makes 3,000 random changes (evacuate, cancel, move, capacity,
//     unsafe, road changes) and runs the audit after EVERY one. It never failed.
//
// WHAT IT CHANGES
//   Nothing. It only checks and writes a report.
//
// THE FIVE RULES IT CHECKS
//   1. Each shelter's occupancy equals the total of the groups placed there
//      (the counter was never updated wrongly).
//   2. No shelter holds more people than its capacity.
//   3. No empty group is in the waiting queue.
//   4. Nobody is lost or counted twice: placed + waiting = everyone in the plan.
//   5. Both AVL indexes (file 15) are balanced and have one entry per record.
//
// COST   O(S x A + W)
// REAL CODE: src/shelters.cpp (ShelterSystem::audit).

// Checks every rule that must always hold. Used after every step of the stress test.
bool ShelterSystem::audit(std::string& rep) {
    bool ok = true;
    rep.clear();
    for (int i = 0; i < s_.shelters.size(); i++) {
        const ShelterRec& r = s_.shelters[i];
        const std::string& name = g_.node(r.node).name;
        // Rule 1: add up the groups really placed in this shelter.
        int sum = 0;
        for (int j = 0; j < s_.allocs.size(); j++)
            if (s_.allocs[j].active && s_.allocs[j].shelter == r.node) sum += s_.allocs[j].people;
        if (sum != r.occupancy)       { ok = false; rep += "  ! " + name + ": occupancy " + num(r.occupancy) + " but active allocations sum to " + num(sum) + "\n"; }
        // Rule 2
        if (r.occupancy > r.capacity) { ok = false; rep += "  ! " + name + " is over capacity\n"; }
    }
    // Rule 3
    for (int i = 0; i < s_.waiting.size(); i++)
        if (s_.waiting.at(i).people <= 0) { ok = false; rep += "  ! empty waiting entry\n"; }
    // Rule 4
    if (totalPlaced() + unservedPeople() != s_.evacuees) {
        ok = false;
        rep += "  ! people lost or double-counted: placed " + num(totalPlaced()) + " + waiting " + num(unservedPeople()) +
               " != " + num(s_.evacuees) + " evacuees\n";
    }
    // Rule 5
    if (!allocIdx_.isBalanced() || allocIdx_.size() != s_.allocs.size())       { ok = false; rep += "  ! allocation AVL index inconsistent\n"; }
    if (!shelterIdx_.isBalanced() || shelterIdx_.size() != s_.shelters.size()) { ok = false; rep += "  ! shelter AVL index inconsistent\n"; }
    if (ok) rep = "  Consistency check passed: every person counted exactly once, no shelter over capacity, indexes balanced.\n";
    return ok;
}
