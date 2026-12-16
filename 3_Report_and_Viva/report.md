# CampusGuard: Campus Emergency Evacuation & Rescue Resource Planner

**CS221 Data Structures & Algorithms, Term Project (Complex Engineering Problem)**

| | |
|---|---|
| Team members | [Name 1, Reg. No.] · [Name 2, Reg. No.] · [Name 3, Reg. No.] |
| Submission | 20 December 2026 |
| Language | C++17, no external libraries; every data structure and algorithm written by the team |
| Source | `src/` (program), `tests/` (tests and scenarios), `bench/` (benchmarks), `tools/` (dataset generator), `data/` (datasets) |

---

## 1. Problem definition

A large campus may need to be evacuated during an emergency such as a fire, a gas leak, a structural hazard or severe
weather. During the evacuation some corridors may be blocked or dangerous, shelters have limited space, and there are
only a few rescue teams. CampusGuard is a console decision-support simulator that:

1. **models the campus** (the real GIKI campus in Topi, section 8.3) as a weighted graph of buildings, gates and shelters joined by corridors. Each corridor has
   a distance, a capacity and a status (OPEN, CONGESTED, BLOCKED or HAZARDOUS);
2. **analyses routes**: it finds the shelters reachable from a building, the parts of the campus that are cut off, and
   the cheapest safe route with its cost. Routes are recomputed whenever a corridor changes;
3. **allocates evacuees to shelters** without ever exceeding capacity. If the nearest shelter is full, unsafe or
   unreachable, or has too little space for the whole group, it picks the next one and explains why;
4. **prioritises incidents** (severity, people affected, time received) with a binary-heap priority queue, using a
   documented priority rule;
5. **assigns a limited set of rescue teams** to incidents by urgency and travel cost, and never assigns a team twice;
6. **accepts live changes**: blocking or opening corridors, changing capacity, marking shelters unsafe, registering,
   revising, dispatching, completing and cancelling work. Records are never corrupted;
7. **reports** evacuation assignments, unserved people, shelter utilisation, resource status, bottleneck corridors
   and high-risk zones, sorted by our own merge sort and quick sort.

The competing goals are speed (short routes), safety (avoiding hazards), capacity (never overfilling) and urgency
(severe incidents first). The program states its rule for each choice and prints the reason for every decision.

## 2. Assumptions

| # | Assumption | Why |
|---|---|---|
| A1 | Corridors are two-way and have one status for both directions. | Campus paths are walked both ways. It keeps the matrix symmetric. |
| A2 | Travel cost: OPEN = distance; CONGESTED = 2 x distance; BLOCKED and HAZARDOUS cannot be used. | Congestion slows people but does not stop them. A hazardous corridor must never be chosen, so it is treated like a blocked one. |
| A3 | Corridor capacity limits how many people should use it. It is reported as a bottleneck, but it does not stop an allocation. | People are not refused evacuation because a corridor is busy. The planner instead shows where crowding will happen (Bottleneck report). |
| A4 | Evacuees start at a building or a gate, never at a shelter. A group is never split: it goes whole to one shelter or waits. | Shelters are destinations. Keeping a group together is simpler to explain and to carry out on the ground; the waiting queue catches groups that do not fit yet. |
| A5 | People who cannot be placed (no space, or no route) wait in a first-come, first-served queue and are retried after every change. | It is fair and simple. Nobody is silently dropped. |
| A6 | Time is simulated in whole minutes by a program clock. Incidents carry the minute they were reported. | Repeatable demonstrations and tests. |
| A7 | A rescue team travels along the cheapest route (Dijkstra distance). When it finishes a task it is free at the incident's location. | The location of a team affects its next job. |
| A8 | Campus size is at most a few hundred locations (our largest dataset has 100). | The adjacency matrix uses O(V^2) memory and Dijkstra takes O(V^2) time. Both are fine at this size (section 9). |
| A9 | Location names are unique and contain no spaces. IDs are positive integers. | Simple, unambiguous input files and lookups. |

## 3. System architecture

The program is split into small modules, one per data structure or feature. Each part of the brief is handled by one
group of files, and the menus only call these modules. They never change data directly.

```mermaid
flowchart TB
    subgraph UI[Console interface]
        MAIN["main.cpp<br/>main menu, status line, Part 1 menu"]
        UI2["ui2.cpp<br/>Part 2 menu"]
        UI3["ui3.cpp<br/>Part 3 menu, reports menu"]
    end
    subgraph P1[Part 1: campus network]
        GRAPH["graph.cpp<br/>adjacency matrix, loader, BFS, DFS,<br/>Dijkstra, route reconstruction"]
    end
    subgraph P2[Part 2: shelters and changes]
        SH["shelters.cpp<br/>allocation, waiting queue,<br/>corridor changes, audit"]
        REC["records.cpp<br/>rescue-team records"]
    end
    subgraph P3[Part 3: incidents, teams, reports]
        INC["incidents.cpp<br/>incident records, priority rule"]
        HEAP["heap.cpp<br/>binary max-heap"]
        DISP["dispatch.cpp<br/>dispatcher (most urgent first, nearest team)"]
        SORT["sorting.h<br/>merge sort, quick sort, binary search"]
        REP["reports.cpp<br/>seven reports"]
    end
    subgraph DS[Shared containers]
        CONT["ds.h: DynArray, Stack, Queue"]
        AVL["avl.cpp: AvlTree"]
    end
    MAIN --> GRAPH
    MAIN --> UI2
    MAIN --> UI3
    UI2 --> SH
    UI2 --> REC
    UI3 --> DISP
    UI3 --> REP
    SH --> GRAPH
    DISP --> HEAP
    DISP --> INC
    DISP --> REC
    DISP --> GRAPH
    REP --> SORT
    REP --> SH
    REP --> DISP
```

**Data flow.** `loadFile` reads one dataset file into the graph (`N` and `E` lines), the team records (`T` lines)
and the incident store (`I` lines). Loading is all-or-nothing: if any line is invalid, the previous campus is kept.

- Every shelter change goes through `ShelterSystem`, and every corridor change through `changeCorridor`, which
  applies it, reports the allocations whose route changed and retries the waiting queue.
- Every incident or team change goes through `Dispatcher`. It keeps the heap, the incident records and the team
  records consistent.
- The reports read all of this state and never modify it.

### Data-structure diagram

```mermaid
flowchart LR
    subgraph Graph
        M["Edge matrix V x V<br/>(dist, capacity, status)"]
        N["Node array<br/>(id, name, type, x, y, capacity)"]
    end
    subgraph Shelters[ShelterState]
        SR["DynArray of ShelterRec<br/>(capacity, occupancy, unsafe)"]
        AL["DynArray of Allocation<br/>(origin, shelter, people, reason)"]
        WQ["Queue of WaitEntry<br/>(FIFO waiting people)"]
    end
    AVA["AvlTree<br/>allocation ID -> position"]
    AVS["AvlTree<br/>shelter ID -> position"]
    subgraph Incidents
        IA["DynArray of Incident"]
        IAV["AvlTree<br/>incident ID -> position"]
        HP["Max-heap array of HeapItem"]
    end
    subgraph Teams
        TA["DynArray of TeamRec"]
        TAV["AvlTree<br/>team ID -> position"]
    end
    AL --- AVA
    SR --- AVS
    IA --- IAV
    TA --- TAV
    N --- M
```

## 4. Data structures and why we chose them

None of the C++ standard containers or algorithms are used. `ds.h`, `avl.cpp`, `heap.cpp` and `sorting.h`
are our own.

| Data structure | Where it is used | Why this one (and not an alternative) |
|---|---|---|
| **Adjacency matrix** (V x V array of `Edge`) | Campus network | Corridor lookup and status change are O(1), which suits a campus where statuses change often. Memory is O(V^2): 100 locations x 24-byte `Edge` is about 240 KB, which is small. An adjacency list would save memory on sparse graphs, but would make "is there a corridor between a and b, and what is its status" O(degree). The brief also asks for a matrix. |
| **Dynamic array** `DynArray<T>` (doubling) | Nodes, shelters, allocations, incidents, teams, report rows | O(1) index access, amortised O(1) append, cache-friendly scanning. Deletion is O(n), but it is rare (removing a team). |
| **Queue** (circular array, FIFO) | BFS frontier; shelter waiting queue | BFS needs FIFO order to find fewest-hop distances. The waiting queue is first-come, first-served, which is fair (A5). A circular array makes both ends O(1): add at the back, remove at the front, with the positions wrapping round, so nothing is shifted. |
| **Stack** (LIFO) | Route reconstruction | Following `prev[]` from the target gives the route backwards; pushing and then popping reverses it. |
| **AVL tree** (ID -> position) | Teams, allocations, shelters, incidents | Guaranteed O(log n) search, insert and delete, even when IDs arrive in sorted order. A plain BST would turn into a list in that case. In-order traversal lists records in ID order. The same lookup rejects a repeated team or incident ID. (A location ID is found by a linear O(V) scan of the 41 or 100 locations; it is only done when a file is loaded or a user types an ID.) |
| **Binary max-heap** | Incident priority queue | O(log n) insert and extract-max; in-place priority update after an O(n) search for the incident; O(1) peek; O(n) rebuild. A sorted array would need O(n) inserts. An AVL tree would also give O(log n), but a heap is simpler and stored in a flat array. |

## 5. Algorithms, pseudocode and complexity

V = locations, E = corridors, S = shelters, A = allocations, n = items in a structure, k = incidents planned,
m = free teams.

### 5.1 Breadth-first search (reachable shelters): `Graph::bfs`

```
BFS(src):
    hops[all] = -1; hops[src] = 0; queue.enqueue(src)
    while queue not empty:
        u = queue.dequeue()
        for v = 0 .. V-1:                       # scan row u of the matrix
            if edgeCost(u, v) < INF and hops[v] = -1:
                hops[v] = hops[u] + 1; queue.enqueue(v)
```
**Time** O(V^2) with a matrix (each dequeued vertex scans a full row). **Space** O(V). Blocked and hazardous
corridors are skipped, so `reachableShelters` lists exactly the shelters that can be reached safely.

### 5.2 Recursive depth-first search (disconnected zones): `Graph::findZones`

```
findZones():
    comp[all] = -1; zones = 0
    for each u with comp[u] = -1:  visit(u, zones); zones = zones + 1
visit(u, id):                                   # recursive
    comp[u] = id
    for v = 0 .. V-1:
        if edgeCost(u, v) < INF and comp[v] = -1: visit(v, id)
```
**Time** O(V^2). **Space** O(V), plus a recursion depth of up to V (100 frames on our largest map, which is safe). A zone with
no shelter is printed as "NO SHELTER - cut off".

### 5.3 Dijkstra's shortest path: `Graph::dijkstraCore`

```
Dijkstra(s, t):
    dist[all] = INF; dist[s] = 0; done[all] = false
    repeat:
        u = the not-done vertex with the smallest dist    # linear scan, O(V)
        if none or dist[u] = INF: stop
        done[u] = true; expanded++
        if u = t: stop                                    # early exit
        for v = 0 .. V-1:
            if edgeCost(u, v) < INF and dist[u] + edgeCost(u, v) < dist[v]:
                dist[v] = dist[u] + edgeCost(u, v); prev[v] = u
```
**Time** O(V^2). **Space** O(V). With a matrix, the neighbours of each vertex take O(V) to scan anyway, so a
binary-heap Dijkstra (O((V + E) log V)) would not be asymptotically faster here. The linear scan is simpler and has
no heap overhead. Our heap is used for incidents instead (section 5.9).

### 5.4 Route reconstruction with a stack: `Graph::buildPath`

```
buildPath(prev, s, t):
    v = t
    while v != s: stack.push(v); v = prev[v]
    stack.push(s)
    while stack not empty: path.append(stack.pop())     # LIFO reverses the order
```
**Time and space** O(length of the route) ≤ O(V).

### 5.5 Connectivity from the DFS zones: `Graph::zoneCount`

Whether two places are connected, and how many separate zones the campus has, both come from the recursive DFS of
section 5.2: two places are connected exactly when the DFS gives them the same zone number. Nothing extra is stored,
so a blocked corridor needs no rebuilding; the next question simply runs the DFS again in O(V^2). We first used a
Union-Find structure here, but it answered the same question a second way and cannot split zones when a corridor
closes, so it was removed to keep one connectivity method.

### 5.6 Route costs between two places: Dijkstra on demand

Shelter choice, team travel cost and the bottleneck report all ask "how far is X from Y, and by which route?". Each
question runs Dijkstra (section 5.3). Shelter allocation runs it **once** from the group's building, which gives the
distance to every shelter in O(V^2); the dispatcher runs it from the incident, and roads are two-way, so the same
run gives every team's travel cost. An all-pairs table (Floyd-Warshall, O(V^3)) was used earlier and removed: it
was a second shortest-path algorithm to explain, and at campus size Dijkstra on demand is fast enough (section 9).

### 5.7 Shelter allocation with fallback: `ShelterSystem::place`

```
place(origin, people):
    dist = Dijkstra from origin (all places)                         # O(V^2)
    order = shelters sorted by dist                                  # insertion sort, O(S^2)
    why = ""
    for each shelter sh in order:
        if unreachable:    why += "sh unreachable";         continue
        if sh.unsafe:      why += "sh unsafe";              continue
        free = sh.capacity - sh.occupancy
        if free = 0:       why += "sh full";                continue
        if free < people:  why += "sh has only free free";  continue   # the group is never split
        record allocation (origin, sh, people, reason = why or "nearest feasible shelter")
        print route and cost; return placed
    enqueue (origin, people) in the waiting queue and print why
```
**Time** O(V^2 + S^2). Every allocation carries its reason, e.g.
*"Central_Mess has only 20 free, Main_Ground unsafe, rerouted to Sports_Complex"*. Because the whole group must fit,
capacity can never be exceeded. Marking a shelter unsafe only closes it to new groups; the people already there stay
(moving them is a decision for the staff on the ground, made with revise). After any change that frees space or opens
a corridor, the waiting queue is retried in FIFO order; a smaller group behind a big one may be placed first, so free
space is not wasted.

### 5.8 Live corridor changes: `changeCorridor`

```
changeCorridor(a, b, status):
    reject if there is no corridor a-b, or it already has this status
    before = route cost of every active allocation       # one Dijkstra each
    set the status of (a,b) and (b,a)                    # O(1) in the matrix
    report each allocation whose route cost changed or that is now cut off
    retry the waiting queue in FIFO order
```
**Time** O(A x V^2). There is no undo: to go back, the user sets the old status again (for example opens the
corridor) or reloads the dataset. The 3,000-operation stress test runs a consistency audit after every step, and it
never failed.

### 5.9 Binary heap priority queue: `IncidentHeap`

Array layout: the children of i are 2i+1 and 2i+2, and the parent is (i-1)/2.

```
insert(x):      a.append(x); siftUp(last)                                  # O(log n)
extractMax():   top = a[0]; move last to 0; siftDown(0)                    # O(log n)
updatePriority(id, key):                                     # O(n + log n), in place
                i = indexOf(id); a[i].key = key; siftUp(i) or siftDown(i)
remove(id):     like extractMax but at index indexOf(id)                   # O(n + log n)
indexOf(id):    look at every slot until a[i].id == id                     # O(n) linear search
rebuild(items): copy; for i = n/2-1 down to 0: siftDown(i)       # O(n), bottom-up
siftUp(i):   while i > 0 and a[i] ranks higher than parent: swap; i = parent
siftDown(i): while a child ranks higher: swap with the higher-ranking child
```
**Space** O(n). `insert` does not look for a duplicate ID (that would be an O(n) search): `IncidentStore` already
rejects a repeated ID with its AVL index, and only a new WAITING incident is inserted. Finding an incident by ID is a
plain linear search. The campus has a few dozen incidents, so this
costs well under a microsecond (section 9) and keeps the heap a textbook heap. A hash table from incident ID to heap
index would make the search O(1), but it must be updated on every swap; we left it out to keep the heap simple
(section 10). `verify()` checks the heap property. The tests call it after each of 6,000 random operations.

### 5.10 Rescue-team assignment: `dispatchNext` (`dispatch.cpp`)

```
dispatchNext():
    if no team is free: "Insufficient rescue resources", the top incident stays WAITING
    skipped = empty list
    while the heap is not empty:
        x = heap.extractMax()                                       # most urgent first
        dist = dijkstra(from x's location)                          # roads are two-way
        t = the free team with the smallest dist (ties: lower position)
        if t exists: send t to x; stop
        else: "No feasible route ...", skipped.add(x)
    put every skipped incident back on the heap (they stay WAITING)
dispatchAll():  repeat dispatchNext() until it fails
```
**Time** one extractMax O(log n) and one Dijkstra O(V^2) plus a scan of the m teams, for each incident looked at.
Usually the top incident is reachable, so that is one of each. **Space** O(V) for Dijkstra's arrays. The message prints
the score breakdown, the team chosen and the next nearest team, so the operator sees why.

Doing `dispatchAll` gives the **greedy plan**: the most urgent incident gets its nearest free team, then the next
most urgent gets the nearest team left, and so on. Urgency always comes first, even if that leaves a farther team for
the next incident. A total-cost optimiser (backtracking or the Hungarian algorithm) could lower the summed travel cost,
but it would sometimes give the most urgent incident a slower team, and it is much more complex; we chose the rule
that is easy to explain and to check. Before every dispatch in a 4,000-step random test, a brute-force version works
out which incident and which team the rule picks, and the test checks the dispatcher chose exactly those.

An incident that no free team can reach (its roads are blocked or hazardous) is skipped with *"No feasible route..."*
and stays WAITING at the top, so free teams are not left idle behind it. If no team is free, it prints *"Insufficient
rescue resources: all N teams are busy..."*. A team is marked busy and the incident records that team's ID.
`completeTask` frees the team at the incident's location. `audit()` checks that every busy team points to exactly one
DISPATCHED incident that points back. This invariant means no team can be double-assigned.

### 5.11 Merge sort, quick sort and binary search (`sorting.h`)

```
mergeSort(a, lo, hi):            if hi - lo < 1: return
    mid = (lo + hi) / 2; mergeSort(a, lo, mid); mergeSort(a, mid+1, hi)
    merge the two sorted halves through a temporary array
    (take from the left on ties -> stable)

quickSort(a, lo, hi):
    while hi - lo >= 1:
        pivot = median of a[lo], a[mid], a[hi]           # avoids O(n^2) on sorted input
        Hoare partition around pivot -> [lo..j] and [j+1..hi]
        recurse on the smaller part, loop on the larger   # recursion depth O(log n)

binarySearch(a, key):  lo = 0, hi = n-1
    while lo <= hi: mid = (lo+hi)/2; compare a[mid] with key
        return mid when equal; otherwise move lo or hi
```

| | Best | Average | Worst | Extra space | Stable |
|---|---|---|---|---|---|
| Merge sort | O(n log n) | O(n log n) | O(n log n) | O(n) | yes |
| Quick sort (median of 3) | O(n log n) | O(n log n) | O(n^2) (rare) | O(log n) stack | no |
| Binary search | O(1) | O(log n) | O(log n) | O(1) | — |

Both sorts take a comparison function, so the same code sorts every kind of report row.

### 5.12 Reports (`reports.cpp`)

| Report | Built from | Sorted by | Algorithm |
|---|---|---|---|
| Evacuation assignments | active allocations | shelter, then allocation ID | merge sort |
| Unserved people | waiting queue | arrival order (FIFO) | none needed |
| Shelter utilisation | shelters | % full, descending | merge sort |
| Rescue resource status | teams | busy first, then ID | quick sort |
| Incident report | all incidents | open first, then live score descending, then ID | quick sort |
| Bottleneck corridors | for every active allocation, add its people to every corridor on its route | load / corridor capacity, descending | merge sort |
| High-risk zones | zones from DFS; risk of a location = sum of live scores of its waiting and dispatched incidents | risk, descending; locations with no shelter in their zone flagged "CUT OFF" | quick sort |
| Find incident by ID | incidents sorted by ID | — | merge sort + binary search |
| Find shelter by name | shelters sorted by lower-case name | — | quick sort + binary search |

The bottleneck report costs O(A·V + C log C) for C corridors that carry load. Every other report costs O(n log n)
for n rows.

### 5.13 Summary of complexities

| Operation | Time | Space |
|---|---|---|
| Load dataset | O(V^2 + lines) | O(V^2) |
| BFS / recursive DFS | O(V^2) | O(V) |
| Dijkstra (one pair) | O(V^2) | O(V) |
| Route reconstruction (stack) | O(route length) | O(V) |
| Connected? / number of zones (DFS) | O(V^2) | O(V) |
| Shelter allocation | O(V^2 + S^2) | O(V) |
| Corridor change + re-plan | O(A x V^2) | O(V) |
| AVL search / insert / delete | O(log n) | O(n) |
| Heap insert / extractMax | O(log n) | O(n) |
| Heap update / remove (linear search, then sift) | O(n + log n) | O(n) |
| Heap rebuild (heapify) | O(n) | O(n) |
| Dispatch one task | O(log n + V^2 + m) | O(V) |
| Merge sort; quick sort | O(n log n); O(n log n) average | O(n); O(log n) |
| Binary search | O(log n) | O(1) |

## 6. The priority rule and its justification

> **score = 50 x severity + 0.5 x affected people + 2 x minutes waiting**. The highest score is dispatched first.
> Ties go to the earlier report, then to the smaller incident ID.

- **Severity dominates** (50 points per level). A severity-5 incident beats a severity-4 incident with up to 100 more
  people, because severity reflects danger to life.
- **People affected matters but cannot swamp severity**. Half a point per person means 100 extra people are worth
  one severity level.
- **Waiting time prevents starvation**. Every minute adds 2 points, so a less severe incident overtakes a newer, more
  severe one after **25 x (severity difference) minutes**. For example, a severity-2 report overtakes a later
  severity-3 report after 25 minutes. Nothing waits forever.
- **Earlier report wins ties**. This is fair, and it makes the order deterministic (testable).

**Implementation insight.** Since minutesWaiting = now - received, and "now" is the same for every waiting incident,
`score = (50·sev + 0.5·pop - 2·received) + 2·now`. The last term is equal for everyone, so the order depends only on
the **static key** `50·sev + 0.5·pop - 2·received`. The heap stores this key, so advancing the clock never requires a
rebuild. The program still *displays* the live score using the clock, with a breakdown such as
`50x5 + 0.5x120 + 2x52min = 414`. A test checks that the static-key order equals the live-score order on 2,000
random pairs.

**Trade-off with travel cost (P2).** The queue decides *which* incident is next. The team-assignment methods decide
*which team* goes. Dispatch gives the most urgent incident its nearest free team, then the next most urgent the
nearest team left, so urgency always comes before total travel cost. Every dispatch prints the team's travel cost and
the next nearest team, so the operator can see the choice.

## 7. Correct behaviour under bad input and live changes

- **Invalid input is rejected with the reason, and nothing changes.** Rejected inputs include:
  - dataset lines: an unknown record type, duplicate IDs or names, non-positive IDs, distances or capacities,
    capacity on a non-shelter, an unknown status, a corridor to an unknown location, a self-loop. The error names
    the line;
  - menu input: non-numbers, unknown locations, 0 or negative people, evacuating from a shelter;
  - incident input: severity outside 1-5, non-positive population;
  - team and capacity changes: duplicate team IDs, moving or removing a busy team, lowering a capacity below the
    current occupancy;
  - workflow mistakes: completing a task that was never dispatched, revising an incident that was already
    dispatched.

  Loading a dataset is atomic: the whole file (map, teams, incidents) is checked on scratch copies first, so a
  rejected file leaves the previous campus, its shelters, teams and incidents untouched.
- **No over-allocation.** `place` never takes more than the free space. The audit checks that occupancy ≤ capacity
  and that placed + waiting = everyone who was ever evacuated.
- **No double assignment.** A busy team is skipped by every assignment method. `Dispatcher::audit` checks the
  team-incident links both ways. The 4,000-operation random test runs this audit after every step.
- **Infeasible situations are explained.** Examples: *"No feasible route: every path is blocked/hazardous or the zones
  are disconnected"*, *"No feasible allocation now: Sports_Complex unreachable, ..."*, *"Insufficient rescue resources: N
  incident(s) unassigned"*.
- **Changes while running.** Blocking a corridor recomputes routes. It also reports every group whose route changed
  (e.g. *"Allocation #2 (250 people) rerouted: Hostel_3>Hostel_4>Hostel_2>Hostel_10>Sports_Complex, cost 261 -> 313"*) and warns about groups
  left with no route. Opening a corridor or adding capacity retries the waiting queue.

## 8. Test cases and results

All tests are automatic. `make test` runs the unit tests and dataset checks, and `make scenarios` runs the six brief
scenarios against the real program. All of them pass, and the code compiles with zero warnings under
`-Wall -Wextra`.

### 8.1 Unit and stress tests

| Test file | What is checked | Result |
|---|---|---|
| `test_part1.cpp` | 19 kinds of invalid dataset rejected with the right line number, old campus kept each time. Awkward-but-valid files accepted (BOM, CRLF, extra spaces, mixed-case status). On every pair, with the campus open, partly blocked and then cut in two, BFS reachability = same DFS zone = Dijkstra finding a route, Dijkstra cost = a brute-force relaxation and every route adds up to its cost, on 2,700 pairs | pass |
| `test_part2.cpp` | AVL tree stays balanced (1,044 keys, 1,161 rotations). Team records: add, move, remove, duplicate ID rejected. Shelter input checks. **3,000 random operations** (1,397 correctly rejected), consistency audit after every step | pass |
| `test_part3.cpp` | Heap property after each of **6,000** random insert/extract/update/remove operations. Heap order = brute-force order on 800 extractions. Priority rule, ties and anti-starvation. 10 kinds of bad incident rejected (including more than 100,000 people). **4,000 random dispatcher operations**: every dispatch picks the same incident and team as a brute-force version of the rule (most urgent reachable first, nearest free team), "dispatch all" leaves no free team that could reach a waiting incident, and no team is ever double-assigned. Merge sort = quick sort = insertion sort on 600 arrays (random, sorted, reversed, equal, few values, zig-zag). Merge sort is stable. 91,249 binary searches = linear scan. Every report adds up and is in order over 30 random rounds. A busy team cannot be moved or removed. An unreachable top incident is skipped and the next reachable one gets a team | pass |
| `test_datasets.cpp` | All 3 datasets load, are connected and sparse. No corridor is shorter than the straight line. Every building can reach a shelter. Teams and incidents load | pass |

### 8.2 The six required scenarios (`tests/scenarios/`, run by `make scenarios`)

Each scenario feeds real menu input to the program on `campus_small.txt`, saves the full output (`.out`), and checks
the key lines in order (`.expect`).

| # | Scenario | What happens (key output lines) | Result |
|---|---|---|---|
| 1 | Blocked shortest route | Hostel_10 -> Helipad costs 839 via Hostel_2, Hostel_4 and Faculty_Club. After Hostel_2 - Hostel_4 is blocked: 844 via Hostel_9 and Hostel_1. After Hostel_1 - Hostel_3 is blocked too: 887 via Student_Mosque, Central_Mess, Academic_Block, AHA_Auditorium and Central_Library. Opening both corridors again restores cost 839 | PASS (8 lines) |
| 2 | Full / unsafe nearest shelter | 330 people from Hostel_3 nearly fill Central_Mess (350). The 100 people from Hostel_5 do not fit in its 20 free places, so the whole group goes to Main_Ground: "Central_Mess has only 20 free, rerouted to Main_Ground". Main_Ground is marked unsafe (its 100 people stay). 50 people from Admin_Block skip Main_Ground and Central_Mess and go to Sports_Complex. No open shelter has room for 2,500 people from Hostel_12, so the group waits in the queue with the reason for each shelter. Audit passes | PASS (9 lines) |
| 3 | Different priorities | A new severity-5 incident at FME enters at rank 2. Revising #10 moves it from rank 12 to 8 in place. Advancing the clock 30 minutes keeps the order (no rebuild). Dispatch takes the top scores with their breakdowns | PASS (16 lines) |
| 4 | Insufficient rescue resources | 6 teams, 11 incidents. The 7th dispatch prints "Insufficient rescue resources: all 6 teams are busy" and the incident stays at the top. Completing #1 frees Echo, which takes the next one. Audit passes | PASS (11 lines) |
| 5 | Disconnected locations | Making the Medical_Centre - Colony_Gate road hazardous gives 2 zones (DFS): the colony (Colony_Gate, Residential_Mosque, Officers_Hostel, C_Type_Villas) has no shelter. No route exists. 30 evacuees from Residential_Mosque wait, with each shelter listed as unreachable. The risk report flags Officers_Hostel and Residential_Mosque as "CUT OFF". Opening the road again reconnects the campus and the waiting group is placed at Helipad | PASS (13 lines) |
| 6 | Change while running | 250 people from Hostel_3 go to Central_Mess, which is then marked unsafe (they stay). The next 200 from Hostel_3 go to Sports_Complex instead. Blocking Hostel_1 - Hostel_9 reroutes that group (cost 261 -> 313). Audit passes. Loading `tests/bad_team.txt` (a team at an unknown location) is rejected and the shelters still hold the same people | PASS (10 lines) |

### 8.3 Datasets

| Dataset | Locations | Corridors | Shelters | Gates | Teams | Incidents |
|---|---|---|---|---|---|---|
| `campus_small.txt` (the real GIKI campus, Topi; includes congested roads; emergencies are added live in the scenarios) | 41 | 77 | 5 | 2 | 6 | 11 |
| `campus_medium.txt` (generated, seed 2026) | 100 | 150 | 8 | 4 | 15 | 30 |

The small dataset exceeds the brief's minimum (20 locations, 30 corridors, 5 shelters, 5 teams, 10 incidents). It is
the real campus of the Ghulam Ishaq Khan Institute (GIKI) in Topi:

- **Locations** are Google Maps pins for every place on the GIKIChronicles campus map: hostels 1-6 and 8-12,
  Girls Hostel 7, the Graduate Hostel, the Central Library, the Academic Block, the faculties (FCSE, FME, FMCE, FBS),
  the Brabers Building, ORIC, the Faculty Club, the Admin Block, LOGIK, the Guest House, HBL Bank, GIKI School, the
  Tuck Shop, the Student and Tuck mosques, the Medical Centre, the colony (Colony Gate, Residential Mosque, Officers'
  Hostel, C-type villas) and the Main Gate. x and y are metres east and north of 34.0670 N, 72.6380 E.
  AHA_Auditorium, FBS and Admin_Block have no Google Maps pin, so their positions are estimated from the campus map.
- **Shelters** are the open or large spaces: Main_Ground (1,200), Sports_Complex (800), AHA_Auditorium (500),
  Helipad (400) and Central_Mess (350).
- **Road lengths.** One walking distance was measured on Google Maps (Hostel 9 to Hostel 1: 80 m). Its ratio to the
  straight line between the two pins (1.109) is the average "road bend" factor, and every other road's length is
  its straight-line length x 1.109, rounded up. This keeps every road at least as long as the straight line.
- The colony is joined to the rest of the campus by a single road (Medical_Centre - Colony_Gate), which scenario 5
  uses to cut it off.

The generator `tools/gen_dataset.cpp` works as follows:

1. It scatters the locations over a square that grows with √V.
2. It joins them with a Prim minimum spanning tree, so the campus is guaranteed to be connected.
3. It adds short extra corridors up to 1.5 per location.
4. It sets each corridor's length to the straight-line distance x 1.05-1.40, rounded up.
5. It spreads shelters "farthest point first". It blocks a few corridors, but never spanning-tree corridors.

It uses its own random-number generator, so the same seed produces the same file on Windows, Linux and macOS.

## 9. Performance results

**Method.** `bench/bench.cpp` (`make bench`) uses `std::chrono::steady_clock`, compiled with `-O2`:
- Graph operations are repeated for at least 200 ms and the mean is reported.
- Data-structure operations are repeated until about a million operations have run, and the time per operation is
  reported.
- Dijkstra is averaged over 50 random reachable pairs.

Machine: Intel Core i7-1165G7 laptop, 32 GB RAM, Windows 11, g++ 15.2. All numbers below were measured (one run, 9 Dec 2026,
with the 41-location GIKI map). The full table is in `bench/results.md`. Sub-microsecond rows can vary by tens of
percent between runs because of background load; the growth trends are what matter.

### 9.1 Graph algorithms (microseconds per run)

| Operation | small (V=41) | medium (V=100) | small -> medium | expected (V x2.44) |
|---|---:|---:|---:|---|
| BFS from one location | 1.66 | 9.75 | x5.9 | x5.9 (V^2) |
| DFS zones (recursive) | 1.67 | 11.70 | x7.0 | x5.9 (V^2) |
| Dijkstra, one pair | 4.57 | 23.92 | x5.2 | ≤ x5.9 (V^2, early exit) |

| Nodes expanded by Dijkstra (average) | small | medium |
|---|---:|---:|
| Dijkstra | 22.3 | 52.3 |

**Discussion.**
- BFS grew x5.9 for 2.44x more locations, exactly the V^2 prediction: every visited location scans its whole
  matrix row.
- DFS grew a little more (x7.0). It visits every location (the whole campus, not one start), and the deeper
  recursion on the bigger map adds call overhead.
- Dijkstra grew less than V^2 because it stops as soon as the target is settled: on average it settled 52 of the
  100 locations on the medium campus. Even so, one Dijkstra takes about 24 µs, so the program can run it for every
  shelter choice and every team without a precomputed all-pairs table.

### 9.2 Data structures (microseconds per operation)

| Operation | n = 1,000 | n = 10,000 | n = 100,000 | Theory |
|---|---:|---:|---:|---|
| AVL insert | 0.175 | 0.277 | 0.487 | O(log n) |
| AVL search | 0.064 | 0.104 | 0.237 | O(log n) |
| AVL delete | 0.148 | 0.238 | 0.464 | O(log n) |
| AVL height | 12 | 16 | 20 | ≤ 1.44 log2 n (14.4 / 19.1 / 23.9) |
| Heap insert | 0.022 | 0.032 | 0.045 | O(log n) worst, O(1) average for random keys |
| Heap update priority | 0.265 | 2.243 | 28.092 | O(n) search + O(log n) sift |
| Heap extract max | 0.065 | 0.103 | 0.190 | O(log n) |

**Discussion.**
- With 100x more items, AVL operations became only about 3-4x slower. This is logarithmic growth: log2 n went
  from 10 to 16.6. The extra beyond the 1.66x ratio of the logarithms comes from cache misses as the tree outgrows
  the cache. The measured heights (12, 16, 20) stay below the AVL bound of 1.44 log2 n, which confirms the balancing
  works.
- Heap extract-max grows logarithmically, as expected, because every extraction sifts down the full height. Heap
  insert grows much more slowly. With random keys a new item usually stops after one or two levels, so the average
  insert is close to O(1) even though the worst case is O(log n).
- Heap update grows about 10x for every 10x more items: the linear search for the incident dominates, as expected
  for O(n). At campus scale (a few dozen incidents) one update still takes well under a microsecond. (The heap rows
  come from a later run than the other rows in this table, measured after the position map was removed.)

### 9.3 Merge sort vs quick sort (microseconds for the whole array)

| Input | n = 1,000 | n = 10,000 | n = 100,000 | Growth 10k -> 100k (n log n predicts x12.5) |
|---|---:|---:|---:|---|
| Merge sort, random | 84.0 | 1,108.1 | 13,615.0 | x12.3 |
| Quick sort, random | 62.7 | 1,037.4 | 12,279.5 | x11.8 |
| Merge sort, already sorted | 25.7 | 308.1 | 3,681.6 | x11.9 |
| Quick sort, already sorted | 22.3 | 279.0 | 3,593.4 | x12.9 |

**Discussion.**
- Both sorts grow as n log n: the measured x11.8-x12.9 is close to the predicted x12.5.
- Quick sort took 6-25% less time on random data. It sorts in place, while merge sort copies every element into a
  temporary array at each level.
- On already-sorted input, the median-of-three pivot is always the true middle. So quick sort does **not** degrade to
  O(n^2), and it is also about 3x faster than on random input (the branches become predictable).
- Every report comparator breaks ties (by ID or name), so both sorts produce identical reports, and the tests check
  this. We use merge sort for three reports and quick sort for three others to exercise both. Merge sort's
  stability would only matter if ties were left unbroken. Quick sort is the better default here because it is a
  little faster and needs no extra array.

### 9.4 Memory

| Structure | Formula | At V = 100 |
|---|---|---|
| Adjacency matrix | V^2 x 24 bytes | ≈ 240 KB |
| Everything else | O(V + n) | < 1 MB |

## 10. Limitations and future work

- **Matrix memory is O(V^2).** This is fine up to a few thousand locations. A city-sized map would need adjacency
  lists and a heap-based Dijkstra (O((V + E) log V)).
- **Route costs are worked out on demand.** Every shelter or team decision runs Dijkstra (O(V^2)). For a much larger
  map, an all-pairs table or a heap-based Dijkstra would be faster; at campus size it is not needed.
- **There is no undo.** A change is reversed by making the opposite change (open the corridor, mark the shelter safe,
  cancel the allocation) or by reloading the dataset. A stack of saved states would add undo at O(state) per change.
- **Corridor capacity is reported, not enforced** (A3). People are not throttled per corridor. A flow-based model
  (max-flow / min-cost flow) could plan evacuation over time.
- **Team assignment is greedy.** It always serves the most urgent incident first, but it does not minimise the total
  travel cost. The Hungarian algorithm would give the minimum-total assignment in O(n^3), at the price of sometimes
  sending a farther team to the most urgent incident.
- **Road lengths on the GIKI map are scaled, not measured one by one.** One Google Maps walking distance sets the
  road factor for every road; real paths with big detours are therefore a little longer than in the model.
- **Time is simulated**, and teams arrive instantly in the model. Travel times could be simulated so teams are busy
  for a realistic duration.
- **Console interface.** A graphical map would make the zones and routes easier to see.

## 11. CEP mapping

| Attribute | How CampusGuard addresses it |
|---|---|
| **P1: Depth of knowledge** | It integrates 6 hand-written structures (dynamic array, stack, circular-array queue, AVL tree, binary heap, adjacency matrix) and 10 algorithms (BFS, recursive DFS, Dijkstra, Prim's MST in the generator, heapify, greedy matching, merge sort, quick sort, insertion sort, binary search). It includes Big-O analysis checked against measurements. |
| **P2: Conflicting requirements** | Speed vs safety: hazardous corridors are never used, even if shorter, and congested ones cost double. Nearest shelter vs capacity: a group that does not fit is rerouted whole to the next shelter, with a stated reason. Urgency vs travel cost: dispatch serves the most urgent incident first with its nearest free team, and shows the travel cost and the next nearest team. Severity vs waiting time: the aging term prevents starvation. |
| **P3: Depth of analysis** | We defined and justified a cost model (A2) and a priority rule (section 6), including the anti-starvation bound of 25 x severity difference. We modelled a real campus (GIKI) from Google Maps with a measured road factor, and compared alternatives with measurements: merge vs quick sort, matrix vs list, Floyd-Warshall vs repeated Dijkstra. |
| **P6: Stakeholders** | Evacuees get the safest shortest route, are never put into an overfull shelter, and are never dropped (FIFO waiting queue). Security and campus administration get the reports (utilisation, bottlenecks, cut-off zones). Medical and rescue teams get ranked incidents with score breakdowns and no double assignment. Facility managers can change capacity, mark shelters unsafe, and block or open corridors. |
| **P7: Interdependence** | A corridor change updates the BFS/DFS zones and every Dijkstra route. That changes shelter choices (with rerouting notes and waiting-queue retries), team travel costs and dispatch, and then the bottleneck and risk reports. `ShelterSystem` (with `changeCorridor`) and `Dispatcher` keep these modules consistent, and the stress tests audit them after every step. |

## Appendix A: building and running

```
make              # or build.bat on Windows without make, ./build.sh on Linux/macOS
./campusguard     # menu (Windows: .\campusguard.exe)
make test         # unit tests + dataset checks
make scenarios    # the six brief scenarios
make bench        # benchmarks -> bench/results.csv, bench/results.md
```

## Appendix B: source files

| File | Contents |
|---|---|
| `ds.h` | `DynArray`, `Stack`, `Queue` |
| `avl.h/.cpp` | AVL tree |
| `graph.h/.cpp` | campus graph, loader, BFS, DFS, Dijkstra, route reconstruction |
| `records.h/.cpp` | rescue-team records |
| `shelters.h/.cpp` | shelter allocation, waiting queue, corridor changes, audit |
| `incidents.h/.cpp`, `heap.h/.cpp` | incidents and priority rule, binary heap |
| `dispatch.h/.cpp` | dispatcher (most urgent first, nearest free team) |
| `sorting.h`, `reports.h/.cpp` | merge sort, quick sort, binary search, reports |
| `main.cpp`, `ui2.cpp`, `ui3.cpp`, `input.h` | menus |
