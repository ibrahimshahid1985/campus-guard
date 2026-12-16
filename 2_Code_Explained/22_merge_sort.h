// =====================================================================================
// 22  MERGE SORT - split in half, sort each half, merge them
// =====================================================================================
//
// IN ONE LINE
//   Sorts a list by cutting it in halves until each piece has one item, then merging
//   the pieces back together in order.
//
// ITS JOB IN CAMPUSGUARD
//   It decides the ORDER of rows in three reports (main menu 4):
//     evacuation assignments   grouped by shelter, then allocation ID
//     shelter utilisation      fullest shelter first   -> staff see at once which
//                                                         shelter is about to fill up
//     bottleneck corridors     most overloaded road first -> the road that needs
//                                                         marshals is on the first line
//   It also sorts incident rows by ID so binary search (file 24) can find one.
//
// WHAT IT CHANGES
//   Only the order of a COPY of the rows built for a report. The program's real data
//   (shelters, roads, incidents) is never reordered.
//
// HOW IT WORKS (divide and conquer, recursion)
//   [5 2 4 1]  ->  [5 2] [4 1]  ->  [5][2] [4][1]  ->  [2 5] [1 4]  ->  [1 2 4 5]
//   A list of 0 or 1 items is already sorted: that is where the recursion stops.
//   Merging two sorted lists: keep taking the smaller of the two front items.
//
// ONE SORT FOR EVERY REPORT: the "before" function
//   before(a, b) is true when a must be printed before b. Each report passes its own
//   (file 25), e.g. "fullest shelter first, then by name".
//
// STABLE: equal rows keep their original order (see mergeHalves). That is why it is
//   used where a second order must be kept, e.g. assignments in ID order inside a shelter.
//
// COST   always O(n log n): log n levels of halving, n items merged per level.
//        O(n) extra memory for the tmp array.
// REAL CODE: src/sorting.h.   BRIEF: two sorting algorithms, compared; recursion.

// Merges the sorted halves a[lo..mid] and a[mid+1..hi] using tmp as scratch space.
template <class T>
void mergeHalves(DynArray<T>& a, DynArray<T>& tmp, int lo, int mid, int hi, bool (*before)(const T&, const T&)) {
    int i = lo, j = mid + 1, k = lo;
    // i walks the left half, j the right half, k fills tmp.
    while (i <= mid && j <= hi) {
        if (before(a[j], a[i])) tmp[k++] = a[j++];   // take from the right only if strictly before:
        else tmp[k++] = a[i++];                       // that keeps equal items in order (stable)
    }
    // One half is used up: copy what is left of the other.
    while (i <= mid) tmp[k++] = a[i++];
    while (j <= hi) tmp[k++] = a[j++];
    for (int x = lo; x <= hi; x++) a[x] = tmp[x];
}

// Sorts a[lo..hi]: split in half, sort each half recursively, merge.
template <class T>
void mergeSortRange(DynArray<T>& a, DynArray<T>& tmp, int lo, int hi, bool (*before)(const T&, const T&)) {
    if (lo >= hi) return;                             // 0 or 1 item: already sorted
    int mid = lo + (hi - lo) / 2;
    mergeSortRange(a, tmp, lo, mid, before);
    mergeSortRange(a, tmp, mid + 1, hi, before);
    mergeHalves(a, tmp, lo, mid, hi, before);
}

// What the reports call: mergeSort(rows, utilBefore);
template <class T>
void mergeSort(DynArray<T>& a, bool (*before)(const T&, const T&)) {
    if (a.size() < 2) return;
    DynArray<T> tmp = a;                              // scratch array of the same size
    mergeSortRange(a, tmp, 0, a.size() - 1, before);
}
