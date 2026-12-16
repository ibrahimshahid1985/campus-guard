// =====================================================================================
// 12  CHANGING THE SHELTER PLAN WHILE IT RUNS - cancel, move, capacity, unsafe
// =====================================================================================
//
// IN ONE LINE
//   The four ways the staff can change the shelter plan during the emergency, each
//   checked first so the plan can never become wrong.
//
// ITS JOB IN CAMPUSGUARD
//   The brief asks for "dynamic updates": the situation changes and the plan must follow.
//   Part 2 menu: 5 cancel, 6 revise (move), 7 change capacity, 8 mark unsafe / safe.
//
// WHAT EACH ONE CHANGES, AND WHAT THAT AFFECTS NEXT
//   cancel       the group leaves its shelter        -> free places appear
//                                                     -> waiting groups are retried (11)
//   revise       the group moves to another shelter  -> old shelter gets room (retry 11),
//                                                     -> new shelter has less room
//   setCapacity  a shelter can hold more or fewer    -> more room: waiting groups retried
//   setUnsafe    the shelter takes no NEW groups     -> the next groups are sent elsewhere
//                (the people already there stay)        by file 10
//                marked safe again                    -> it is used again; retry (11)
//   Every one of them updates the reports (25) and the status line.
//
// THE SAFETY PATTERN (same in all four)
//   1. Check the request. If it is invalid, or would break a rule (over capacity,
//      unsafe target, no route), refuse it with a reason and change NOTHING.
//   2. Make the change.
//   3. If space was freed, retry the waiting queue.
//   The audit (file 14) proves after every step that no rule was broken.
//
// COST   O(log A) to find the allocation (AVL, file 15) + the waiting-queue retry.
// REAL CODE: src/shelters.cpp (cancel, revise, setCapacity, setUnsafe).

// CANCEL a group (e.g. they found their own way out).
bool ShelterSystem::cancel(int allocId, std::string& msg) {
    msg.clear();
    int p = findAlloc(allocId);                            // AVL lookup by ID
    if (p < 0) { msg = "  ! No allocation with ID " + num(allocId) + ".\n"; return false; }
    Allocation& a = s_.allocs[p];
    if (!a.active) { msg = "  ! Allocation #" + num(allocId) + " is already cancelled.\n"; return false; }

    a.active = false;
    s_.shelters[findShelter(a.shelter)].occupancy -= a.people;   // their places are free again
    s_.evacuees -= a.people;                           // these people leave the plan
    msg = "  Allocation #" + num(allocId) + " cancelled; " + num(a.people) + " place(s) freed at " + g_.node(a.shelter).name + ".\n";
    retryWaiting(msg);                                 // freed space goes to the waiting queue first
    return true;
}

// REVISE: the staff move a group to a shelter of their choice.
// Every rule is checked BEFORE anything moves, so a move can never overfill a shelter.
bool ShelterSystem::revise(int allocId, int newShelter, std::string& msg) {
    msg.clear();
    int p = findAlloc(allocId);
    if (p < 0) { msg = "  ! No allocation with ID " + num(allocId) + ".\n"; return false; }
    Allocation& a = s_.allocs[p];
    if (!a.active) { msg = "  ! Allocation #" + num(allocId) + " is cancelled.\n"; return false; }
    int to = findShelter(newShelter);
    if (to < 0) { msg = "  ! Target is not a shelter.\n"; return false; }
    if (newShelter == a.shelter) { msg = "  ! Allocation is already at that shelter.\n"; return false; }

    ShelterRec& dst = s_.shelters[to];
    const std::string& name = g_.node(newShelter).name;
    int freeSpots = dst.capacity - dst.occupancy;
    if (dst.unsafe) { msg = "  ! Rejected: " + name + " is unsafe.\n"; return false; }
    if (g_.distance(a.origin, newShelter) >= INF) {
        msg = "  ! Rejected: no open route from " + g_.node(a.origin).name + " to " + name + ".\n";
        return false;
    }
    if (freeSpots < a.people) {
        msg = "  ! Rejected: " + name + " has only " + num(freeSpots) + " free place(s), " + num(a.people) +
              " needed (over-allocation prevented).\n";
        return false;
    }

    // All checks passed: move the people.
    s_.shelters[findShelter(a.shelter)].occupancy -= a.people;
    dst.occupancy += a.people;
    msg = "  Allocation #" + num(allocId) + " moved from " + g_.node(a.shelter).name + " to " + name + ".\n";
    a.shelter = newShelter;
    a.reason = "revised manually";
    retryWaiting(msg);                                 // the old shelter now has free space
    return true;
}

// CAPACITY change (e.g. a hall opens more rooms). It cannot go below the people already inside.
bool ShelterSystem::setCapacity(int node, int cap, std::string& msg) {
    msg.clear();
    int p = findShelter(node);
    if (p < 0) { msg = "  ! Not a shelter.\n"; return false; }
    if (cap <= 0 || cap > 1000000) { msg = "  ! Capacity must be between 1 and 1000000.\n"; return false; }
    ShelterRec& r = s_.shelters[p];
    if (cap < r.occupancy) {
        msg = "  ! Rejected: " + g_.node(node).name + " already holds " + num(r.occupancy) +
              " people; cancel or revise allocations first.\n";
        return false;
    }
    msg = "  " + g_.node(node).name + " capacity " + num(r.capacity) + " -> " + num(cap) + ".\n";
    r.capacity = cap;
    retryWaiting(msg);                                 // more room may let waiting groups in
    return true;
}

// UNSAFE / SAFE (e.g. a fire near a shelter). Unsafe closes it to NEW groups only.
bool ShelterSystem::setUnsafe(int node, bool unsafe, std::string& msg) {
    msg.clear();
    int p = findShelter(node);
    if (p < 0) { msg = "  ! Not a shelter.\n"; return false; }
    ShelterRec& r = s_.shelters[p];
    const std::string& name = g_.node(node).name;
    if (r.unsafe == unsafe) { msg = "  ! " + name + " is already marked " + (unsafe ? "unsafe" : "safe") + ".\n"; return false; }

    r.unsafe = unsafe;                                 // file 10 checks this flag for every new group
    if (!unsafe) {
        msg = "  " + name + " is safe again.\n";
        retryWaiting(msg);
        return true;
    }

    // Unsafe only closes the shelter to new groups; people already there stay where they are.
    msg = "  " + name + " marked UNSAFE: new groups will be sent elsewhere";
    if (r.occupancy > 0) msg += " (the " + num(r.occupancy) + " people already there stay)";
    msg += ".\n";
    return true;
}
