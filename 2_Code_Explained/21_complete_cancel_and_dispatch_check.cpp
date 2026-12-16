// =====================================================================================
// 21  REGISTER, REVISE, COMPLETE, CANCEL - and the "no team used twice" check
// =====================================================================================
//
// IN ONE LINE
//   The live changes to incidents, each one keeping the incident list, the team list and
//   the heap in agreement.
//
// ITS JOB IN CAMPUSGUARD
//   Part 3 menu: 3 report an issue (register), 4 revise, 7 mark complete, 8 cancel,
//   11 dispatch check. All incident and team changes go through the Dispatcher, so the
//   three lists can never disagree.
//
// WHAT EACH ONE CHANGES, AND WHAT THAT AFFECTS
//   register  new WAITING incident + heap insert   -> it is ranked and will be dispatched
//   revise    new severity/people + heap update    -> it moves up or down the queue
//   complete  team free again, now AT the incident -> the team can take the next job, and
//                                                     its travel costs start from there
//   cancel    waiting: removed from the heap        -> no team will be sent
//             dispatched: its team is freed         -> the team can take another job
//   All of these update the status line and the reports (25).
//
// THE CHECK (audit)
//   - every busy team points to one DISPATCHED incident that points back to it
//   - every WAITING incident is in the heap, and nothing else is
//   - the heap rule holds
//   If this holds, no team is ever assigned twice. Tests run it after 4,000 random steps.
//
// COST   register O(log n);  revise / cancel O(n + log n);  complete O(log n)
// REAL CODE: src/dispatch.cpp (registerIncident, revise, completeTask, cancel, audit).

// REGISTER (from "Report an issue"): checked by the records (17), then put in the heap (19).
// The message shows its score and where it landed in the queue.
bool Dispatcher::registerIncident(const std::string& name, int node, int severity, int people, int now, std::string& msg) {
    std::string clean = name;
    for (size_t i = 0; i < clean.size(); i++) if (clean[i] == ' ') clean[i] = '_';
    int id = inc_.nextFreeId();
    std::string err;
    if (!inc_.add(id, clean, node, severity, people, now, err)) { msg = "  ! Rejected: " + err + "\n"; return false; }
    const Incident& in = inc_.at(inc_.find(id));
    queue_.insert(itemFor(in));
    msg = "  Registered incident #" + num(id) + " " + clean + " at " + place(node) + ", minute " + num(now) +
          ". Score " + scoreBreakdown(in, now) + ". Queue position " + num(rankOf(id)) + " of " + num(queue_.size()) + ".\n";
    return true;
}

// REVISE: change the record, then move the heap entry in place. Prints old -> new rank.
bool Dispatcher::revise(int id, int severity, int people, int now, std::string& msg) {
    int p = inc_.find(id);
    double before = (p >= 0) ? liveScore(inc_.at(p), now) : 0;
    int rankBefore = rankOf(id);
    std::string err;
    if (!inc_.revise(id, severity, people, err)) { msg = "  ! Rejected: " + err + "\n"; return false; }
    const Incident& in = inc_.at(p);
    queue_.updatePriority(id, priorityKey(in.severity, in.population, in.received));
    msg = "  Incident #" + num(id) + " " + in.name + ": score " + num(before) + " -> " + num(liveScore(in, now)) +
          ", queue position " + num(rankBefore) + " -> " + num(rankOf(id)) + " (updated in place, O(log n)).\n";
    return true;
}

// COMPLETE: the job is done. The team is free and now stands where the incident was.
bool Dispatcher::completeTask(int id, std::string& msg) {
    int p = inc_.find(id);
    if (p < 0) { msg = "  ! No incident with ID " + num(id) + ".\n"; return false; }
    Incident& in = inc_.atMut(p);
    if (in.status != DISPATCHED) {
        msg = "  ! Incident #" + num(id) + " is " + incidentStatusName(in.status) + "; only DISPATCHED incidents can be completed.\n";
        return false;
    }
    TeamRec& t = teams_.teamMut(teams_.findTeam(in.team));
    t.available = true;                                          // can be dispatched again
    t.incident = 0;
    t.node = in.node;                                             // the team is now where the incident was
    in.status = COMPLETED;
    msg = "  Team " + t.name + " completed #" + num(id) + " " + in.name + " and is free again at " + place(t.node) + ".";
    if (!queue_.empty()) msg += " " + num(queue_.size()) + " incident(s) waiting.";
    msg += "\n";
    return true;
}

// CANCEL: a false alarm, for example.
bool Dispatcher::cancel(int id, std::string& msg) {
    int p = inc_.find(id);
    if (p < 0) { msg = "  ! No incident with ID " + num(id) + ".\n"; return false; }
    Incident& in = inc_.atMut(p);
    if (in.status == WAITING) {
        queue_.remove(id);                                       // no team will be sent
        in.status = CANCELLED;
        msg = "  Incident #" + num(id) + " " + in.name + " cancelled and removed from the queue.\n";
        return true;
    }
    if (in.status == DISPATCHED) {
        int tp = teams_.findTeam(in.team);
        TeamRec& t = teams_.teamMut(tp);
        t.available = true;                                      // the team is released
        t.incident = 0;
        in.status = CANCELLED;
        msg = "  Incident #" + num(id) + " " + in.name + " cancelled; team " + t.name + " is free again (at " + place(t.node) + ").\n";
        return true;
    }
    msg = "  ! Incident #" + num(id) + " is already " + incidentStatusName(in.status) + ".\n";
    return false;
}

// THE CHECK: proves teams, incidents and the heap agree.
bool Dispatcher::audit(std::string& rep) const {
    bool ok = true;
    rep.clear();
    // Every team: a free team points nowhere; a busy team's incident points back to it.
    for (int t = 0; t < teams_.count(); t++) {
        const TeamRec& tm = teams_.team(t);
        if (tm.available) {
            if (tm.incident != 0) { ok = false; rep += "  ! free team " + tm.name + " still points to an incident\n"; }
            continue;
        }
        int p = inc_.find(tm.incident);
        if (p < 0 || inc_.at(p).status != DISPATCHED || inc_.at(p).team != tm.id) { ok = false; rep += "  ! busy team " + tm.name + " has no matching dispatched incident\n"; }
    }
    // Every incident: waiting ones are in the heap, others are not; dispatched ones
    // have a busy team pointing back.
    int waiting = 0;
    for (int i = 0; i < inc_.count(); i++) {
        const Incident& in = inc_.at(i);
        if (in.status == WAITING) {
            waiting++;
            if (!queue_.contains(in.id)) { ok = false; rep += "  ! waiting incident #" + num(in.id) + " missing from the queue\n"; }
        } else if (queue_.contains(in.id)) { ok = false; rep += "  ! #" + num(in.id) + " is " + incidentStatusName(in.status) + " but still queued\n"; }
        if (in.status == DISPATCHED) {
            int tp = teams_.findTeam(in.team);
            if (tp < 0 || teams_.team(tp).available || teams_.team(tp).incident != in.id) { ok = false; rep += "  ! dispatched #" + num(in.id) + " has no busy team pointing back\n"; }
        }
    }
    if (waiting != queue_.size()) { ok = false; rep += "  ! queue size does not match waiting incidents\n"; }
    if (!queue_.verify()) { ok = false; rep += "  ! heap property broken\n"; }
    if (ok) rep = "  Dispatch check passed: no team double-assigned, queue holds exactly the waiting incidents.\n";
    return ok;
}
