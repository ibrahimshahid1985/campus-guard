# CampusGuard: start here

**Campus Emergency Evacuation & Rescue Resource Planner.** CS221 Data Structures & Algorithms term project, C++17.
It models the GIKI campus as a graph, finds safe evacuation routes, sends groups of people to shelters without
going over capacity, ranks incidents with a binary heap, sends the nearest free rescue team, and prints sorted
reports. Every data structure and algorithm is written by hand (no STL containers or `std::sort`).

## The folders, in the order you show them

| Folder | What is in it |
|---|---|
| `1_Web_App/` | Open `index.html` in a browser: the GIKI campus map you can click (routes, evacuation, reporting issues, incidents and teams) |
| `2_Code_Explained/` | 25 files, one per important function or structure, with plain-English comments. Start with its `README.md` |
| `3_Report_and_Viva/` | `report.md` (the project report), `VIVA_NOTES.md` (demo script + likely questions), `SUBMISSION_CHECKLIST.md` (every brief requirement mapped to code), the original brief PDF |

Paths like `src/graph.cpp` in these documents refer to the full project's source code, which is not in this folder.

## Which file explains which requirement

| Requirement in the brief | File in `2_Code_Explained/` |
|---|---|
| Arrays, stack, queue | 01, 02, 03 |
| Campus graph (adjacency matrix), reject bad input | 04, 05 |
| BFS, recursive DFS zones, Dijkstra, route with a stack | 06, 07, 08, 09 |
| Shelter allocation, waiting queue, live changes, blocked roads, audit | 10 - 14 |
| AVL tree, team records | 15, 16 |
| Incidents, priority rule, binary heap, dispatch | 17 - 21 |
| Merge sort, quick sort, binary search, reports | 22 - 25 |
