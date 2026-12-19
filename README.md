# CampusGuard

**Campus Emergency Evacuation & Rescue Resource Planner**: CS221 Data Structures & Algorithms term project (C++17).

CampusGuard models the GIKI campus as a weighted graph. It finds safe evacuation routes and sends groups of people to shelters without going over capacity. Incidents are ranked with a binary heap, the nearest free rescue team is dispatched, and sorted reports are printed. Every data structure and algorithm is written by hand, with no STL containers and no `std::sort`.

## What's in this repository

| Folder / file | Contents |
|---|---|
| [`TEAM_DIVISION.md`](TEAM_DIVISION.md) | Which team member explains which code files in the viva |
| [`START_HERE.md`](START_HERE.md) | Overview and which file covers which requirement in the brief |
| [`1_Web_App/`](1_Web_App/) | Interactive GIKI campus map: open `index.html` in a browser to try routes, evacuation, incidents and rescue teams |
| [`2_Code_Explained/`](2_Code_Explained/) | 25 files, one per key data structure or algorithm, with plain-English comments. Start with its [`README.md`](2_Code_Explained/README.md) |
| [`3_Report_and_Viva/`](3_Report_and_Viva/) | [`report.md`](3_Report_and_Viva/report.md) (project report), [`VIVA_NOTES.md`](3_Report_and_Viva/VIVA_NOTES.md) (demo script and likely questions), [`SUBMISSION_CHECKLIST.md`](3_Report_and_Viva/SUBMISSION_CHECKLIST.md), and the project brief PDF |
| `Presentation_Guide.pdf` | Guide for the presentation |
| `Viva_Preparation.pdf` | Viva preparation notes |

## Features

- **Campus map and routes:** adjacency-matrix graph, BFS for reachable shelters, recursive DFS for disconnected zones, Dijkstra for the cheapest safe route, and route reconstruction with a stack
- **Shelters:** capacity is never exceeded, with fallback to the next shelter (with a reason) and a first-come, first-served waiting queue. Supports live changes (cancel, move, capacity, unsafe, blocked roads) and a consistency audit
- **Incidents and rescue teams:** documented priority rule, binary-heap priority queue, an AVL-tree index for team records, and dispatch of the nearest free team with no double assignment
- **Sorting, searching and reports:** merge sort, quick sort, binary search, and reports on bottleneck corridors and high-risk zones

## Data structures and algorithms

| Area | Implemented by hand |
|---|---|
| Basic structures | Dynamic array, stack, circular queue |
| Graphs | Adjacency matrix, BFS, recursive DFS, Dijkstra |
| Trees and heaps | AVL tree, binary max-heap |
| Sorting and searching | Merge sort, quick sort (median-of-three), binary search |

## Note

The files in `2_Code_Explained/` are copied line for line from the full program's `src/` folder, with comments added. They are for reading and explaining, and are not built on their own. The full source (`src/`, `tests/`, `bench/`) is not included in this repository.
