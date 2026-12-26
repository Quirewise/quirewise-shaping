#include "quirewise/shaping/shaping.h"
#include <stdio.h>
int main(void) {
    uint32_t a = 'A', b = 0x0645u; /* L + Arabic meem */
    QwsCluster c[2];
    uint32_t order[2];
    QwsDirection dir[2];
    uint8_t rtl[2], scratch[4];
    int i;
    for (i = 0; i < 2; i++) {
        c[i].scalars = i ? &b : &a; c[i].scalar_count = 1u;
        c[i].origin.x = (double)i; c[i].origin.y = 0.0;
        c[i].baseline.dx = 1.0; c[i].baseline.dy = 0.0;
        c[i].advance.dx = 1.0; c[i].advance.dy = 0.0;
        c[i].up.dx = 0.0; c[i].up.dy = -10.0; c[i].is_whitespace = 0;
    }
    if (qws_order_clusters(c, 2u, NULL, order, dir, rtl, scratch) != QWS_OK) return 1;
    printf("order %u,%u; directions %d,%d\n", order[0], order[1], (int)dir[0], (int)dir[1]);
    return 0;
}
