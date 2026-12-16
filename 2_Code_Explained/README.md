# CampusGuard code walkthrough

This folder is for **explaining the project** to the instructor. Each file holds one important
function or structure, named after what it does.

Every file starts with the same short sections, so you always know where to look:

- **In one line**: what it is, in plain words
- **Its job in CampusGuard**: which feature of the program it makes possible
- **What it changes**: what is different in the program after it runs (or "nothing" for a part that only looks)
- **What depends on it / what triggers it**: which other files use it or call it
- **How it works**: the idea, with a small example
- **Cost**: the Big-O, and the real file in `src/` and the brief requirement

**The code here is copied line for line from `src/`.** Only comments were added. Every code line
in this folder was checked against `src/` and all of them match. The program is built and run
from `src/`, the full project's source folder (not included here); these files are not compiled. If `src/` changes, update the
matching file here.

Read the files in number order: each one builds on the ones before it.

## The files and the brief requirement each one covers

| File | What it explains | Brief requirement | Where in the program |
|---|---|---|---|
| **Basic data structures** | | | |
| [01_dynamic_array.h](01_dynamic_array.h) | Growable array: insert, update, delete, traverse | Arrays; no STL containers | `src/ds.h` |
| [02_stack.h](02_stack.h) | Last in, first out | Stack | `src/ds.h` |
| [03_queue.h](03_queue.h) | First in, first out, as a circular array | Queue | `src/ds.h` |
| **Part 1: campus map and routes** | | | |
| [04_campus_map_adjacency_matrix.cpp](04_campus_map_adjacency_matrix.cpp) | Places, roads, the V x V matrix, the road cost model, changing a road's status | Campus model; adjacency matrix | `src/graph.h/.cpp` |
| [05_load_dataset_and_reject_bad_input.cpp](05_load_dataset_and_reject_bad_input.cpp) | Reading the dataset file, rejecting every bad line with a reason, all-or-nothing | Reject invalid input | `src/graph.cpp` |
| [06_bfs_reachable_shelters.cpp](06_bfs_reachable_shelters.cpp) | Breadth-first search: which shelters can be reached | Reachable shelters by traversal | Menu 1 -> 3 |
| [07_dfs_zones_recursive.cpp](07_dfs_zones_recursive.cpp) | Recursive depth-first search: disconnected zones | Disconnected zones; recursion | Menu 1 -> 4 |
| [08_dijkstra_shortest_path.cpp](08_dijkstra_shortest_path.cpp) | Cheapest safe route | Shortest path with total cost | Menu 1 -> 5, 6 |
| [09_route_reconstruction_with_stack.cpp](09_route_reconstruction_with_stack.cpp) | Turning Dijkstra's `prev[]` into a route with a stack; nearest shelter | Route reconstruction | Menu 1 -> 5, 6 |
| **Part 2: shelters** | | | |
| [10_shelter_choice_nearest_with_room.cpp](10_shelter_choice_nearest_with_room.cpp) | The whole group goes to the nearest reachable, safe shelter with room; every skip gives its reason | Capacity never exceeded; alternative shelter with reason | Menu 2 -> 1 |
| [11_evacuate_and_waiting_queue.cpp](11_evacuate_and_waiting_queue.cpp) | Checking the request, the waiting queue, retrying it first come, first served | Unserved people; waiting queue | Menu 2 -> 1, 4 |
| [12_shelter_changes_cancel_revise_capacity_unsafe.cpp](12_shelter_changes_cancel_revise_capacity_unsafe.cpp) | Cancel, move, change capacity, mark unsafe; each change checked first | Live updates; cancel / revise allocation | Menu 2 -> 5, 6, 7, 8 |
| [13_road_blocked_recompute_routes.cpp](13_road_blocked_recompute_routes.cpp) | A road is blocked or opened: every route is worked out again | Blockage; recompute routes | Menu 1 -> 7 |
| [14_consistency_audit.cpp](14_consistency_audit.cpp) | The check that nobody is lost and no shelter is over capacity | Never over-allocate | Menu 2 -> 10 |
| [15_avl_tree.cpp](15_avl_tree.cpp) | Self-balancing search tree: rotations, insert, delete, search, traversals | AVL tree; recursion | Used as the ID index |
| [16_rescue_team_records.cpp](16_rescue_team_records.cpp) | Team records: array + AVL index; add, move, remove | Arrays: insert, update, delete, traverse | Menu 2 -> 9 |
| **Part 3: incidents and rescue teams** | | | |
| [17_incident_records.cpp](17_incident_records.cpp) | Incident fields, checking every value, revising | Incidents with severity, people, time | Menu 3 -> 3, 4 |
| [18_priority_rule.cpp](18_priority_rule.cpp) | `score = 50 x severity + 0.5 x people + 2 x minutes waiting`, and why nothing waits forever | Justified priority rule | Menu 3 -> 1 |
| [19_binary_heap_priority_queue.cpp](19_binary_heap_priority_queue.cpp) | Max-heap in an array: insert, extract max, update in place, remove, rebuild | Binary heap priority queue | Menu 3 -> 1, 4, 5 |
| [20_dispatch_nearest_free_team.cpp](20_dispatch_nearest_free_team.cpp) | Most urgent incident gets the nearest free team; not enough teams | Teams by urgency, location, travel cost | Menu 3 -> 5, 6 |
| [21_complete_cancel_and_dispatch_check.cpp](21_complete_cancel_and_dispatch_check.cpp) | Register, revise, complete, cancel; the check that no team is assigned twice | No double assignment; live updates | Menu 3 -> 3, 4, 7, 8, 11 |
| **Sorting, searching and reports** | | | |
| [22_merge_sort.h](22_merge_sort.h) | Recursive merge sort (stable) | Two sorting algorithms; recursion | Reports |
| [23_quick_sort.h](23_quick_sort.h) | Recursive quick sort, median-of-three pivot | Two sorting algorithms; recursion | Reports |
| [24_binary_search.cpp](24_binary_search.cpp) | Binary search on a sorted report | Searching | Menu 4 (find by ID / name) |
| [25_reports_bottlenecks_and_risk_zones.cpp](25_reports_bottlenecks_and_risk_zones.cpp) | How the reports are built and sorted; bottleneck corridors; high-risk zones | Six reports, two or more sorted with our own sorts | Menu 4 |

## Left out on purpose

These parts of `src/` are not in the walkthrough because they are menus, printing or plumbing,
not algorithms the brief asks you to explain:

- `main.cpp`, `ui2.cpp`, `ui3.cpp`: menus that read the user's choice and call the functions above
- `input.h`: reading a line, a number or a place name from the keyboard
- the `print...` functions in `reports.cpp`: they only format the sorted rows as tables

## How the parts fit together

1. The dataset is loaded into the **map** (04, 05).
2. **BFS / DFS / Dijkstra** answer "can I get there, which zone am I in, what is the best route" (06-09).
3. A group is **placed** in the nearest shelter with room, or **waits** in the queue (10, 11).
4. Any **change** (12, 13) is checked first, then re-plans; the **audit** proves nothing broke (14).
5. Incidents go into the **heap** by the **priority rule** (17-19); **dispatch** sends the nearest free team (20, 21).
6. **Reports** sort everything with our own **merge sort** and **quick sort** (22-25).

## What happens when ... (one action, followed through the files)

The examiner may ask "what happens if a road is blocked?". These chains answer it: each arrow is
one file handing its result to the next.

**A road is blocked** (menu 1 -> 7, or Part 3 "Report an issue")
13 `changeCorridor` -> 04 `setStatus` marks the road BLOCKED -> `edgeCost` now says INF ->
06 BFS and 07 DFS stop crossing it (the zone count may go up, a place may be cut off) ->
08 Dijkstra finds detours -> 13 prints every group that was rerouted, and warns about any group
with no route left -> 20 dispatch may now pick a different team, or none -> 25 bottlenecks and
risk zones change.
To reverse it: open the road again, and the same chain runs back.

**A group of people is evacuated** (menu 2 -> 1)
11 `evacuate` checks the request -> 10 `place` runs one Dijkstra (08) and tries the shelters
nearest first -> it fits: the shelter's occupancy goes up and an allocation is recorded (AVL
index, 15) -> no shelter fits: the group joins the waiting queue (03, 11) -> 14 audit checks
placed + waiting = everyone -> 25 assignments, utilisation, unserved and bottleneck reports change.

**A shelter is marked unsafe** (menu 2 -> 8)
12 `setUnsafe` sets the flag -> 10 `place` skips that shelter for every NEW group, with the
reason "unsafe" -> the people already inside stay -> marking it safe again retries the waiting
queue (11).

**Space appears** (cancel, move, bigger capacity, shelter safe again, road opened)
12 or 13 -> 11 `retryWaiting` tries the waiting groups, longest-waiting first -> some are
placed (10) -> the "waiting for space" number goes down.

**An incident is reported** (menu 3 -> 3)
21 `registerIncident` -> 17 checks every value and stores it -> 18 gives its priority key ->
19 heap `insert` puts it in its place in the queue -> the status line and the incident report
show it.

**A team is dispatched** (menu 3 -> 5)
20 `dispatchNext` -> 19 `extractMax` takes the most urgent incident -> one Dijkstra (08) from it
finds the nearest FREE team (16) -> `assign` makes the team busy and the incident DISPATCHED ->
21 audit proves no team is used twice. If all teams are busy: "Insufficient rescue resources",
and the incident stays on top.

**A task is completed** (menu 3 -> 7)
21 `completeTask` -> the team is free again and now stands at the incident's place (16) ->
its travel costs for the next dispatch start from there (20).

**The same data, many readers**
| If this changes ... | ... these parts see the change |
|---|---|
| a road's status (04) | BFS 06, DFS zones 07, Dijkstra 08, routes 09, shelter choice 10, rerouting 13, dispatch 20, bottlenecks and risk zones 25 |
| a shelter's occupancy, capacity or unsafe flag (10, 12) | the next shelter choice 10, the waiting queue 11, audit 14, utilisation report 25 |
| the waiting queue (11) | status line, unserved report 25, audit 14 |
| a team's location or availability (16) | dispatch 20, dispatch check 21, resource report 25 |
| an incident's severity, people or status (17) | heap order 19, dispatch 20, incident and risk reports 25 |
| the priority numbers (18) | the whole dispatch order 19, 20 and the incident report 25 |
