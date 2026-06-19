// Copyright (c) 2024 — improved gais_sort
// Properties preserved: in-place (O(1) space), stable (strict > only shifts)
// Improvements: Fix A (direction branch), Fix B (exponential search),
//               Fix C (bidirectional scan), Fix D (local window mean), Fix E (run detector)

#include <vector>
#include <algorithm>
#include <cstddef>
#include <iterator>

// ─────────────────────────────────────────────────────────────────────────────
// FIX B helper: exponential (galloping) search toward the LEFT
// Finds the leftmost position to insert `key` into a[0..hi] (sorted).
// Starts at hi and doubles the step backward — O(log i) comparisons
// instead of O(i) for a linear scan. Still in-place, no extra storage.
// Impact map: Shuffled=Major, Nearly-sorted=Major, Sawtooth=Moderate
// ─────────────────────────────────────────────────────────────────────────────
static int gallop_left(const std::vector<double>& a, int hi, double key)
{
    // Phase 1: exponential bounds
    int step = 1;
    int lo = hi;
    while (lo > 0 && a[lo - step] > key) {
        lo -= step;
        step <<= 1;             // double step each time
    }
    int left = std::max(0, lo - step / 2);  // rough lower bound
    int right = lo;                          // rough upper bound

    // Phase 2: binary search in [left, right]
    while (left < right) {
        int mid = left + (right - left) / 2;
        if (a[mid] > key)
            right = mid;
        else
            left = mid + 1;
    }
    return left;  // insert before this index
}

// ─────────────────────────────────────────────────────────────────────────────
// FIX B helper: exponential search toward the RIGHT (for key >= local_mean)
// Finds insert position in a[split..hi] for keys expected to land in
// the upper half of the sorted region. Also O(log i), in-place, stable.
// Impact map: Shuffled=Major, Alternating=Major (with Fix A activating it)
// ─────────────────────────────────────────────────────────────────────────────
static int gallop_right(const std::vector<double>& a, int lo, int hi, double key)
{
    // Phase 1: exponential bounds forward from lo
    int step = 1;
    int pos = lo;
    while (pos + step <= hi && a[pos + step] <= key)
        pos += step, step <<= 1;

    int left = pos;
    int right = std::min(hi, pos + step);

    // Phase 2: binary search in [left, right]
    while (left < right) {
        int mid = left + (right - left) / 2;
        if (a[mid] <= key)
            left = mid + 1;
        else
            right = mid;
    }
    return left;
}

// ─────────────────────────────────────────────────────────────────────────────
// FIX E helper: detect and reverse a descending run starting at `start`.
// Only shifts elements — no extra storage. Stable: equal elements are NOT
// reversed (loop condition is strict <, preserving relative order of equals).
// Impact map: Descending=Major, Sawtooth=Major, Ascending=Minor
// ─────────────────────────────────────────────────────────────────────────────
static int detect_and_reverse_desc_run(std::vector<double>& a, int start, int n)
{
    int end = start + 1;
    // Strictly descending run: advance end while a[end] < a[end-1]
    while (end < n && a[end] < a[end - 1])
        ++end;
    // Reverse [start, end) in-place — stable for descending (no equal elements
    // can exist in a strict descent, so reversal is unambiguous)
    if (end - start > 1)
        std::reverse(a.begin() + start, a.begin() + end);
    return end;  // next position to process
}

// ─────────────────────────────────────────────────────────────────────────────
// FIX E helper: detect an ascending run starting at `start`.
// Returns the index one past the run end. Used to skip already-sorted prefixes.
// Impact map: Nearly-sorted=Major, Ascending=Minor (already fast via early-exit)
// ─────────────────────────────────────────────────────────────────────────────
static int detect_asc_run(const std::vector<double>& a, int start, int n)
{
    int end = start + 1;
    while (end < n && a[end] >= a[end - 1])
        ++end;
    return end;
}

// ─────────────────────────────────────────────────────────────────────────────
// IMPROVED GAIS SORT — in-place, stable, O(n²) worst case
//
// Fix A: direction branch now splits search space using gallop_left vs gallop_right
// Fix B: exponential (galloping) search replaces linear scan — O(log i) comparisons
// Fix C: bidirectional via gallop_right starting from split point (upper half)
// Fix D: local window mean (last W elements) instead of global running mean
// Fix E: run detector pre-processes descending and ascending runs at the front
// ─────────────────────────────────────────────────────────────────────────────
void gais_sort(std::vector<double>& a)
{
    const int n = static_cast<int>(a.size());
    if (n <= 1) return;

    // ── FIX E ─────────────────────────────────────────────────────────────
    // Pre-pass: find the longest initial run (ascending or descending).
    // If descending, reverse it in-place so the insertion pass starts with
    // a sorted prefix of maximum length. This turns fully-descending input
    // into a single O(n) reverse + zero insertion work.
    // ─────────────────────────────────────────────────────────────────────
    int sorted_prefix;
    if (n > 1 && a[1] < a[0]) {
        // Initial run is descending — reverse it
        sorted_prefix = detect_and_reverse_desc_run(a, 0, n);
    } else {
        // Initial run is ascending — consume it
        sorted_prefix = detect_asc_run(a, 0, n);
    }

    // ── FIX D ─────────────────────────────────────────────────────────────
    // Local window size: use the last W elements of the sorted region as the
    // mean estimator. Global mean drifts badly on alternating/sawtooth data.
    // A window of ~16 tracks local trends without adding memory overhead
    // (we read from the already-allocated array).
    // ─────────────────────────────────────────────────────────────────────
    constexpr int WINDOW = 16;

    // Main insertion loop: start after the pre-sorted prefix
    for (int i = sorted_prefix; i < n; ++i)
    {
        const double key = a[i];

        // ── Early exit (preserved from original) ──────────────────────────
        if (key >= a[i - 1]) continue;

        // ── FIX D: compute local window mean ──────────────────────────────
        // Average the last min(WINDOW, i) elements of the sorted region.
        // This is O(WINDOW) = O(1) per iteration (constant bounded loop).
        int win_start = std::max(0, i - WINDOW);
        double local_sum = 0.0;
        for (int w = win_start; w < i; ++w)
            local_sum += a[w];
        double local_mean = local_sum / static_cast<double>(i - win_start);

        // ── FIX A + FIX B + FIX C ─────────────────────────────────────────
        // The direction branch now ACTUALLY splits the search space:
        //   key < local_mean  → likely belongs in the LEFT (lower) half
        //                        → gallop_left searches backward from i-1
        //   key >= local_mean → likely belongs in the RIGHT (upper) half
        //                        → gallop_right searches forward from
        //                          the split point (position of local_mean)
        // Both paths use exponential search (O(log i)) not linear scan.
        // Both paths then do a single contiguous shift — in-place, stable.
        // ─────────────────────────────────────────────────────────────────

        int insert_pos;

        if (key < local_mean) {
            // FIX A + FIX B: left-directed gallop
            // Searches from the right end of sorted region leftward.
            // For keys near the bottom this terminates in O(log i) steps.
            insert_pos = gallop_left(a, i - 1, key);
        } else {
            // FIX A + FIX B + FIX C: right-directed gallop
            // Find where local_mean sits in the sorted region (the split),
            // then gallop forward from there. For keys near the top this
            // terminates in O(log i) steps from the midpoint.
            //
            // Find split: binary search for the position of local_mean
            int split_lo = 0, split_hi = i - 1;
            while (split_lo < split_hi) {
                int mid = split_lo + (split_hi - split_lo) / 2;
                if (a[mid] <= local_mean) split_lo = mid + 1;
                else split_hi = mid;
            }
            insert_pos = gallop_right(a, split_lo, i - 1, key);
        }

        // ── Stable shift: move [insert_pos, i-1] one position right ───────
        // Only strictly-greater elements are shifted — equal elements stay
        // left, so the sort is stable.
        std::copy_backward(a.begin() + insert_pos,
                           a.begin() + i,
                           a.begin() + i + 1);
        a[insert_pos] = key;
    }
}
