// =====================================================================================
// 11  EVACUATE A GROUP - and the waiting queue for people with no shelter yet
// =====================================================================================
//
// IN ONE LINE
//   Checks an evacuation request, places the group (file 10), and if no shelter can take
//   it, puts it in a first-come, first-served waiting queue.
//
// ITS JOB IN CAMPUSGUARD
//   This is what runs when the user chooses Part 2 -> 1 "Evacuate people".
//   It makes sure NOBODY IS DROPPED: a group is either placed or waiting, never lost.
//
// WHAT IT CHANGES
//   evacuate():
//     - adds the group to the total number of evacuees (checked by the audit, file 14)
//     - either creates an allocation (file 10) or adds the group to the waiting queue
//       -> the "waiting for space" number in the status line goes up
//       -> the group appears in the "Unserved people" report (file 25)
//   retryWaiting():
//     - moves waiting groups into shelters when room has appeared
//
// WHAT TRIGGERS A RETRY (who calls retryWaiting)
//   Every change that could free space or open a way:
//     cancel a group, move a group, raise a capacity, mark a shelter safe again (file 12),
//     open a road (file 13).
//   So the waiting queue empties by itself as the situation improves.
//
// WHY A QUEUE (first in, first out)
//   The group that has waited longest is tried first. That is fair. A smaller group
//   behind a big one can still be placed if it fits, so free space is not wasted.
//
// COST   evacuate O(V^2 + S^2);  retryWaiting O(W x (V^2 + S^2)) for W waiting groups.
// REAL CODE: src/shelters.cpp (queueWaiting, evacuate, retryWaiting).

// Adds a group to the back of the line, with its ticket number.
void ShelterSystem::queueWaiting(int origin, int people) {
    WaitEntry w;
    w.origin = origin;
    w.people = people;
    w.seq = s_.nextWaitSeq++;
    s_.waiting.enqueue(w);
}

bool ShelterSystem::evacuate(int origin, int people, std::string& msg) {
    msg.clear();
    // Bad requests are refused with a reason and change nothing.
    if (origin < 0 || origin >= g_.size()) { msg = "  ! Unknown location.\n"; return false; }
    if (g_.node(origin).type == SHELTER)   { msg = "  ! Evacuees must start at a building or gate, not a shelter.\n"; return false; }
    if (people <= 0 || people > 100000)    { msg = "  ! Number of people must be between 1 and 100000.\n"; return false; }

    s_.evacuees += people;                 // these people are now in the plan
    std::string why;
    if (!place(origin, people, msg, why)) {
        // No shelter can take the whole group now: it waits, and the message lists
        // every shelter with the reason it could not be used.
        queueWaiting(origin, people);
        msg += "  " + num(people) + " evacuee(s) from " + g_.node(origin).name +
               " placed in the waiting queue. No feasible allocation now: " +
               (why.empty() ? "no shelters exist" : why) + ".\n";
    }
    return true;
}

// Gives every waiting group one more try, in the order they arrived.
void ShelterSystem::retryWaiting(std::string& msg) {
    int k = s_.waiting.size();             // how many are waiting right now
    for (int i = 0; i < k; i++) {
        WaitEntry e = s_.waiting.dequeue();    // the longest-waiting group
        std::string placed, why;
        if (place(e.origin, e.people, placed, why))
            msg += "  Waiting group from " + g_.node(e.origin).name + " (queued #" + num(e.seq) + "):\n" + placed;
        else
            s_.waiting.enqueue(e);             // still no room: back in line, order kept
    }
}
