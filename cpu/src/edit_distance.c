#include "../../debug_option.h"
#include <assert.h>
#include <stdlib.h>
#include "../include/edit_distance.h"
#include "../include/exceptions.h"

size_t three_way_min(size_t a, size_t b, size_t c) {
    if (b < a) a = b;
    if (c < a) a = c;
    return a;
}

int compute_edit_distance(char* str1, size_t l1, char* str2, size_t l2, diff_t* distance) {
    diff_t *v0, *v1, *dummy;
    size_t i, j;

    assert(str1);
    assert(str2);
    assert(distance);
    if (str1 == str2) return 0;
    if (l1 == 0) return l2;
    if (l2 == 0) return l1;

    if (l2 < l1) {
        size_t dl;
        char* ds;
        dl = l1;
        l1 = l2;
        l2 = dl;
        ds = str1;
        str1 = str2;
        str2 = ds;
    }

    v0 = malloc(2 * (l1 + 1) * sizeof(diff_t));
    v1 = &v0[l1 + 1]; //malloc((l1 + 1) * sizeof(diff_t));
    if (!v0) return MALLOC_ERROR;
    if (!v1) return MALLOC_ERROR;
    for (i = 0; i < l1 + 1; ++i) v0[i] = i;
    for (i = 0; i < l2; ++i) {
        v1[0] = i + 1;
        for (j = 0; j < l1; ++j) { /* calculating costs for A[i + 1][j + 1] */
            v1[j + 1] = three_way_min(v0[j + 1] + 1, v1[j] + 1, v0[j] + (str1[j] != str2[i])); /*minimum(deletion, insertion, mismatch)*/
        }
        dummy = v0;
        v0 = v1;
        v1 = dummy;
    }
    *distance = v0[l1]; /* after the last swap, the results of v1 are now in v0 */
    if (v0 < v1) free(v0);
    else free(v1);
    return OK;
}
