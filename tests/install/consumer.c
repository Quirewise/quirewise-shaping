#include "quirewise/shaping/shaping.h"
#include <stdio.h>
int main(void) {
    uint32_t s[2] = {0x0645u, 0x0646u};
    QwsCluster c[2];
    uint32_t logical[2];
    QwsDirection dir[2];
    uint8_t rtl[2], scratch[4];
    int i;
    for (i = 0; i < 2; i++) {
        c[i].scalars = &s[i]; c[i].scalar_count = 1u; c[i].origin.x = (double)i; c[i].origin.y = 0.0;
        c[i].baseline.dx = 1.0; c[i].baseline.dy = 0.0; c[i].advance.dx = 1.0;
        c[i].advance.dy = 0.0; c[i].up.dx = 0.0; c[i].up.dy = -10.0; c[i].is_whitespace = 0;
    }
    if (qws_order_clusters(c, 2u, NULL, logical, dir, rtl, scratch) != QWS_OK) return 1;
    if (logical[0] != 1u || logical[1] != 0u || dir[0] != QWS_DIRECTION_RTL || rtl[1] != 1u) return 2;
    printf("shaping installed C consumer ok: %s\n", qws_version_string());
    return 0;
}
