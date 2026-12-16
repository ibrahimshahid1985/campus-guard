// =====================================================================================
// 24  BINARY SEARCH - find one row in a sorted report
// =====================================================================================
//
// IN ONE LINE
//   Finds an item in a SORTED list by looking at the middle and throwing away the half
//   it cannot be in, again and again.
//
// ITS JOB IN CAMPUSGUARD
//   Reports menu: "Find incident by ID" and "Find shelter by name". The staff type an ID
//   or a name and get that one row (its score, status, team, or fill level) instead of
//   reading the whole table.
//
// WHAT IT CHANGES
//   Nothing. It only looks.
//
// WHAT IT DEPENDS ON
//   The rows must be sorted by the thing searched for, so the report sorts them first:
//   incidents by ID with merge sort (22), shelters by name with quick sort (23).
//   This is the brief's "searching on sorted reports".
//
// HOW IT WORKS (like a dictionary)
//   Open in the middle. If the word comes later, keep only the right half, otherwise the
//   left half. Repeat until found, or nothing is left ("not found").
//
// EXAMPLE   find ID 9 in [2, 4, 7, 9, 12]
//   middle 7 < 9 -> keep [9, 12] -> middle 9 -> found, in 2 steps.
//
// COST   O(log n): each step halves the range (1,000 rows need at most 10 steps).
// REAL CODE: src/sorting.h (binarySearch), src/reports.cpp (findIncidentById).

// a must be sorted in ascending order of the key that compare looks at.
// compare(item, key) returns <0 if item comes before key, 0 if it matches, >0 if after.
// Returns the index of a matching item, or -1. Halves the search range each step.
template <class T, class K>
int binarySearch(const DynArray<T>& a, const K& key, int (*compare)(const T&, const K&)) {
    int lo = 0, hi = a.size() - 1;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        int c = compare(a[mid], key);
        if (c == 0) return mid;
        if (c < 0) lo = mid + 1;                      // the key is in the right half
        else hi = mid - 1;                            // the key is in the left half
    }
    return -1;
}

// ---- how a report uses it (src/reports.cpp) -------------------------------------------
// Sort the incident rows by ID with our merge sort, then binary search for the ID.
static bool idBefore(const IncidentRow& a, const IncidentRow& b) { return a.id < b.id; }
static int compareId(const IncidentRow& r, const int& id) { return r.id < id ? -1 : (r.id > id ? 1 : 0); }
//
//   bool findIncidentById(ReportContext& c, int id, std::string& out) {
//       ...build the incident rows...
//       mergeSort(rows, idBefore);                       // binary search needs rows sorted by ID
//       int i = binarySearch(rows, id, compareId);
//       ...i < 0 means "not found", otherwise print rows[i]...
