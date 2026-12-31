/* The compiler sorts with the qsort of the C library, and elements that compare as equal then come out in another order on
 * Windows than on Linux. The original game was compiled on Windows: functions that did not match otherwise do with this
 * order (Player::DeleteCostume, GameConfig::CheckAdvertLocale, PlayerState::SaveState...).
 * Up to 8 elements: selection of the largest, else a quicksort around the median of three.
 *   gcc -O2 -shared -fPIC -o toolchain/shim/libwindows-qsort.so tools/windows-qsort.c
 * and run clang with LD_PRELOAD=toolchain/shim/libwindows-qsort.so. */
#include <stddef.h>
typedef int (*Compare)(const void*, const void*);
static void swap(char* a, char* b, size_t w) { if (a != b) while (w--) { char t = *a; *a++ = *b; *b++ = t; } }
static void small_sort(char* lo, char* hi, size_t w, Compare c) {
    for (; hi > lo; hi -= w) {
        char* max = lo;
        for (char* p = lo + w; p <= hi; p += w) if (c(p, max) > 0) max = p;
        swap(max, hi, w);
    }
}
static void sort(char* lo, char* hi, size_t w, Compare c) {
    while (hi > lo) {
        size_t n = (hi - lo) / w + 1;
        if (n <= 8) { small_sort(lo, hi, w, c); return; }
        char* mid = lo + (n / 2) * w;
        if (c(lo, mid) > 0) swap(lo, mid, w);
        if (c(lo, hi) > 0) swap(lo, hi, w);
        if (c(mid, hi) > 0) swap(mid, hi, w);
        char *l = lo, *h = hi;
        for (;;) {
            if (mid > l) do l += w; while (l < mid && c(l, mid) <= 0);
            if (mid <= l) do l += w; while (l <= hi && c(l, mid) <= 0);
            do h -= w; while (h > mid && c(h, mid) > 0);
            if (h < l) break;
            swap(l, h, w);
            if (mid == h) mid = l;
        }
        h += w;
        if (mid < h) do h -= w; while (h > mid && c(h, mid) == 0);
        if (mid >= h) do h -= w; while (h > lo && c(h, mid) == 0);
        if (h - lo >= hi - l) { char* oh = h; if (l < hi) sort(l, hi, w, c); hi = oh; }
        else { if (lo < h) sort(lo, h, w, c); lo = l; }
    }
}
void qsort(void* base, size_t n, size_t w, Compare c) { if (n > 1 && w) sort(base, (char*)base + (n - 1) * w, w, c); }
