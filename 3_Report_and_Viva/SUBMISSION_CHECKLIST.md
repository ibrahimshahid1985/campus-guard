# CampusGuard: submission checklist

Every requirement in the brief (`docs/DSA_Project.pdf`), and where it is met. Checked on 8 Dec 2026.
"Menu" means the unified main menu of `campusguard`; "Report" means `docs/report.md` / `docs/report.docx`.

## Before you submit (only you can do these)

- [ ] Put your team's names and registration numbers in place of `[Name 1, Reg. No.]` etc. on the report's title page
      (in `docs/report.docx`; also `docs/report.md` if you submit that).
- [ ] Each team member practises the 5-minute demo in `docs/VIVA_NOTES.md` and reads every part's questions.
- [ ] Build once on the lab / demo computer: `make` then `make test` (or `.\build.bat` and `.\build.bat test`).

## 2. Required system features

| Brief requirement | Where it is met |
|---|---|
| Campus model: buildings, gates, shelters, corridors with distance, capacity and status | `graph.h/.cpp`; Menu 1 -> 1, 2; Report section 3 |
| Reachable shelters and disconnected zones by graph traversal | BFS Menu 1 -> 3; recursive DFS zones Menu 1 -> 4; Report 5.1, 5.2 |
| Route and total cost from each affected building to a feasible shelter | Menu 1 -> 5 (one route), Menu 1 -> 6 (evacuation plan for every building) |
| Recompute routes after a corridor changes | Menu 1 -> 7 (prints rerouted allocations); scenarios 01 and 06 |
| Shelter capacity and occupancy; never over capacity | `shelters.cpp`; Menu 2 -> 1, 2; audit Menu 2 -> 10 |
| Nearest shelter full or unsafe -> alternative, with the reason | `ShelterSystem::place`; scenario 02 |
| Incidents with severity, people and time; binary-heap priority queue; justified rule | `incidents.cpp`, `heap.cpp`; Menu 3 -> 1, 5; Report section 6; scenario 03 |
| Limited rescue teams assigned by urgency, location and travel cost; no double assignment | `dispatch.cpp`; Menu 3 -> 5, 6, 11; scenario 04 |
| Live changes: blockage, shelter capacity, report an issue (incident or road problem), dispatch/complete, cancel/revise allocation | Menu 1 -> 7, Menu 2 -> 5, 6, 7, 8, Menu 3 -> 3, 4, 5, 7, 8; scenario 06 |
| Reports: assignments, unserved, utilisation, resources, bottlenecks, high-risk zones | Menu 4 (`reports.cpp`); 3 reports use our merge sort, 3 use our quick sort |

## 3. Mandatory data structures and algorithms

| Topic | Evidence |
|---|---|
| Arrays / linked lists: insert, update, delete, traverse | `DynArray` (`ds.h`): team records add / move / remove / list (Menu 2 -> 9); AVL tree nodes are pointer-linked |
| Adjacency matrix; BFS, DFS, shortest path, route reconstruction | `graph.cpp`: BFS, recursive DFS, Dijkstra, stack-based `buildPath` |
| Queue (FIFO) and stack (LIFO) | BFS queue, waiting queue; route reconstruction stack |
| AVL tree: search, insert, delete, traversals, rotations shown | `avl.cpp` (rotations checked by `test_part2`; no menu demo); indexes teams, shelters, allocations, incidents |
| Binary heap: insert, extract max, update and rebuild priority | `heap.cpp`; Menu 3 -> 4 (update in place); `verify()` checked in `test_part3` |
| Two sorting algorithms, compared | merge sort and quick sort (`sorting.h`); timing in `make bench`; Report 9.3 |
| Recursion and Big-O with measured results | recursive DFS, AVL, merge/quick sort; Report 5.13 and 9 |

## 4. Engineering constraints and test scenarios

| Requirement | Evidence |
|---|---|
| Dataset with at least 20 locations, 30 connections, 5 shelters, 5 teams, 10 incidents | `data/campus_small.txt` (real GIKI campus): 41 / 77 / 5 / 6 / 11. Also medium (100, generated) |
| Normal and emergency scenarios | Six scripted scenarios (normal use plus each emergency) |
| Blocked shortest route | `tests/scenarios/01_blocked_route` |
| Full / unsafe nearest shelter | `02_full_unsafe_shelter` |
| Incidents with different priorities | `03_incident_priorities` |
| Insufficient rescue resources | `04_insufficient_resources` |
| Disconnected locations | `05_disconnected_locations` |
| Change while running | `06_change_while_running` |
| Reject invalid input; no over-allocation; explain infeasibility | tests in `tests/`; Report section 7 |
| Performance on at least two sizes; Big-O of BFS/DFS, shortest path, heap, tree, sorting | `make bench` on 2 campus sizes (small, medium); `bench/results.md`; Report section 9 |

## 5-7. Report, CEP and submission

| Requirement | Where |
|---|---|
| Problem definition, assumptions | Report sections 1, 2 |
| Architecture and data-structure diagrams | Report section 3 (two diagrams) |
| Algorithms and complexity analysis | Report sections 5, 9 |
| Test cases and results | Report section 8 |
| Limitations | Report section 10 |
| CEP mapping P1, P2, P3, P6, P7 | Report section 11 |
| Complete C++ source | `src/`, `tests/`, `tools/`, `bench/`, build files |
| Demonstration and viva | `docs/VIVA_NOTES.md` (5-minute menu demo); `make scenarios` |

## Final verification (9 Dec 2026, after removing undo, the event log, the hash table and the scripted demos)

- Clean build with `-Wall -Wextra`: zero warnings.
- `make test`: Parts 1, 2, 3 and dataset checks all pass.
- `make scenarios`: 6 of 6 pass.
- `--help` exits normally; the medium dataset loads.
- No banned standard-library containers or algorithms in any source file.
- 1,000 sessions of random and invalid menu input: no crash, no hang, and every consistency check passed. (Last run 8 Dec 2026, before the simplification; not re-run.)
- Missing, empty and binary dataset files, and unknown command-line options, are rejected with a reason.
