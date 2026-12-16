// =====================================================================================
// 23  QUICK SORT - pick a middle value, put smaller left and bigger right, repeat
// =====================================================================================
//
// IN ONE LINE
//   Sorts a list by choosing a pivot, moving every row that comes before it to the left
//   and every row that comes after it to the right, then sorting both sides the same way.
//
// ITS JOB IN CAMPUSGUARD
//   It decides the ORDER of rows in three reports (main menu 4):
//     resource status   busy teams first           -> who is out on a job, at a glance
//     incidents         open ones, highest score   -> the same order dispatch will use
//     high-risk zones   most dangerous place first -> where to send extra help
//   The brief asks for two sorting algorithms; this is the second, next to merge sort (22).
//
// WHAT IT CHANGES
//   Only the order of a COPY of the report rows. Real data is never reordered.
//
// HOW IT WORKS
//   1. Pick a PIVOT value.
//   2. PARTITION: rows before the pivot go left, rows after it go right.
//   3. Sort the two sides the same way (recursion).
//
// THE PIVOT: median of three
//   Look at the first, middle and last rows and use the middle VALUE of the three.
//   A bad pivot (always the smallest) makes quick sort slow, O(n^2). With "take the first
//   row", already-sorted input is exactly that bad case; median of three avoids it.
//
// MERGE SORT vs QUICK SORT (timed in `make bench`, report section 9.3)
//   Merge sort: always O(n log n), needs an extra array, stable.
//   Quick sort: O(n log n) on average, no extra array, not stable, usually a bit faster.
//   tests/test_part3.cpp checks that both give the same order as a simple insertion sort.
//
// COST   O(n log n) average, O(n^2) worst (very unlikely here), O(log n) stack space.
// REAL CODE: src/sorting.h.   BRIEF: two sorting algorithms, compared; recursion.

template <class T>
void swapItems(DynArray<T>& a, int i, int j) {
    T t = a[i];
    a[i] = a[j];
    a[j] = t;
}

// Puts the smallest of a[lo], a[mid], a[hi] first and the largest last; the middle value
// becomes the pivot. On sorted or reverse-sorted input this picks the true middle, which
// avoids quick sort's O(n^2) worst case.
template <class T>
void medianOfThree(DynArray<T>& a, int lo, int mid, int hi, bool (*before)(const T&, const T&)) {
    if (before(a[mid], a[lo])) swapItems(a, mid, lo);
    if (before(a[hi], a[lo]))  swapItems(a, hi, lo);
    if (before(a[hi], a[mid])) swapItems(a, hi, mid);
}

// Hoare partition: i walks right past items before the pivot, j walks left past items after it,
// then the two misplaced items are swapped. Ends with a[lo..j] <= pivot <= a[i..hi].
template <class T>
void quickSortRange(DynArray<T>& a, int lo, int hi, bool (*before)(const T&, const T&)) {
    while (lo < hi) {
        int mid = lo + (hi - lo) / 2;
        medianOfThree(a, lo, mid, hi, before);
        T pivot = a[mid];
        int i = lo, j = hi;
        // Partition.
        while (i <= j) {
            while (before(a[i], pivot)) i++;
            while (before(pivot, a[j])) j--;
            if (i <= j) { swapItems(a, i, j); i++; j--; }
        }
        // Recurse into the smaller side and loop on the larger one, so the stack depth
        // stays O(log n) even if the split is uneven.
        if (j - lo < hi - i) {
            quickSortRange(a, lo, j, before);
            lo = i;
        } else {
            quickSortRange(a, i, hi, before);
            hi = j;
        }
    }
}

// What the reports call: quickSort(rows, incidentBefore);
template <class T>
void quickSort(DynArray<T>& a, bool (*before)(const T&, const T&)) {
    if (a.size() < 2) return;
    quickSortRange(a, 0, a.size() - 1, before);
}
