# Team division: who explains which code

The 25 files in [`2_Code_Explained/`](2_Code_Explained/) are split among the three members (Ibrahim, Hilal and Haniya) by **feature**, so each person owns one complete part of the program from start to finish. Each share is about the same size (roughly 800 lines).

> The brief says **every member must be able to explain the whole design**, not only their own part. Use this split to decide who leads each part in the viva and the demo, then read the other two parts as well.

## Summary

| Who | Area | Files | Lines | Demo (menu) | Viva notes to master |
|---|---|---|---|---|---|
| **Ibrahim** (Part A) | Basic data structures, campus map and routes | 01-09, 13 | ~815 | Menu 1 | §1 Part 1 |
| **Hilal** (Part B) | Shelters, sorting, searching and reports | 10, 11, 12, 14, 22-25 | ~790 | Menu 2 (1-8, 10), Menu 4 | §2 Part 2, §5 Part 3c |
| **Haniya** (Part C) | AVL tree, rescue teams, incidents and dispatch | 15-21 | ~810 | Menu 2 → 9, Menu 3 | §3 Part 3a, §4 Part 3b |

Shared by everyone: §0 (5-minute demo), §6 (datasets, tests, benchmarks) and §7 (general questions) in [`VIVA_NOTES.md`](3_Report_and_Viva/VIVA_NOTES.md).

---

## Part A (Ibrahim): data structures, campus map and routes

The foundation everything else is built on: the hand-written containers, the graph, and every route algorithm.

| File | Topic | Cost |
|---|---|---|
| [01_dynamic_array.h](2_Code_Explained/01_dynamic_array.h) | Growable array: insert, update, delete, traverse | append O(1) avg, delete O(n) |
| [02_stack.h](2_Code_Explained/02_stack.h) | Stack (last in, first out) | O(1) |
| [03_queue.h](2_Code_Explained/03_queue.h) | Circular-array queue (first in, first out) | O(1) |
| [04_campus_map_adjacency_matrix.cpp](2_Code_Explained/04_campus_map_adjacency_matrix.cpp) | Places, roads, V × V adjacency matrix, road cost model | |
| [05_load_dataset_and_reject_bad_input.cpp](2_Code_Explained/05_load_dataset_and_reject_bad_input.cpp) | Loading the dataset, rejecting bad lines, all-or-nothing | O(L + V²) |
| [06_bfs_reachable_shelters.cpp](2_Code_Explained/06_bfs_reachable_shelters.cpp) | BFS: reachable shelters | O(V²) |
| [07_dfs_zones_recursive.cpp](2_Code_Explained/07_dfs_zones_recursive.cpp) | Recursive DFS: disconnected zones | O(V²) |
| [08_dijkstra_shortest_path.cpp](2_Code_Explained/08_dijkstra_shortest_path.cpp) | Dijkstra: cheapest safe route | O(V²) |
| [09_route_reconstruction_with_stack.cpp](2_Code_Explained/09_route_reconstruction_with_stack.cpp) | Rebuilding the route from `prev[]` with a stack | O(route length) |
| [13_road_blocked_recompute_routes.cpp](2_Code_Explained/13_road_blocked_recompute_routes.cpp) | A road is blocked or opened: every route is recomputed | |

**Demo:** Menu 1 → 3 (BFS), 4 (zones), 5 and 6 (routes), 7 (block a road and show routes change).

**Be ready for:** why an adjacency matrix instead of a list; BFS vs DFS; why Dijkstra and not BFS for cost; why blocked roads are INF; what happens to existing evacuations when a road is blocked.

---

## Part B (Hilal): shelters, sorting, searching and reports

Getting people into shelters safely, keeping every record consistent, and producing the sorted reports.

| File | Topic | Cost |
|---|---|---|
| [10_shelter_choice_nearest_with_room.cpp](2_Code_Explained/10_shelter_choice_nearest_with_room.cpp) | Nearest safe shelter with room; every skip gives its reason | |
| [11_evacuate_and_waiting_queue.cpp](2_Code_Explained/11_evacuate_and_waiting_queue.cpp) | Evacuating a group; FIFO waiting queue and retry | O(V² + S²) |
| [12_shelter_changes_cancel_revise_capacity_unsafe.cpp](2_Code_Explained/12_shelter_changes_cancel_revise_capacity_unsafe.cpp) | Cancel, move, change capacity, mark unsafe | O(log A) + retry |
| [14_consistency_audit.cpp](2_Code_Explained/14_consistency_audit.cpp) | Audit: nobody lost, no shelter over capacity | O(S × A + W) |
| [22_merge_sort.h](2_Code_Explained/22_merge_sort.h) | Recursive merge sort (stable) | O(n log n) |
| [23_quick_sort.h](2_Code_Explained/23_quick_sort.h) | Recursive quick sort, median-of-three pivot | O(n log n) avg, O(n²) worst |
| [24_binary_search.cpp](2_Code_Explained/24_binary_search.cpp) | Binary search on a sorted report | O(log n) |
| [25_reports_bottlenecks_and_risk_zones.cpp](2_Code_Explained/25_reports_bottlenecks_and_risk_zones.cpp) | The six reports, bottleneck corridors, high-risk zones | |

**Demo:** Menu 2 → 1 (evacuate), 4 (waiting queue), 5-8 (live changes), 10 (audit); Menu 4 (reports, find by ID or name).

**Be ready for:** why groups are never split; how capacity is guaranteed never to be exceeded; merge sort vs quick sort (stability, worst case, memory); why binary search needs sorted data.

---

## Part C (Haniya): AVL tree, rescue teams, incidents and dispatch

Deciding which incident is most urgent and sending the right team to it.

| File | Topic | Cost |
|---|---|---|
| [15_avl_tree.cpp](2_Code_Explained/15_avl_tree.cpp) | AVL tree: rotations, insert, delete, search, traversals | O(log n) |
| [16_rescue_team_records.cpp](2_Code_Explained/16_rescue_team_records.cpp) | Team records: array + AVL index; add, move, remove | find / add O(log n) |
| [17_incident_records.cpp](2_Code_Explained/17_incident_records.cpp) | Incident fields, validation, revising | O(log n) |
| [18_priority_rule.cpp](2_Code_Explained/18_priority_rule.cpp) | `score = 50 × severity + 0.5 × people + 2 × minutes waiting` | O(1) |
| [19_binary_heap_priority_queue.cpp](2_Code_Explained/19_binary_heap_priority_queue.cpp) | Max-heap: insert, extract max, update, remove, rebuild | insert / extract O(log n) |
| [20_dispatch_nearest_free_team.cpp](2_Code_Explained/20_dispatch_nearest_free_team.cpp) | Most urgent incident gets the nearest free team | |
| [21_complete_cancel_and_dispatch_check.cpp](2_Code_Explained/21_complete_cancel_and_dispatch_check.cpp) | Complete, cancel; check that no team is assigned twice | |

**Demo:** Menu 2 → 9 (team records); Menu 3 → 1 (priority queue), 3-5 (register, revise, dispatch), 6 (dispatch all), 7, 8, 11.

**Be ready for:** AVL rotations (draw LL, RR, LR, RL); why a heap instead of a sorted list; justifying the priority rule and why nothing waits forever; what happens when there are not enough teams.

---

## What each member should know from the others' parts

- **Everyone:** the stack, queue and dynamic array (01-03), and that Dijkstra (08) gives the route costs used by shelters (10) and dispatch (20).
- **Hilal** uses Ibrahim's Dijkstra (08) to choose shelters and Haniya's AVL tree (15) to find allocations.
- **Haniya** uses Ibrahim's Dijkstra (08) for team travel costs, and Hilal's sorts (22, 23) sort the incident and team reports.
- **Ibrahim's** road changes (13) affect Hilal's shelters and Haniya's dispatch, so all three should be able to explain what happens when a road is blocked.
