// =====================================================================================
// 18  THE PRIORITY RULE - deciding which incident is most urgent
// =====================================================================================
//
// IN ONE LINE
//     score = 50 x severity  +  0.5 x people affected  +  2 x minutes waiting
//   The highest score is served first.
//
// ITS JOB IN CAMPUSGUARD
//   It decides the ORDER in which incidents get rescue teams. Change these numbers and
//   the whole dispatch order changes. It is used by:
//     - the heap (file 19), which keeps incidents in this order
//     - dispatch (file 20), which always takes the top one and prints the breakdown
//     - the incident report and the high-risk zones report (file 25)
//
// WHAT IT CHANGES
//   Nothing. These are formulas; they only compare and describe.
//
// WHY THESE NUMBERS (the brief asks us to justify the rule)
//   - Severity counts most: one severity level (50 points) = 100 extra people.
//   - More people affected = more urgent.
//   - Waiting adds 2 points a minute, so NO incident waits forever. A less severe
//     incident overtakes a newer, more severe one after 25 x (severity difference)
//     minutes, because 50 / 2 = 25.
//   - Ties: the earlier report goes first, then the smaller ID.
//
// EXAMPLE (as printed by the program)
//   severity 5, 25 people, waited 22 minutes:   50x5 + 0.5x25 + 2x22min = 306.5
//
// THE TRICK THAT KEEPS THE HEAP SIMPLE
//   minutes waiting = now - received, and "now" is the SAME for every incident.
//   So comparing scores gives the same order as comparing a FIXED key:
//       key = 50 x severity + 0.5 x people - 2 x received
//   The heap stores this key. When the clock moves, the order is still right, so the
//   heap never has to be rebuilt. The live score is only for showing to the user.
//   (tests check on 2,000 random pairs that both give the same order.)
//
// REAL CODE: src/incidents.cpp (priorityKey, liveScore, scoreBreakdown), src/heap.cpp
//            (ranksHigher).   BRIEF: a justified priority rule.

// The fixed key the heap is ordered by.
double priorityKey(int severity, int population, int received) {
    return 50.0 * severity + 0.5 * population - 2.0 * received;
}

// The score shown to the user at the current minute.
double liveScore(const Incident& inc, int now) {
    int waited = now - inc.received;
    if (waited < 0) waited = 0;
    return 50.0 * inc.severity + 0.5 * inc.population + 2.0 * waited;
}

// The score written out in full, so every dispatch shows WHY it was chosen.
std::string scoreBreakdown(const Incident& inc, int now) {
    int waited = now - inc.received;
    if (waited < 0) waited = 0;
    return "50x" + std::to_string(inc.severity) + " + 0.5x" + std::to_string(inc.population) +
           " + 2x" + std::to_string(waited) + "min = " + numText(liveScore(inc, now));
}

// "Should incident a be served before incident b?" The heap asks this for every swap.
bool ranksHigher(const HeapItem& a, const HeapItem& b) {
    if (a.key != b.key) return a.key > b.key;                  // higher priority first
    if (a.received != b.received) return a.received < b.received;   // then earlier report
    return a.id < b.id;                                        // then smaller ID
}
