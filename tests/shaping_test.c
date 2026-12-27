#include "quirewise/shaping/shaping.h"

#include <stdio.h>
#include <string.h>

static int failures, checks;
#define CHECK(c) do { checks++; if (!(c)) { failures++; fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); } } while (0)

typedef struct WarnLog {
    QwsWarning items[32];
    size_t count;
} WarnLog;

static void on_warning(void *user, const QwsWarning *warning) {
    WarnLog *log = (WarnLog *)user;
    if (log->count < sizeof(log->items) / sizeof(log->items[0])) {
        log->items[log->count] = *warning;
    }
    log->count++;
}

static void init_line(QwsCluster *c, const uint32_t *scalar, double x,
                      int whitespace) {
    memset(c, 0, sizeof(*c));
    c->scalars = scalar;
    c->scalar_count = 1u;
    c->origin.x = x;
    c->baseline.dx = 1.0;
    c->advance.dx = 1.0;
    c->up.dy = -10.0;
    c->is_whitespace = whitespace;
}

static void test_basic_and_validation(void) {
    QwsCluster c[4];
    uint32_t s[4] = {'A', 'B', 'C', 'D'};
    uint32_t logical[4];
    QwsDirection dir[4];
    uint8_t rtl[4], scratch[8];
    size_t i;
    QwsOptions bad;
    CHECK(qws_abi_version() == 1u);
    CHECK(strcmp(qws_version_string(), "0.1.0") == 0);
    CHECK(strcmp(qws_status_name(QWS_OK), "ok") == 0);
    CHECK(qws_order_clusters(NULL, 0u, NULL, NULL, NULL, NULL, NULL) == QWS_OK);
    bad.struct_size = sizeof(bad) - 1u;
    bad.abi_version = 1u; bad.reserved0 = 0u; bad.warning_fn = NULL; bad.user_data = NULL;
    CHECK(qws_order_clusters(NULL, 0u, &bad, NULL, NULL, NULL, NULL) == QWS_E_INVALID_ARGUMENT);
    bad.struct_size = sizeof(bad); bad.abi_version = 2u;
    CHECK(qws_order_clusters(NULL, 0u, &bad, NULL, NULL, NULL, NULL) == QWS_E_INVALID_ARGUMENT);
    CHECK(qws_order_clusters(c, (size_t)UINT32_MAX + 1u, NULL, logical, dir, rtl, scratch) == QWS_E_OVERFLOW);
    for (i = 0u; i < 4u; i++) init_line(&c[i], &s[i], (double)i, 0);
    CHECK(qws_order_clusters(NULL, 4u, NULL, logical, dir, rtl, scratch) == QWS_E_INVALID_ARGUMENT);
    CHECK(qws_order_clusters(c, 4u, NULL, NULL, dir, rtl, scratch) == QWS_E_INVALID_ARGUMENT);
    CHECK(qws_order_clusters(c, 4u, NULL, logical, dir, rtl, NULL) == QWS_E_INVALID_ARGUMENT);
    c[2].scalars = NULL;
    CHECK(qws_order_clusters(c, 4u, NULL, logical, dir, rtl, scratch) == QWS_E_INVALID_ARGUMENT);
    init_line(&c[2], &s[2], 2.0, 0);
    CHECK(qws_order_clusters(c, 4u, NULL, logical, dir, rtl, scratch) == QWS_OK);
    for (i = 0u; i < 4u; i++) {
        CHECK(logical[i] == i && dir[i] == QWS_DIRECTION_LTR && rtl[i] == 0u);
    }
}

static void test_bidi_runs(void) {
    QwsCluster c[4];
    uint32_t s[4] = {'A', 0x0645u, 0x0646u, 'D'};
    uint32_t logical[4];
    QwsDirection dir[4];
    uint8_t rtl[4], scratch[8];
    size_t i;
    for (i = 0u; i < 4u; i++) init_line(&c[i], &s[i], (double)i, 0);
    CHECK(qws_order_clusters(c, 4u, NULL, logical, dir, rtl, scratch) == QWS_OK);
    {
        uint32_t expect[4] = {0u, 2u, 1u, 3u};
        for (i = 0u; i < 4u; i++) {
            CHECK(logical[i] == expect[i]);
            CHECK(dir[i] == ((i == 1u || i == 2u) ? QWS_DIRECTION_RTL : QWS_DIRECTION_LTR));
            CHECK(rtl[i] == ((i == 1u || i == 2u) ? 1u : 0u));
        }
    }
    /* RTL base: whitespace/punctuation and LTR become even level (LTR). */
    s[0] = 0x0645u; s[1] = '1'; s[2] = ' '; s[3] = 0x0646u;
    for (i = 0u; i < 4u; i++) init_line(&c[i], &s[i], (double)i, i == 2u);
    CHECK(qws_order_clusters(c, 4u, NULL, logical, dir, rtl, scratch) == QWS_OK);
    CHECK(rtl[0] == 1u && rtl[3] == 1u);
    CHECK(rtl[1] == 0u && rtl[2] == 1u);
    CHECK(logical[0] == 3u && logical[1] == 2u && logical[2] == 1u && logical[3] == 0u);
}

static void test_indic_and_warnings(void) {
    QwsCluster c[4];
    uint32_t s[4] = {0x093Fu, 0x0915u, 'A', 0x0645u};
    uint32_t logical[4];
    QwsDirection dir[4];
    uint8_t rtl[4], scratch[8];
    WarnLog log;
    QwsOptions opt = QWS_OPTIONS_INIT;
    size_t i;
    memset(&log, 0, sizeof(log));
    opt.warning_fn = on_warning; opt.user_data = &log;
    init_line(&c[0], &s[0], 0.0, 0);
    init_line(&c[1], &s[1], 1.0, 0);
    CHECK(qws_order_clusters(c, 2u, &opt, logical, dir, rtl, scratch) == QWS_OK);
    CHECK(logical[0] == 1u && logical[1] == 0u && log.count == 0u);
    CHECK(dir[0] == QWS_DIRECTION_LTR && rtl[0] == 0u && rtl[1] == 0u);
    /* Pre-base sign followed by non-Indic ASCII stays painted + warns. */
    init_line(&c[1], &s[2], 1.0, 0);
    CHECK(qws_order_clusters(c, 2u, &opt, logical, dir, rtl, scratch) == QWS_OK);
    CHECK(logical[0] == 0u && logical[1] == 1u);
    CHECK(log.count == 1u && log.items[0].code == QWS_WARNING_REORDER_UNRESOLVED &&
          log.items[0].cluster_index == 0u && log.items[0].scalar == 0x093Fu);
    /* Mixed RTL+Indic: one mixed warning, bidi only, Indic left in place. */
    memset(&log, 0, sizeof(log));
    for (i = 0u; i < 4u; i++) init_line(&c[i], &s[i], (double)i, 0);
    CHECK(qws_order_clusters(c, 4u, &opt, logical, dir, rtl, scratch) == QWS_OK);
    CHECK(log.count == 1u && log.items[0].code == QWS_WARNING_MIXED_REORDER &&
          log.items[0].cluster_index == 0u && log.items[0].scalar == 0u);
    CHECK(dir[0] == QWS_DIRECTION_LTR && rtl[0] == 0u && rtl[3] == 1u);
}

static void test_line_splitting(void) {
    QwsCluster c[4];
    uint32_t s[4] = {0x0645u, 0x0646u, 0x0647u, 0x0648u};
    uint32_t logical[4];
    QwsDirection dir[4];
    uint8_t rtl[4], scratch[8];
    WarnLog log;
    QwsOptions opt = QWS_OPTIONS_INIT;
    size_t i;
    memset(&log, 0, sizeof(log));
    opt.warning_fn = on_warning; opt.user_data = &log;
    for (i = 0u; i < 4u; i++) init_line(&c[i], &s[i], (double)i, 0);
    /* Rotation split between cluster 1 and 2: two RTL runs reversed locally. */
    c[2].origin.x = 2.0; c[2].baseline.dy = 1.0; c[2].baseline.dx = 0.0;
    c[3].origin.x = 2.0; c[3].origin.y = 1.0; c[3].baseline.dy = 1.0; c[3].baseline.dx = 0.0;
    c[3].advance.dx = 0.0; c[3].advance.dy = 1.0;
    CHECK(qws_order_clusters(c, 4u, &opt, logical, dir, rtl, scratch) == QWS_OK);
    CHECK(logical[0] == 1u && logical[1] == 0u && logical[2] == 3u && logical[3] == 2u);
    CHECK(dir[0] == QWS_DIRECTION_RTL && dir[2] == QWS_DIRECTION_RTL);
    /* Large gap starts a new run. */
    for (i = 0u; i < 4u; i++) init_line(&c[i], &s[i], i < 2u ? (double)i : 100.0 + (double)i, 0);
    CHECK(qws_order_clusters(c, 4u, &opt, logical, dir, rtl, scratch) == QWS_OK);
    CHECK(logical[0] == 1u && logical[1] == 0u && logical[2] == 3u && logical[3] == 2u);
    /* Zero-height run uses 1.0 fallback. */
    for (i = 0u; i < 2u; i++) { init_line(&c[i], &s[i], (double)i, 0); c[i].up.dy = 0.0; }
    CHECK(qws_order_clusters(c, 2u, &opt, logical, dir, rtl, scratch) == QWS_OK);
}

static int same_order(const uint32_t *logical, const uint32_t *expect,
                      size_t count) {
    size_t i;
    for (i = 0u; i < count; ++i) {
        if (logical[i] != expect[i]) return 0;
    }
    return 1;
}

static void test_bracket_pairs_n0(void) {
    QwsCluster c[8];
    uint32_t s[8];
    uint32_t logical[8];
    QwsDirection dir[8];
    uint8_t rtl[8];
    uint32_t words[32];
    uint8_t *scratch = (uint8_t *)words;
    const size_t scratch_size = sizeof(words);
    static const uint32_t expect_a_plain[5] = {2u, 3u, 4u, 1u, 0u};
    static const uint32_t expect_a_n0[5] = {1u, 2u, 3u, 4u, 0u};
    static const uint32_t expect_b_plain[6] = {5u, 4u, 1u, 2u, 3u, 0u};
    static const uint32_t expect_b_n0[6] = {5u, 1u, 2u, 3u, 4u, 0u};
    static const uint32_t expect_rev4[4] = {3u, 2u, 1u, 0u};
    static const uint32_t expect_rev6[6] = {5u, 4u, 3u, 2u, 1u, 0u};
    size_t i;
    QwsOptions bad;

    /* R ( L ) L: N0b.2 - pair holds L (opposite), preceding strong is R
     * (embedding), following strong after ')' is L => both brackets take L.
     * Without N0 the ')' is resolved to the base R by N1/N2. */
    s[0] = 0x05D0u; s[1] = '('; s[2] = 'A'; s[3] = ')'; s[4] = 'B';
    for (i = 0u; i < 5u; ++i) init_line(&c[i], &s[i], (double)i, 0);
    CHECK(qws_order_clusters(c, 5u, NULL, logical, dir, rtl, scratch) ==
              QWS_OK && same_order(logical, expect_a_plain, 5u));
    CHECK(qws_order_clusters_brackets(c, 5u, NULL, logical, dir, rtl, scratch,
                                      scratch_size) == QWS_OK &&
              same_order(logical, expect_a_n0, 5u));
    CHECK(rtl[0] == 1u && rtl[1] == 0u && rtl[2] == 0u && rtl[3] == 0u &&
              rtl[4] == 0u && dir[0] == QWS_DIRECTION_RTL &&
              dir[1] == QWS_DIRECTION_LTR && dir[3] == QWS_DIRECTION_LTR);

    /* R L ( L ) R: N0b.1 - preceding strong before '(' is L (opposite). */
    s[0] = 0x05D0u; s[1] = 'A'; s[2] = '('; s[3] = 'B'; s[4] = ')';
    s[5] = 0x05D1u;
    for (i = 0u; i < 6u; ++i) init_line(&c[i], &s[i], (double)i, 0);
    CHECK(qws_order_clusters(c, 6u, NULL, logical, dir, rtl, scratch) ==
              QWS_OK && same_order(logical, expect_b_plain, 6u));
    CHECK(qws_order_clusters_brackets(c, 6u, NULL, logical, dir, rtl, scratch,
                                      scratch_size) == QWS_OK &&
              same_order(logical, expect_b_n0, 6u));
    CHECK(rtl[0] == 1u && rtl[1] == 0u && rtl[2] == 0u && rtl[3] == 0u &&
              rtl[4] == 0u && rtl[5] == 1u);

    /* R ( R ): N0a - pair contains the embedding direction R. */
    s[0] = 0x05D0u; s[1] = '('; s[2] = 0x05D1u; s[3] = ')';
    for (i = 0u; i < 4u; ++i) init_line(&c[i], &s[i], (double)i, 0);
    CHECK(qws_order_clusters_brackets(c, 4u, NULL, logical, dir, rtl, scratch,
                                      scratch_size) == QWS_OK &&
              same_order(logical, expect_rev4, 4u));
    CHECK(rtl[0] == 1u && rtl[1] == 1u && rtl[2] == 1u && rtl[3] == 1u);

    /* R ( ) R: N0c - no strong inside, brackets stay ON and N1/N2 resolves. */
    s[0] = 0x05D0u; s[1] = '('; s[2] = ')'; s[3] = 0x05D1u;
    for (i = 0u; i < 4u; ++i) init_line(&c[i], &s[i], (double)i, 0);
    CHECK(qws_order_clusters_brackets(c, 4u, NULL, logical, dir, rtl, scratch,
                                      scratch_size) == QWS_OK &&
              same_order(logical, expect_rev4, 4u) && rtl[1] == 1u &&
              rtl[2] == 1u);

    /* Canonical equivalence: U+2329 opens U+3009 just like U+3008 would. */
    s[0] = 0x05D0u; s[1] = 0x2329u; s[2] = 'A'; s[3] = 0x3009u; s[4] = 'B';
    for (i = 0u; i < 5u; ++i) init_line(&c[i], &s[i], (double)i, 0);
    CHECK(qws_order_clusters_brackets(c, 5u, NULL, logical, dir, rtl, scratch,
                                      scratch_size) == QWS_OK &&
              same_order(logical, expect_a_n0, 5u));

    /* A closing bracket that does not match the stack top is ignored. */
    s[0] = 0x05D0u; s[1] = '('; s[2] = 'A'; s[3] = ']'; s[4] = 'B';
    for (i = 0u; i < 5u; ++i) init_line(&c[i], &s[i], (double)i, 0);
    CHECK(qws_order_clusters_brackets(c, 5u, NULL, logical, dir, rtl, scratch,
                                      scratch_size) == QWS_OK &&
              same_order(logical, expect_a_plain, 5u));

    /* Nested brackets: R ( [ L ] ) - both pairs resolve to R here. */
    s[0] = 0x05D0u; s[1] = '('; s[2] = '['; s[3] = 'A'; s[4] = ']';
    s[5] = ')';
    for (i = 0u; i < 6u; ++i) init_line(&c[i], &s[i], (double)i, 0);
    CHECK(qws_order_clusters(c, 6u, NULL, logical, dir, rtl, scratch) ==
              QWS_OK && same_order(logical, expect_rev6, 6u));
    CHECK(qws_order_clusters_brackets(c, 6u, NULL, logical, dir, rtl, scratch,
                                      scratch_size) == QWS_OK &&
              same_order(logical, expect_rev6, 6u));

    /* Validation and the exact scratch-size boundary (count 5: 12 + 16). */
    CHECK(qws_order_clusters_brackets(NULL, 0u, NULL, NULL, NULL, NULL, NULL,
                                      0u) == QWS_OK);
    memset(&bad, 0, sizeof(bad));
    bad.abi_version = 1u;
    bad.struct_size = sizeof(bad) - 1u;
    CHECK(qws_order_clusters_brackets(NULL, 0u, &bad, NULL, NULL, NULL, NULL,
                                      0u) == QWS_E_INVALID_ARGUMENT);
    s[0] = 0x05D0u; s[1] = '('; s[2] = 'A'; s[3] = ')'; s[4] = 'B';
    for (i = 0u; i < 5u; ++i) init_line(&c[i], &s[i], (double)i, 0);
    CHECK(qws_order_clusters_brackets(c, 5u, NULL, logical, dir, rtl, NULL,
                                      28u) == QWS_E_INVALID_ARGUMENT);
    CHECK(qws_order_clusters_brackets(c, 5u, NULL, logical, dir, rtl, scratch,
                                      27u) == QWS_E_INVALID_ARGUMENT);
    CHECK(qws_order_clusters_brackets(c, 5u, NULL, logical, dir, rtl, scratch,
                                      28u) == QWS_OK &&
              same_order(logical, expect_a_n0, 5u));
    CHECK(qws_order_clusters_brackets(c, (size_t)UINT32_MAX + 1u, NULL,
                                      logical, dir, rtl, scratch,
                                      scratch_size) == QWS_E_OVERFLOW);
    /* Unaligned scratch still works: the pair area is aligned internally. */
    CHECK(qws_order_clusters_brackets(c, 5u, NULL, logical, dir, rtl,
                                      scratch + 1u, scratch_size - 1u) ==
              QWS_OK && same_order(logical, expect_a_n0, 5u));
    /* Runs without brackets give the same result as qws_order_clusters. */
    s[0] = 0x0645u; s[1] = '1'; s[2] = ' '; s[3] = 0x0646u;
    for (i = 0u; i < 4u; ++i) init_line(&c[i], &s[i], (double)i, i == 2u);
    CHECK(qws_order_clusters_brackets(c, 4u, NULL, logical, dir, rtl, scratch,
                                      scratch_size) == QWS_OK &&
              logical[0] == 3u && logical[1] == 2u && logical[2] == 1u &&
              logical[3] == 0u && rtl[1] == 0u && rtl[2] == 1u);
}

static void test_mirror_scalars(void) {
    static const uint32_t rtl_in[5] = {'(', 'A', ')', '[', 0x05D0u};
    static const uint8_t rtl_on[5] = {1u, 1u, 1u, 1u, 1u};
    static const uint8_t rtl_off[5] = {0u, 0u, 0u, 0u, 0u};
    static const uint8_t mixed[5] = {1u, 0u, 0u, 1u, 1u};
    static const uint32_t all[8] = {'(', ')', '[',      ']',
                                    0x00ABu, 0x00BBu, 0x2039u, 0x203Au};
    static const uint32_t mirrored[8] = {')',      '(',      ']',      '[',
                                         0x00BBu, 0x00ABu, 0x203Au, 0x2039u};
    uint32_t out[8];
    uint32_t in_place[8];
    uint8_t on8[8];
    size_t i;

    /* RTL clusters: brackets mirror, letters unchanged. */
    CHECK(qws_mirror_scalars(rtl_in, rtl_on, 5u, out) == QWS_OK &&
          out[0] == ')' && out[1] == 'A' && out[2] == '(' &&
          out[3] == ']' && out[4] == 0x05D0u);
    /* NULL or all-zero flags: a plain copy. */
    CHECK(qws_mirror_scalars(rtl_in, NULL, 5u, out) == QWS_OK &&
          memcmp(out, rtl_in, sizeof(rtl_in)) == 0);
    CHECK(qws_mirror_scalars(rtl_in, rtl_off, 5u, out) == QWS_OK &&
          memcmp(out, rtl_in, sizeof(rtl_in)) == 0);
    /* Per-scalar flags: only flagged positions mirror ('A' flag 1 stays A,
     * ')' flag 0 stays ')'). */
    CHECK(qws_mirror_scalars(rtl_in, mixed, 5u, out) == QWS_OK &&
          out[0] == ')' && out[1] == 'A' && out[2] == ')' &&
          out[3] == ']' && out[4] == 0x05D0u);
    /* Eight mirrored pairs. */
    for (i = 0u; i < 8u; ++i) on8[i] = 1u;
    CHECK(qws_mirror_scalars(all, on8, 8u, out) == QWS_OK &&
          memcmp(out, mirrored, sizeof(all)) == 0);
    /* In-place mirroring (out_scalars == scalars) gives the same result. */
    memcpy(in_place, all, sizeof(all));
    CHECK(qws_mirror_scalars(in_place, on8, 8u, in_place) == QWS_OK &&
          memcmp(in_place, mirrored, sizeof(all)) == 0);
    CHECK(qws_mirror_scalars(NULL, NULL, 0u, NULL) == QWS_OK);
    /* Errors leave out untouched. */
    out[0] = 0x12345u;
    out[1] = 0x6789u;
    CHECK(qws_mirror_scalars(NULL, rtl_on, 3u, out) ==
              QWS_E_INVALID_ARGUMENT &&
          out[0] == 0x12345u && out[1] == 0x6789u);
    CHECK(qws_mirror_scalars(rtl_in, rtl_on, 3u, NULL) ==
          QWS_E_INVALID_ARGUMENT);
}

static void test_mirror_clusters(void) {
    static const uint32_t a[3] = {'(', 'A', ')'};
    static const uint32_t b[2] = {'[', ']'};
    static const uint32_t d[3] = {0x00ABu, 'X', 0x2039u};
    static const uint32_t flat[8] = {'(', 'A', ')', '[',  ']',
                                     0x00ABu, 'X', 0x2039u};
    static const uint32_t mirrored[8] = {')', 'A', '(', '[', ']',
                                         0x00BBu, 'X', 0x203Au};
    QwsCluster c[3];
    uint32_t out[8];
    uint32_t m[3];
    uint8_t flags[3] = {1u, 0u, 1u};

    memset(c, 0, sizeof(c));
    c[0].scalars = a;
    c[0].scalar_count = 3u;
    c[1].scalars = b;
    c[1].scalar_count = 2u;
    c[2].scalars = d;
    c[2].scalar_count = 3u;
    /* Per-cluster flags: cluster 0 and 2 mirror uniformly, cluster 1 is
     * copied unchanged; output is flattened in cluster order. */
    CHECK(qws_mirror_clusters(c, 3u, flags, out, 8u) == QWS_OK &&
          memcmp(out, mirrored, sizeof(mirrored)) == 0);
    /* NULL flags: a plain flattened copy. */
    CHECK(qws_mirror_clusters(c, 3u, NULL, out, 8u) == QWS_OK &&
          memcmp(out, flat, sizeof(flat)) == 0);

    /* Validation happens before any output is written. */
    out[0] = 0x12345u;
    out[1] = 0x6789u;
    CHECK(qws_mirror_clusters(c, 3u, flags, out, 7u) ==
              QWS_E_INVALID_ARGUMENT &&
          out[0] == 0x12345u && out[1] == 0x6789u);
    CHECK(qws_mirror_clusters(NULL, 3u, flags, out, 8u) ==
              QWS_E_INVALID_ARGUMENT &&
          out[0] == 0x12345u);
    c[1].scalars = NULL;
    CHECK(qws_mirror_clusters(c, 3u, flags, out, 8u) ==
              QWS_E_INVALID_ARGUMENT &&
          out[0] == 0x12345u);
    c[1].scalars = b;
    CHECK(qws_mirror_clusters(c, 3u, flags, NULL, 8u) ==
          QWS_E_INVALID_ARGUMENT);
    CHECK(qws_mirror_clusters(NULL, 0u, NULL, NULL, 0u) == QWS_OK);
    CHECK(qws_mirror_clusters(NULL, 0u, NULL, out, 1u) ==
          QWS_E_INVALID_ARGUMENT);
    /* A zero-scalar cluster needs no scalars pointer and contributes no
     * output. (The size_t sum-overflow guard cannot be reached on a 64-bit
     * host with three uint32_t counts; it is exercised only on 32-bit.) */
    c[2].scalar_count = 0u;
    c[2].scalars = NULL;
    memset(out, 0, sizeof(out));
    CHECK(qws_mirror_clusters(c, 3u, flags, out, 5u) == QWS_OK &&
          out[0] == ')' && out[2] == '(' && out[4] == ']');
    /* A single cluster may be mirrored in place. */
    m[0] = 0x00ABu;
    m[1] = 'X';
    m[2] = 0x2039u;
    memset(c, 0, sizeof(c));
    c[0].scalars = m;
    c[0].scalar_count = 3u;
    CHECK(qws_mirror_clusters(c, 1u, flags, m, 3u) == QWS_OK &&
          m[0] == 0x00BBu && m[1] == 'X' && m[2] == 0x203Au);
}

static void test_reset_trailing_whitespace(void) {
    QwsCluster c[4];
    uint8_t f1[4] = {1u, 1u, 0u, 1u};
    uint8_t f2[4] = {1u, 1u, 1u, 1u};
    uint8_t f3[3] = {1u, 1u, 1u};
    uint8_t f4[3] = {1u, 0u, 0u};
    uint8_t f5[3] = {1u, 1u, 1u};
    uint8_t f6[3] = {1u, 1u, 1u};

    memset(c, 0, sizeof(c));
    /* A line of only whitespace: every non-zero flag is reset. */
    c[0].is_whitespace = 1;
    c[1].is_whitespace = 1;
    c[2].is_whitespace = 1;
    c[3].is_whitespace = 1;
    CHECK(qws_reset_trailing_whitespace(c, 4u, f1) == 3u && f1[0] == 0u &&
          f1[1] == 0u && f1[2] == 0u && f1[3] == 0u);
    /* R, ws, ws, R: the last cluster is not whitespace, nothing changes. */
    c[0].is_whitespace = 0;
    c[3].is_whitespace = 0;
    CHECK(qws_reset_trailing_whitespace(c, 4u, f2) == 0u && f2[0] == 1u &&
          f2[1] == 1u && f2[2] == 1u && f2[3] == 1u);
    /* R, ws, ws (count 3): both trailing whitespace flags are reset; the
     * non-whitespace R keeps its 1. */
    CHECK(qws_reset_trailing_whitespace(c, 3u, f3) == 2u && f3[0] == 1u &&
          f3[1] == 0u && f3[2] == 0u);
    /* Already reset: zero changes reported, flags unchanged. */
    CHECK(qws_reset_trailing_whitespace(c, 3u, f4) == 0u && f4[0] == 1u &&
          f4[1] == 0u && f4[2] == 0u);
    /* R, ws, R: whitespace in the middle of the line is untouched. */
    c[2].is_whitespace = 0;
    CHECK(qws_reset_trailing_whitespace(c, 3u, f5) == 0u && f5[0] == 1u &&
          f5[1] == 1u && f5[2] == 1u);
    /* NULL flags, NULL clusters with count > 0 and count == 0: no writes. */
    CHECK(qws_reset_trailing_whitespace(c, 3u, NULL) == 0u &&
          qws_reset_trailing_whitespace(NULL, 3u, f6) == 0u &&
          qws_reset_trailing_whitespace(NULL, 0u, f6) == 0u &&
          qws_reset_trailing_whitespace(c, 0u, f6) == 0u && f6[0] == 1u &&
          f6[1] == 1u && f6[2] == 1u);
}

static void test_reset_trailing_whitespace_level(void) {
    QwsCluster c[4];
    uint8_t f1[4] = {1u, 1u, 0u, 1u};
    uint8_t f2[3] = {0u, 0u, 0u};
    uint8_t f3[4] = {1u, 0u, 0u, 1u};
    uint8_t f4[3] = {0u, 1u, 1u};
    uint8_t f5[3] = {0u, 0u, 0u};
    uint8_t f6[3] = {0u, 0u, 0u};
    uint8_t f7[3] = {1u, 0u, 1u};

    memset(c, 0, sizeof(c));
    c[0].is_whitespace = 1;
    c[1].is_whitespace = 1;
    c[2].is_whitespace = 1;
    c[3].is_whitespace = 1;
    /* paragraph_rtl = 0 behaves like qws_reset_trailing_whitespace. */
    CHECK(qws_reset_trailing_whitespace_level(c, 4u, f1, 0u) == 3u &&
          f1[0] == 0u && f1[1] == 0u && f1[2] == 0u && f1[3] == 0u);

    /* RTL paragraph (paragraph_rtl = 1) on R, ws, ws: the trailing
     * whitespace becomes 1, the non-whitespace R keeps its 0. */
    c[0].is_whitespace = 0;
    c[3].is_whitespace = 0;
    CHECK(qws_reset_trailing_whitespace_level(c, 3u, f2, 1u) == 2u &&
          f2[0] == 0u && f2[1] == 1u && f2[2] == 1u);
    /* All-whitespace 4 clusters with flags {1,0,0,1} and target 1: only the
     * two zero flags change (returns 2, not 3). */
    c[0].is_whitespace = 1;
    c[3].is_whitespace = 1;
    CHECK(qws_reset_trailing_whitespace_level(c, 4u, f3, 1u) == 2u &&
          f3[0] == 1u && f3[1] == 1u && f3[2] == 1u && f3[3] == 1u);
    /* Already at the target: nothing changes. */
    c[0].is_whitespace = 0;
    c[3].is_whitespace = 0;
    CHECK(qws_reset_trailing_whitespace_level(c, 3u, f4, 1u) == 0u &&
          f4[0] == 0u && f4[1] == 1u && f4[2] == 1u);
    /* R, ws, R: the middle whitespace is not touched. */
    c[2].is_whitespace = 0;
    CHECK(qws_reset_trailing_whitespace_level(c, 3u, f5, 1u) == 0u &&
          f5[0] == 0u && f5[1] == 0u && f5[2] == 0u);
    /* NULL / zero-count guards: no write, return 0. */
    CHECK(qws_reset_trailing_whitespace_level(c, 3u, NULL, 1u) == 0u &&
          qws_reset_trailing_whitespace_level(NULL, 3u, f6, 1u) == 0u &&
          qws_reset_trailing_whitespace_level(NULL, 0u, f6, 1u) == 0u &&
          qws_reset_trailing_whitespace_level(c, 0u, f6, 1u) == 0u &&
          f6[0] == 0u && f6[1] == 0u && f6[2] == 0u);
    /* Any non-zero paragraph flag is written verbatim (7 here), and the
     * non-whitespace flag stays 1. */
    c[2].is_whitespace = 1;
    CHECK(qws_reset_trailing_whitespace_level(c, 3u, f7, 7u) == 2u &&
          f7[0] == 1u && f7[1] == 7u && f7[2] == 7u);
}

static void test_cluster_attached_mark(void) {
    QwsCluster c;
    uint32_t extend_seq[2] = {0x0041u, 0x0300u};
    uint32_t zwnj_seq[2] = {0x0041u, 0x200Cu};
    uint32_t spacing_seq[2] = {0x0915u, 0x093Eu};
    uint32_t zwj_seq[2] = {0x1F468u, 0x200Du};
    uint32_t ri_seq[2] = {0x1F1E6u, 0x1F1E7u};
    uint32_t hangul_seq[2] = {0x1100u, 0xAC01u};
    uint32_t other_seq[1] = {0x10FFFFu};

    memset(&c, 0, sizeof(c));
    c.scalars = extend_seq;
    c.scalar_count = 2u;
    CHECK(qws_cluster_has_attached_mark(&c) == 1);
    c.scalars = zwnj_seq;
    CHECK(qws_cluster_has_attached_mark(&c) == 1);
    c.scalars = spacing_seq;
    CHECK(qws_cluster_has_attached_mark(&c) == 1);
    c.scalars = zwj_seq;
    CHECK(qws_cluster_has_attached_mark(&c) == 1);
    /* Regional indicator pairs, Hangul L+LVT and unknown scalars are not
     * attached marks in the GCB property value sense. */
    c.scalars = ri_seq;
    CHECK(qws_cluster_has_attached_mark(&c) == 0);
    c.scalars = hangul_seq;
    CHECK(qws_cluster_has_attached_mark(&c) == 0);
    c.scalars = other_seq;
    c.scalar_count = 1u;
    CHECK(qws_cluster_has_attached_mark(&c) == 0);
    /* NULL and empty inputs return 0. */
    c.scalars = extend_seq;
    c.scalar_count = 0u;
    CHECK(qws_cluster_has_attached_mark(&c) == 0 &&
          qws_cluster_has_attached_mark(NULL) == 0);
    c.scalars = NULL;
    c.scalar_count = 2u;
    CHECK(qws_cluster_has_attached_mark(&c) == 0);
}

static uint32_t map_glyph(void *user, uint32_t cp, uint16_t *advance) {
    if (user && cp >= 0xFB00u) return 0;
    *advance = (uint16_t)(cp == 0xFB03u ? 800 : 500);
    return cp + 1u;
}

static void test_forward_run(void) {
    const uint32_t mixed[] = {'A', 0x05D0, 0x05B0, 0x05D1, 'B'};
    const uint32_t word[] = {'f', 'f', 'i', 0x0915, 0x093F};
    const uint32_t invalid[] = {0xD800};
    const uint32_t marked[] = {'f', 'i', 0x301};
    QwsCluster clusters[5];
    QwsGlyph glyphs[5];
    uint32_t order[5], words[10];
    size_t boundaries[6], n = 0;
    QwsShapeWork work = {boundaries, clusters, order, words};
    CHECK(qws_shape_run(word, 5, map_glyph, NULL, work, glyphs, &n) == QWS_OK);
    CHECK(n == 3 && glyphs[0].gid == 0xFB04 && glyphs[0].advance == 800);
    CHECK(glyphs[0].source_first == 0 && glyphs[0].source_count == 3);
    CHECK(glyphs[1].scalar == 0x093F && glyphs[2].scalar == 0x0915);
    CHECK(glyphs[1].source_first == 3 && glyphs[2].source_first == 3 &&
          glyphs[1].source_count == 2 && glyphs[2].source_count == 2);
    CHECK(qws_shape_run(word, 5, map_glyph, &n, work, glyphs, &n) == QWS_OK);
    CHECK(n == 5 && glyphs[0].scalar == 'f' && glyphs[2].scalar == 'i');
    CHECK(qws_shape_run(mixed, 5, map_glyph, NULL, work, glyphs, &n) == QWS_OK);
    CHECK(n == 5 && glyphs[0].scalar == 'A' && glyphs[4].scalar == 'B');
    CHECK(glyphs[1].rtl && glyphs[1].source_first == 3 && glyphs[1].scalar == 0x05D1);
    CHECK(glyphs[2].rtl && glyphs[2].scalar == 0x05D0 && glyphs[3].scalar == 0x05B0);
    CHECK(glyphs[2].source_first == 1 && glyphs[3].source_count == 2);
    CHECK(qws_shape_run(marked, 3, map_glyph, NULL, work, glyphs, &n) == QWS_OK);
    CHECK(n == 3 && glyphs[0].scalar == 'f' && glyphs[1].source_count == 2);
    CHECK(qws_shape_run(invalid, 1, map_glyph, NULL, work, glyphs, &n) ==
          QWS_E_INVALID_ARGUMENT && !n && glyphs[0].scalar == 'f');
    CHECK(qws_shape_run(NULL, 0, NULL, NULL, work, NULL, &n) == QWS_OK && !n);
}

static uint16_t test_advance(const uint8_t *bytes, size_t size, uint32_t gid) {
    (void)bytes; (void)size; (void)gid;
    return 500;
}

static void test_font_run(void) {
    const uint32_t joined[] = {0x633, 0x644, 0x627, 0x645};
    const uint32_t blocked[] = {0x628, 0x200C, 0x628};
    const uint32_t controls[] = {0x200D, 'A', 0x200C, 'B'};
    const uint32_t vocalized[] = {0x644, 0x64E, 0x627, 0x64F};
    const uint32_t marked[] = {'e', 0x301, 'a', 0x300};
    const uint32_t indic[] = {0x915, 0x94D, 0x937, 0x93F};
    const uint8_t truncated[28] = {0,1,0,0,0,1,0,0,0,0,0,0,'G','S','U','B',
                                  0,0,0,0,255,255,255,255,0,0,0,80};
    QwsCluster clusters[4];
    QwsGlyph g[4];
    uint32_t order[4], words[8];
    size_t offsets[5], n = 0;
    QwsShapeWork w = {offsets, clusters, order, words};
    CHECK(qws_shape_truetype_run(joined, 4, map_glyph, NULL, truncated, sizeof(truncated),
                                 test_advance, w, g, &n) == QWS_OK);
    CHECK(n == 3 && g[0].scalar == 0xFEE1 && g[1].scalar == 0xFEFC && g[2].scalar == 0xFEB3);
    CHECK(g[1].rtl && g[1].source_first == 1 && g[1].source_count == 2);
    CHECK(qws_shape_truetype_run(joined, 4, map_glyph, &n, truncated, sizeof(truncated),
                                 test_advance, w, g, &n) == QWS_OK);
    CHECK(n == 4 && g[0].scalar == 0x645 && g[3].scalar == 0x633);
    CHECK(qws_shape_truetype_run(blocked, 3, map_glyph, NULL, truncated, sizeof(truncated),
                                 test_advance, w, g, &n) == QWS_OK);
    CHECK(n == 3 && g[0].scalar == 0xFE8F && g[2].scalar == 0xFE8F);
    CHECK(g[1].scalar == 0x200C && g[1].gid == ' ' + 1 && g[1].advance == 0);
    CHECK(qws_shape_truetype_run(vocalized, 4, map_glyph, NULL, truncated, sizeof(truncated),
                                 test_advance, w, g, &n) == QWS_OK && n == 3);
    CHECK(g[0].scalar == 0x64F && g[1].scalar == 0x64E && g[2].scalar == 0xFEFB);
    CHECK(g[0].source_count == 4 && g[1].source_count == 4 && g[2].source_first == 0);
    CHECK(qws_shape_truetype_run(controls, 4, map_glyph, NULL, truncated, sizeof(truncated),
                                 test_advance, w, g, &n) == QWS_OK && n == 4);
    CHECK(g[0].gid == ' ' + 1 && g[0].advance == 0 && g[0].source_first == 0);
    CHECK(g[2].gid == ' ' + 1 && g[2].advance == 0 && g[2].source_first == 1);
    CHECK(qws_shape_truetype_run(marked, 4, map_glyph, NULL, truncated, sizeof(truncated),
                                 test_advance, w, g, &n) == QWS_OK);
    CHECK(n == 2 && g[0].scalar == 0xE9 && g[1].scalar == 0xE0);
    CHECK(g[1].source_first == 2 && g[1].source_count == 2);
    CHECK(qws_shape_truetype_run(indic, 4, map_glyph, NULL, truncated, sizeof(truncated),
                                 test_advance, w, g, &n) == QWS_OK && n == 4);
    CHECK(qws_shape_truetype_run(joined, 4, map_glyph, NULL, NULL, 0,
                                 test_advance, w, g, &n) == QWS_E_INVALID_ARGUMENT && n == 0);
}

int main(void) {
    test_font_run();
    test_forward_run();
    test_basic_and_validation();
    test_bidi_runs();
    test_indic_and_warnings();
    test_line_splitting();
    test_bracket_pairs_n0();
    test_mirror_scalars();
    test_mirror_clusters();
    test_reset_trailing_whitespace();
    test_reset_trailing_whitespace_level();
    test_cluster_attached_mark();
    if (failures) { fprintf(stderr, "shaping_test: %d failures/%d checks\n", failures, checks); return 1; }
    printf("shaping_test: %d checks passed\n", checks);
    return 0;
}
