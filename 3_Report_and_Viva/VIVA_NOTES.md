# CampusGuard viva notes

The brief says every team member must be able to explain the **whole** design, not only their own part. Read all
sections. Each one says what the part does, why we chose its structures, the Big-O, which file and function to open
in a code walkthrough, and the questions you are most likely to be asked, with answers.

**Before the viva:**
1. Run `make` (or `.\build.bat`) and `make test` once, to make sure everything builds and passes on the demo laptop.
2. Open the program with `.\campusguard.exe`.
3. Have `src/` open in an editor.

---

## 0. The 5-minute demonstration (practise this)

1. `.\campusguard.exe`: point at the **status line**. It shows the clock, people placed and waiting, incidents
   waiting and free teams.
2. **1 -> 5** Route `Hostel_10` -> `Helipad` on the GIKI map: cost 839 via Hostel 2, Hostel 4 and the Faculty Club.
3. **1 -> 7** Block `Hostel_2` - `Hostel_4`, then route again: a new route via Hostel 9 and Hostel 1, cost 844.
   **1 -> 7** again with `open` puts the road back.
4. **2 -> 1** Evacuate `Hostel_3` 330, then `Hostel_5` 100. Read the reason aloud:
   *"Central_Mess full, rerouted to Main_Ground"*.
5. **3 -> 1** Show the dispatch order, **3 -> 5** dispatch next (read the score breakdown), **3 -> 6** dispatch all
   remaining free teams (greedy: most urgent first, nearest free team).
6. **4 -> 8** All reports. Point out "merge sort" and "quick sort" in the report titles.
7. To show everything quickly, run `make scenarios` (6 of 6 PASS) and open one `.out` file.

---

## 1. Part 1: campus graph and routes

**What it does.** It loads the campus and answers four questions: which shelters can I reach (BFS), which areas are
cut off (DFS), and what is the best route (Dijkstra). Two places are connected when the DFS puts them in the same zone. The map is the real GIKI campus:
Google Maps pins, with road lengths scaled from one measured walk (Hostel 9 to Hostel 1, 80 m; factor 1.109).

**Open:** `src/graph.h`, `src/graph.cpp`:
- `Graph::load` (with `parseNode`, `parseEdge`, `lineError`)
- `bfs`, `findZones` / `dfsVisit`, `dijkstraCore`, `shortestPath`, `buildPath`
- `zoneCount`, `distance`

**Big-O.** Load O(V^2). BFS, DFS and Dijkstra O(V^2) time, O(V) space. Changing a corridor
status is O(1). The matrix uses O(V^2) memory.

**Likely questions**

1. **Why an adjacency matrix and not a list?**
   The brief asks for a matrix. It also gives O(1) "is there a corridor, and what is its status", which we use
   constantly because statuses change. The cost is O(V^2) memory: 240 KB at 100 locations, which is fine. For a
   city-sized map we would switch to adjacency lists.
2. **Why is your Dijkstra O(V^2), and why not use your heap?**
   With a matrix, scanning one vertex's neighbours already costs O(V), so the total is O(V^2) whatever we do. A heap
   would add overhead without improving the bound. On a sparse adjacency list, the heap version
   (O((V + E) log V)) would be better.
3. **How do you know Dijkstra gives the right answer?**
   The test compares it with a slow brute-force method (relax every corridor until nothing changes) on 5,043 pairs,
   with the campus open, partly blocked and then cut in two. The costs always match, and every printed route adds
   up to its cost.
4. **How is the route printed in the right order?**
   Dijkstra stores `prev[v]`. `buildPath` walks back from the target, pushing each vertex onto our `Stack`, then pops
   them all off. LIFO reverses the order (`buildPath` in `graph.cpp`).
5. **How do you know whether two places are connected, and what happens when a corridor is blocked?**
   `findZones` (recursive DFS) gives every place a zone number; two places are connected when the numbers match.
   Blocking a corridor only changes one matrix cell, and the next question runs the DFS again in O(V^2), so nothing
   needs rebuilding. (We used Union-Find here before, but it cannot split zones, so it was removed.)

*More:* Where is recursion? `dfsVisit` calls itself for each unvisited neighbour; the depth is at most V. What is the
difference between BFS and DFS here? BFS gives the fewest corridors (hops) to each shelter; DFS labels connected
zones. What does a CONGESTED corridor cost? Twice its distance. BLOCKED and HAZARDOUS cannot be used at all.
Where do the distances come from? Each place is a Google Maps pin; one road was measured as a Google Maps walk
(80 m), and its ratio to the straight line (1.109) is used for every road. AHA_Auditorium has no pin, so its place
is estimated from the campus map.

---

## 2. Part 2: shelters and records

**What it does.** It places each group, whole, in the nearest shelter that is reachable, safe and has room for
all of them. Groups are never split. People who cannot be placed wait in a FIFO queue. Every decision prints its reason.

**Open:**
- `src/shelters.cpp`: `place`, `sortSheltersByDistance`, `evacuate`, `setUnsafe`, `retryWaiting`, `routeChanges`,
  `audit`, and `changeCorridor` (a road is blocked or opened: re-plan)
- `src/avl.cpp`: `rotR`, `rotL`, `rebalance`, `ins`, `del`
- `src/records.cpp`

**Big-O.** Placing one group O(V^2 + S^2): one Dijkstra from the group's building, then an insertion sort of the
shelters. AVL O(log n). A corridor change O(A x V^2): one Dijkstra per allocation.

**Likely questions**

1. **How do you choose a shelter, and what if it is full?**
   We run Dijkstra once from the group's building, which gives the distance to every shelter, sort the shelters by
   that distance (insertion sort; there are only a few shelters) and try them in
   order. Each one is skipped if it is unreachable, unsafe, full or has less free space than the group, and the
   reason is recorded. The first one with room for the whole group takes it, so capacity is never exceeded. If none
   can, the group joins the waiting queue. The reason string, e.g. *"Central_Mess has only 20 free, rerouted to
   Main_Ground"*, is built in `place`.
2. **Why not precompute all distances (Floyd-Warshall)?**
   We did at first, and removed it to keep one shortest-path algorithm. On our maps one Dijkstra takes about 5 µs
   (small) to 24 µs (medium), so running it whenever a distance is needed is fast enough, and the answer is always
   up to date after a change, with no table to rebuild.
3. **What happens when a road is blocked while people are already placed?**
   `changeCorridor` notes every allocation's route cost, changes the status, then runs Dijkstra again for each
   allocation and prints the ones whose route changed or was cut off. It also retries the waiting queue, because an
   opened road may let a waiting group through. There is no undo: to go back you open the road again.
4. **Show an AVL rotation. Why AVL and not a plain BST?**
   Draw it on paper and open `rotL`/`rotR` in `src/avl.cpp`. Inserting 1, 2, 3 gives a right-right case, fixed by one left
   rotation; `test_part2` checks the tree stays balanced after every insert and delete. AVL keeps the height ≤ 1.44 log2 n: we measured height 20 at 100,000 keys. A plain BST receiving IDs in
   increasing order would become a linked list with O(n) search.
5. **Where are arrays / linked lists used (insert, update, delete, traverse)?**
   Team records are a dynamic array: add (insert), move (update), remove (delete) and list (traverse), indexed by
   an AVL tree that also rejects a duplicate ID. `Queue` in `ds.h` is a circular array (not a linked list): the
   back wraps round to the start, so enqueue and dequeue are O(1) and nothing is shifted. The AVL tree's nodes are
   joined by pointers, so it is our linked structure.

*More:* What does the audit check? Occupancy ≤ capacity; placed + waiting = all evacuees; indexes consistent; AVL
balanced. Why a queue for waiting people? It is first-come, first-served, which is fair. What happens when a shelter
becomes unsafe? New groups skip it; the people already there stay (staff can move them with revise). Why not
split groups? Keeping a group together is simpler to explain and to carry out; the queue catches groups that do not fit.

---

## 3. Part 3a: incidents, priority rule, heap

**What it does.** It keeps every incident and always knows which one is most urgent. A location is typed by its ID or
its full name (any case).

**Open:**
- `src/incidents.cpp`: `priorityKey`, `liveScore`, `scoreBreakdown`, `add`, `load`
- `src/heap.cpp`: `ranksHigher`, `siftUp`, `siftDown`, `insert`, `extractMax`, `updatePriority`, `remove`, `rebuild`,
  `verify`

**Big-O.** Heap insert and extract O(log n); update and remove O(n) to find the incident + O(log n) to sift;
peek O(1); rebuild O(n).

**Likely questions**

1. **State and justify your priority rule.**
   `score = 50·severity + 0.5·people + 2·minutes waiting`, highest first; ties go to the earlier report, then the
   smaller ID. Severity dominates (one level = 100 people). Waiting time stops starvation: a less severe incident
   overtakes a newer, more severe one after 25 x (severity difference) minutes.
2. **The score changes every minute. Do you rebuild the heap every minute?**
   No. Minutes waiting = now - received, and "now" is the same for everyone. So ordering by score is the same as
   ordering by the fixed key `50·sev + 0.5·pop - 2·received`. The heap stores that key; we only *display* the live
   score. A test confirms the two orders are equal.
3. **How does `updatePriority` work?**
   `indexOf` looks at every slot of the array until it finds the incident's ID (linear search, O(n)). We change its
   key, then sift it up (if it rose) or down (if it fell), O(log n). With a few dozen incidents the search is
   instant. A hash table from ID to slot would make it O(1), but it must be updated on every swap; we kept the heap
   simple instead.
4. **Why is `rebuild` O(n) and not O(n log n)?**
   Bottom-up heapify sifts down from the last parent to the root. Most nodes are near the bottom and move only a few
   levels; the total work sums to O(n).
5. **Why a heap and not a sorted array?**
   A sorted array needs O(n) to insert a new incident (shift everything). The heap inserts, extracts and updates in
   O(log n), and is still a flat array, so it is simple.

*More:* Index arithmetic: the children of i are 2i+1 and 2i+2; the parent is (i-1)/2. `verify()` checks the heap
property; the tests call it after each of 6,000 random operations.

---

## 4. Part 3b: rescue teams (dispatch)

**What it does.** It sends free rescue teams to incidents, most urgent first, nearest free team, without ever giving a
team two jobs, and explains any shortage of teams.

**Open:** `src/dispatch.cpp`:
- `Dispatcher::dispatchNext`, `nearestFreeTeam`, `dispatchAll`, `completeTask`, `cancel`, `audit`

**Big-O.** Dispatch one task: one extractMax O(log n) + one Dijkstra O(V^2) + a scan of the m teams.

**Likely questions**

1. **Walk me through `dispatchNext`.**
   Take the top incident off the heap (`extractMax`). Run Dijkstra once from its location; roads are two-way, so that
   gives the route cost from every team. Pick the free team with the smallest cost. If no free team can reach it, keep
   it aside, try the next incident, and at the end put the skipped ones back on the heap (they stay WAITING).
2. **When is greedy not the cheapest overall?**
   When the nearest team for incident A is also the *only* nearby team for incident B. Example: A is more urgent;
   team X costs A 10 and B 11, team Y costs A 12 and B 100. Greedy gives A team X (10), so B must take Y (100): total
   110, while A-Y + B-X would total 23. We accept this on purpose: the most urgent incident always gets the fastest
   team. A total-cost optimiser (backtracking, Hungarian algorithm) would be more complex and could slow down the most
   urgent rescue.
3. **How do you know dispatch follows the rule?**
   A test runs 4,000 random actions. Before each dispatch a brute-force version picks the incident and team the rule
   says (sort the waiting incidents, try each with every free team), and the test checks the dispatcher picked the same.
4. **How do you prevent double assignment?**
   Only teams marked available are ever considered. Assigning a team sets `available = false` and stores the incident
   ID on the team; the incident stores the team ID. `audit()` checks every busy team points to one DISPATCHED
   incident that points back. The random test runs the audit after every action. A busy team also
   cannot be moved or removed.
5. **What happens with more incidents than teams?**
   The lowest-priority incidents stay WAITING, and the program says *"Insufficient rescue resources: all N teams are
   busy"*. When `completeTask` frees a team (at the incident's location), the next dispatch uses it (scenario 4).

*More:* What is the trade-off? Urgency first, not lowest total travel (P2). Every dispatch prints the team's travel
cost and the next nearest team. "Dispatch all free teams" (3 -> 6) just repeats dispatch until no team can reach a
waiting incident.

---

## 5. Part 3c: sorting, searching, reports

**What it does.** It sorts and searches report data with our own algorithms and prints seven report tables.

**Open:**
- `src/sorting.h`: `mergeSort`, `mergeHalves`, `quickSort`, `quickSortRange`, `medianOfThree`, `binarySearch`
- `src/reports.cpp`: comparators `utilBefore` etc., `buildBottlenecks`, `buildRiskZones`, `findIncidentById`,
  `findShelterByName`

**Big-O.** Merge sort O(n log n) always, O(n) extra space, stable. Quick sort O(n log n) average, O(n^2) worst,
O(log n) stack. Binary search O(log n).

**Likely questions**

1. **Which reports use which sort?**
   - Merge sort: assignments, shelter utilisation, bottleneck corridors.
   - Quick sort: team status, incidents, high-risk zones.
   - The incident lookup uses merge sort plus binary search; the shelter lookup uses quick sort plus binary search.

   Each table title says which sort it used.
2. **Why median-of-three? What is the worst case?**
   A first-element pivot makes already-sorted input O(n^2). Median-of-three picks the middle value on sorted input,
   so it stays O(n log n); we measured sorted input as *faster* than random. Recursing on the smaller part keeps the
   stack at O(log n).
3. **Compare merge sort and quick sort using your measurements.**
   Both grew x11.8-x12.9 from 10,000 to 100,000 items; n log n predicts x12.5. Quick sort took 6-25% less time on
   random data because it sorts in place, while merge sort copies into a temporary array.
4. **How is the bottleneck report computed?**
   For every active allocation, follow its Dijkstra route and add its people to each corridor on it. Then
   rank the corridors by load / corridor capacity (merge sort). A ratio above 1 means more people than the corridor
   is meant for.
5. **How is a "high-risk zone" defined?**
   Zones come from the DFS. The risk of a location is the sum of the live scores of its waiting and dispatched
   incidents, ranked with quick sort. A location whose zone has no shelter is flagged "CUT OFF from every shelter".

*More:* Binary search needs sorted data, so we sort first (O(n log n)) and then search (O(log n)). This pays off when
we search many times. What is stability? Equal items keep their original order. Merge sort is stable because the
merge takes from the left half on ties.

---

## 6. Part 4: datasets, tests, benchmarks

**Open:** `tools/gen_dataset.cpp`, `tests/test_*.cpp`, `tests/run_scenarios.cpp`, `tests/scenarios/*.expect`,
`bench/bench.cpp`, `bench/results.md`.

**Likely questions**

1. **How did you make the bigger datasets realistic and valid?**
   The generator scatters points, joins them with a Prim minimum spanning tree (so the campus is connected), adds
   short extra corridors to 1.5 per location, and makes every corridor at least as long as the straight line (the
   dataset check tests it). Shelters (8%) are spread "farthest point first". Blocked corridors are never tree corridors, so
   the campus stays connected. `test_datasets` checks all of this.
2. **Where does the small (GIKI) campus come from?**
   Every place is a Google Maps pin, converted to metres. One walking distance was measured on Google Maps (Hostel 9
   to Hostel 1, 80 m); its ratio to the straight line, 1.109, is applied to every road. Only AHA_Auditorium, FBS and
   Admin_Block have no pin, so their places are estimated. The colony (Colony Gate, Residential Mosque, Officers' Hostel, C-type villas) hangs off
   one road (Medical_Centre - Colony_Gate), which scenario 5 cuts.
3. **Why not `rand()`?**
   It produces different numbers on Windows and Linux. Our own small generator gives the same dataset everywhere.
4. **How do the scenario tests work?**
   Each `.in` file is real menu input. The runner pipes it into the program, saves the output to `.out`, and checks
   that the key lines in `.expect` appear in order. Result: 6 of 6 PASS.
5. **How did you measure time fairly?**
   We used `steady_clock` with `-O2`, repeated each measurement for at least 200 ms (or about a million operations),
   and reported the average. Results are added to a variable that is printed, so the compiler cannot skip the work.
6. **Did the measurements match the Big-O?**
   Mostly yes:
   - Sorting grew x11.8-x12.9 against the predicted x12.5.
   - AVL grew about 3x over 100x more data, which is logarithmic.
   - BFS grew x5.9 from 41 to 100 locations, exactly the V^2 prediction; Dijkstra grew a little less (x5.2)
     because it stops when it reaches the target.

---

## 7. General questions anyone may get

- **What was the hardest part?** Keeping everything consistent during live changes. We solved it by sending every
  change through one owner (`ShelterSystem` or `Dispatcher`), and by audits that the stress tests run after every
  single step.
- **Why no STL containers?** The brief requires our own implementations. We use only `std::string` and streams.
- **What happens on bad input?** It is rejected with a reason and nothing changes: try a severity of 7 or 0 people.
  A bad dataset file is rejected as a whole and the old campus is kept.
- **What would you improve?** Adjacency lists and a heap-based Dijkstra for very large maps; undo (a stack of saved
  states); enforcing corridor capacity with a flow model; the Hungarian algorithm for the lowest total travel cost; measuring every GIKI road on Google Maps instead of scaling one.
- **Where does recursion appear?** DFS (`dfsVisit`), AVL insert and delete, merge sort and quick sort.
