#include <string.h>
#include <assert.h>
#include <stdio.h>
#include "../cpu/include/edit_distance.h"

int main() {
    int la, lb, err;
    char *a, *b;
    diff_t dist;

    a = "AAAAGCT";
    b = "AAAAGCTAAATTAGAACGAA";
    la = strlen(a);
    lb = strlen(b);

    err = compute_edit_distance(a, la, b, lb, &dist);
    if (err) {
        fprintf(stderr, "edit distance computation failed with error %d\n", err);
        return 1;
    }
    assert(dist == lb - la);
    fprintf(stderr, "diff between %.*s and %.*s = %lu\n", la, a, lb, b, dist);

    return 0;
}