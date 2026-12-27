/*
 * Allocation-free extraction of the PDF T10 run-order algorithm.
 * See include/quirewise/shaping/shaping.h for the precise scope/limits.
 */
#include "quirewise/shaping/shaping.h"

#include <math.h>
#include <string.h>

#include "quirewise/unicode/unicode.h"

uint32_t qws_abi_version(void) { return QWS_ABI_VERSION; }
const char *qws_version_string(void) { return QWS_VERSION_STRING; }

const char *qws_status_name(QwsStatus status) {
    switch (status) {
    case QWS_OK: return "ok";
    case QWS_E_INVALID_ARGUMENT: return "invalid_argument";
    case QWS_E_OVERFLOW: return "overflow";
    default: return "unknown";
    }
}

static double qws_hypot(double x, double y) {
    return sqrt(x * x + y * y);
}

static uint8_t qws_cluster_class(const QwsCluster *cluster, int *has_indic,
                                 int *has_rtl) {
    uint32_t index;
    int saw_en = 0;
    int saw_an = 0;
    int all_ws = cluster->scalar_count > 0u ? 1 : 0;
    for (index = 0u; index < cluster->scalar_count; ++index) {
        uint32_t cp = cluster->scalars[index];
        int cls = (int)qwu_bidi_class(cp);
        if (qwu_is_indic(cp)) {
            *has_indic = 1;
        }
        if (cls == QWU_BIDI_R) {
            *has_rtl = 1;
            return (uint8_t)QWU_BIDI_R;
        }
        if (cls == QWU_BIDI_L) {
            return (uint8_t)QWU_BIDI_L;
        }
        if (cls == QWU_BIDI_EN) {
            saw_en = 1;
        } else if (cls == QWU_BIDI_AN) {
            saw_an = 1;
        }
        if (cls != QWU_BIDI_WS) {
            all_ws = 0;
        }
    }
    if (saw_en) return (uint8_t)QWU_BIDI_EN;
    if (saw_an) return (uint8_t)QWU_BIDI_AN;
    if (cluster->is_whitespace || all_ws) return (uint8_t)QWU_BIDI_WS;
    return (uint8_t)QWU_BIDI_ON;
}

/* ---- UAX #9 N0 paired brackets (only in qws_order_clusters_brackets) ---- */

/* Canonical equivalents used when matching bracket pairs (BD16): U+2329 and
 * U+232A are canonically equivalent to U+3008 and U+3009. */
static uint32_t qws_bracket_canonical(uint32_t scalar) {
    if (scalar == 0x2329u) return 0x3008u;
    if (scalar == 0x232Au) return 0x3009u;
    return scalar;
}

/* Strong type as N0 sees it: 1 = L, 2 = R (EN and AN count as R), 0 none. */
static int qws_n0_strong(uint8_t type) {
    if (type == (uint8_t)QWU_BIDI_L) return 1;
    if (type == (uint8_t)QWU_BIDI_R || type == (uint8_t)QWU_BIDI_EN ||
        type == (uint8_t)QWU_BIDI_AN) {
        return 2;
    }
    return 0;
}

/* In-place heapsort of (open, close) pairs by the opening index. Keys are
 * unique text positions; pairs hold 2 uint32_t values each. */
static void qws_n0_sort_pairs(uint32_t *pairs, size_t count) {
    size_t i;
    if (count < 2u) return;
    for (i = count / 2u; i > 0u; --i) {
        size_t root = i - 1u;
        for (;;) {
            size_t child = root * 2u + 1u;
            size_t big;
            uint32_t swap;
            if (child >= count) break;
            big = child;
            if (child + 1u < count &&
                pairs[2u * (child + 1u)] > pairs[2u * child]) {
                big = child + 1u;
            }
            if (pairs[2u * root] >= pairs[2u * big]) break;
            swap = pairs[2u * root];
            pairs[2u * root] = pairs[2u * big];
            pairs[2u * big] = swap;
            swap = pairs[2u * root + 1u];
            pairs[2u * root + 1u] = pairs[2u * big + 1u];
            pairs[2u * big + 1u] = swap;
            root = big;
        }
    }
    for (i = count; i > 1u; --i) {
        size_t root = 0u;
        size_t end = i - 1u;
        uint32_t swap = pairs[0];
        pairs[0] = pairs[2u * end];
        pairs[2u * end] = swap;
        swap = pairs[1];
        pairs[1] = pairs[2u * end + 1u];
        pairs[2u * end + 1u] = swap;
        for (;;) {
            size_t child = root * 2u + 1u;
            size_t big;
            if (child >= end) break;
            big = child;
            if (child + 1u < end &&
                pairs[2u * (child + 1u)] > pairs[2u * child]) {
                big = child + 1u;
            }
            if (pairs[2u * root] >= pairs[2u * big]) break;
            swap = pairs[2u * root];
            pairs[2u * root] = pairs[2u * big];
            pairs[2u * big] = swap;
            swap = pairs[2u * root + 1u];
            pairs[2u * root + 1u] = pairs[2u * big + 1u];
            pairs[2u * big + 1u] = swap;
            root = big;
        }
    }
}

/*
 * N0 over one run. A bracket is a cluster holding exactly one scalar whose
 * Bidi_Paired_Bracket_Type is Open or Close. BD16 pairing uses a stack of at
 * most 63 openings (further openings are ignored) and canonical equivalents
 * for matching; non-matching closings are ignored. Pairs are processed in
 * ascending opening position. Only the level-0 (single-run) case of this
 * subset exists here: sos/eos are the run's first-strong base direction.
 */
static void qws_n0_brackets(uint8_t *types, size_t count, int base,
                            const QwsCluster *clusters, uint32_t *pairs) {
    uint32_t stack[63];
    size_t depth = 0u;
    size_t pair_count = 0u;
    size_t i;
    const int e_strong = base != 0 ? 2 : 1;
    const uint8_t e_type =
        (uint8_t)(e_strong == 1 ? QWU_BIDI_L : QWU_BIDI_R);
    const uint8_t o_type =
        (uint8_t)(e_strong == 1 ? QWU_BIDI_R : QWU_BIDI_L);
    for (i = 0u; i < count; ++i) {
        QwuBidiBracketType kind;
        uint32_t paired = 0u;
        if (clusters[i].scalar_count != 1u || clusters[i].scalars == NULL) {
            continue;
        }
        kind = qwu_bidi_bracket(clusters[i].scalars[0], &paired);
        if (kind == QWU_BRACKET_OPEN) {
            if (depth < 63u) stack[depth++] = (uint32_t)i;
        } else if (kind == QWU_BRACKET_CLOSE && depth > 0u) {
            uint32_t open = stack[depth - 1u];
            uint32_t open_paired = 0u;
            (void)qwu_bidi_bracket(clusters[open].scalars[0], &open_paired);
            if (qws_bracket_canonical(open_paired) ==
                qws_bracket_canonical(clusters[i].scalars[0])) {
                depth--;
                pairs[2u * pair_count] = open;
                pairs[2u * pair_count + 1u] = (uint32_t)i;
                pair_count++;
            }
        }
    }
    qws_n0_sort_pairs(pairs, pair_count);
    for (i = 0u; i < pair_count; ++i) {
        size_t open = pairs[2u * i];
        size_t close = pairs[2u * i + 1u];
        size_t k;
        int has_e = 0;
        int has_o = 0;
        for (k = open + 1u; k < close; ++k) {
            int strong = qws_n0_strong(types[k]);
            if (strong == e_strong) {
                has_e = 1;
            } else if (strong != 0) {
                has_o = 1;
            }
        }
        if (has_e) {
            types[open] = e_type;
            types[close] = e_type;
        } else if (has_o) {
            int prev = 0;
            int next = 0;
            size_t back = open;
            while (back > 0u) {
                back--;
                prev = qws_n0_strong(types[back]);
                if (prev != 0) break;
            }
            if (prev == 0) prev = e_strong; /* sos */
            if (prev != e_strong) {
                types[open] = o_type;
                types[close] = o_type;
            } else {
                size_t fwd = close + 1u;
                while (fwd < count) {
                    next = qws_n0_strong(types[fwd]);
                    if (next != 0) break;
                    fwd++;
                }
                if (next == 0) next = e_strong; /* eos */
                if (next != e_strong) {
                    types[open] = o_type;
                    types[close] = o_type;
                } else {
                    types[open] = e_type;
                    types[close] = e_type;
                }
            }
        }
        /* No strong type inside: leave the brackets for N1/N2. */
    }
}

/* types is modified in place. logical receives run-relative indices. */
static void qws_bidi_resolve(uint8_t *types, size_t count, uint8_t *levels,
                             uint32_t *logical, const QwsCluster *clusters,
                             int bracket_pairs, uint32_t *pairs) {
    int base = 0;
    size_t index;
    int prev_strong = 0;
    for (index = 0u; index < count; ++index) {
        if (types[index] == QWU_BIDI_L) {
            base = 0;
            break;
        }
        if (types[index] == QWU_BIDI_R) {
            base = 1;
            break;
        }
    }
    /* W7: EN becomes L when the previous strong type is L. */
    for (index = 0u; index < count; ++index) {
        if (types[index] == QWU_BIDI_L) {
            prev_strong = 1;
        } else if (types[index] == QWU_BIDI_R) {
            prev_strong = 2;
        } else if (types[index] == QWU_BIDI_EN && prev_strong == 1) {
            types[index] = QWU_BIDI_L;
        }
    }
    if (bracket_pairs) {
        qws_n0_brackets(types, count, base, clusters, pairs);
    }
    /* N1/N2: neutrals take surrounding strong type (EN/AN count as R) or the
     * paragraph direction at the edges. */
    for (index = 0u; index < count; ++index) {
        int prev;
        int next;
        int resolved;
        if (types[index] != QWU_BIDI_WS && types[index] != QWU_BIDI_ON) {
            continue;
        }
        prev = base != 0 ? 2 : 1;
        {
            size_t back = index;
            while (back > 0u) {
                uint8_t t = types[back - 1u];
                back--;
                if (t == QWU_BIDI_L) {
                    prev = 1;
                    break;
                }
                if (t == QWU_BIDI_R || t == QWU_BIDI_EN || t == QWU_BIDI_AN) {
                    prev = 2;
                    break;
                }
            }
        }
        next = base != 0 ? 2 : 1;
        {
            size_t fwd = index + 1u;
            while (fwd < count) {
                uint8_t t = types[fwd];
                fwd++;
                if (t == QWU_BIDI_L) {
                    next = 1;
                    break;
                }
                if (t == QWU_BIDI_R || t == QWU_BIDI_EN || t == QWU_BIDI_AN) {
                    next = 2;
                    break;
                }
            }
        }
        resolved = prev == next ? prev : (base != 0 ? 2 : 1);
        types[index] = resolved == 1 ? QWU_BIDI_L : QWU_BIDI_R;
    }
    /* I1/I2. */
    for (index = 0u; index < count; ++index) {
        uint8_t t = types[index];
        if (base == 0) {
            if (t == QWU_BIDI_R) levels[index] = 1u;
            else if (t == QWU_BIDI_EN || t == QWU_BIDI_AN) levels[index] = 2u;
            else levels[index] = 0u;
        } else {
            if (t == QWU_BIDI_L || t == QWU_BIDI_EN || t == QWU_BIDI_AN)
                levels[index] = 2u;
            else
                levels[index] = 1u;
        }
    }
    /* L2 reversal from highest level down to 1. */
    for (index = 0u; index < count; ++index) logical[index] = (uint32_t)index;
    {
        uint8_t highest = 0u;
        for (index = 0u; index < count; ++index) {
            if (levels[index] > highest) highest = levels[index];
        }
        if (highest > 0u) {
            int level;
            for (level = (int)highest; level >= 1; --level) {
                size_t pos = 0u;
                while (pos < count) {
                    size_t end;
                    if ((int)levels[logical[pos]] < level) {
                        pos++;
                        continue;
                    }
                    end = pos + 1u;
                    while (end < count && (int)levels[logical[end]] >= level) {
                        end++;
                    }
                    {
                        size_t lo = pos;
                        size_t hi = end;
                        while (lo + 1u < hi) {
                            uint32_t tmp = logical[lo];
                            logical[lo] = logical[hi - 1u];
                            logical[hi - 1u] = tmp;
                            lo++;
                            hi--;
                        }
                    }
                    pos = end;
                }
            }
        }
    }
}

static int qws_cluster_is_prebase_matra(const QwsCluster *cluster) {
    uint32_t index;
    int saw_matra = 0;
    for (index = 0u; index < cluster->scalar_count; ++index) {
        uint32_t cp = cluster->scalars[index];
        if (qwu_is_prebase_matra(cp)) {
            saw_matra = 1;
        } else if (!qwu_is_combining(cp)) {
            return 0;
        }
    }
    return saw_matra;
}

static int qws_cluster_has_indic_base(const QwsCluster *cluster) {
    uint32_t index;
    for (index = 0u; index < cluster->scalar_count; ++index) {
        if (qwu_is_indic_base(cluster->scalars[index])) return 1;
    }
    return 0;
}

static void qws_warn(const QwsOptions *options, QwsWarningCode code,
                     uint32_t cluster_index, uint32_t scalar) {
    if (options != NULL && options->warning_fn != NULL) {
        QwsWarning warning;
        warning.code = code;
        warning.cluster_index = cluster_index;
        warning.scalar = scalar;
        options->warning_fn(options->user_data, &warning);
    }
}

static void qws_indic_reorder(const QwsCluster *clusters, size_t count,
                              uint32_t *logical_run, size_t run_offset,
                              const QwsOptions *options) {
    size_t index;
    for (index = 0u; index < count; ++index) logical_run[index] = (uint32_t)index;
    for (index = 0u; index < count; ++index) {
        size_t pos;
        if (!qws_cluster_is_prebase_matra(&clusters[index])) continue;
        pos = index;
        {
            size_t at;
            for (at = 0u; at < count; ++at) {
                if (logical_run[at] == (uint32_t)index) {
                    pos = at;
                    break;
                }
            }
        }
        if (pos + 1u < count &&
            qws_cluster_has_indic_base(&clusters[logical_run[pos + 1u]])) {
            uint32_t tmp = logical_run[pos];
            logical_run[pos] = logical_run[pos + 1u];
            logical_run[pos + 1u] = tmp;
        } else {
            uint32_t scalar = 0u;
            uint32_t k;
            for (k = 0u; k < clusters[index].scalar_count; ++k) {
                if (qwu_is_prebase_matra(clusters[index].scalars[k])) {
                    scalar = clusters[index].scalars[k];
                    break;
                }
            }
            qws_warn(options, QWS_WARNING_REORDER_UNRESOLVED,
                     (uint32_t)(run_offset + index), scalar);
        }
    }
}

static QwsStatus qws_order_impl(const QwsCluster *clusters, size_t count,
                                const QwsOptions *options,
                                uint32_t *out_logical,
                                QwsDirection *out_direction,
                                uint8_t *out_rtl_flag, uint8_t *scratch,
                                int bracket_pairs, uint32_t *pairs) {
    uint8_t *classes;
    uint8_t *levels;
    size_t run_start;
    size_t index;
    if (options != NULL &&
        (options->struct_size < sizeof(QwsOptions) ||
         options->abi_version != QWS_ABI_VERSION || options->reserved0 != 0u)) {
        return QWS_E_INVALID_ARGUMENT;
    }
    if (count == 0u) return QWS_OK;
    if (count > (size_t)UINT32_MAX) return QWS_E_OVERFLOW;
    if (clusters == NULL || out_logical == NULL || out_direction == NULL ||
        out_rtl_flag == NULL || scratch == NULL) {
        return QWS_E_INVALID_ARGUMENT;
    }
    for (index = 0u; index < count; ++index) {
        if (clusters[index].scalar_count > 0u &&
            clusters[index].scalars == NULL) {
            return QWS_E_INVALID_ARGUMENT;
        }
    }
    classes = scratch;
    levels = scratch + count;
    for (index = 0u; index < count; ++index) {
        out_logical[index] = (uint32_t)index;
        out_direction[index] = QWS_DIRECTION_LTR;
        out_rtl_flag[index] = 0u;
        levels[index] = 0u;
    }
    run_start = 0u;
    for (index = 1u; index <= count; ++index) {
        int split = index == count;
        if (!split) {
            const QwsCluster *prev = &clusters[index - 1u];
            const QwsCluster *cur = &clusters[index];
            double h_prev = qws_hypot(prev->up.dx, prev->up.dy);
            double h_cur = qws_hypot(cur->up.dx, cur->up.dy);
            double height = h_prev > h_cur ? h_prev : h_cur;
            double dot = prev->baseline.dx * cur->baseline.dx +
                         prev->baseline.dy * cur->baseline.dy;
            double perp_x;
            double perp_y;
            double dy;
            double gap;
            if (height < 1e-6) height = 1.0;
            if (dot < 0.999) {
                split = 1;
            } else {
                perp_x = -prev->baseline.dy;
                perp_y = prev->baseline.dx;
                dy = (cur->origin.x - prev->origin.x) * perp_x +
                     (cur->origin.y - prev->origin.y) * perp_y;
                gap = (cur->origin.x - (prev->origin.x + prev->advance.dx)) *
                          prev->baseline.dx +
                      (cur->origin.y - (prev->origin.y + prev->advance.dy)) *
                          prev->baseline.dy;
                if (fabs(dy) > 0.5 * height || gap > 3.0 * height ||
                    gap < -3.0 * height) {
                    split = 1;
                }
            }
        }
        if (!split) continue;
        {
            size_t run_count = index - run_start;
            int has_indic = 0;
            int has_rtl = 0;
            size_t k;
            for (k = 0u; k < run_count; ++k) {
                classes[run_start + k] = qws_cluster_class(
                    &clusters[run_start + k], &has_indic, &has_rtl);
            }
            if (has_rtl && has_indic) {
                qws_warn(options, QWS_WARNING_MIXED_REORDER,
                         (uint32_t)run_start, 0u);
                has_indic = 0;
            }
            if (has_rtl) {
                qws_bidi_resolve(&classes[run_start], run_count,
                                 &levels[run_start],
                                 &out_logical[run_start],
                                 &clusters[run_start], bracket_pairs, pairs);
                for (k = 0u; k < run_count; ++k) {
                    uint8_t lev = levels[run_start + k];
                    uint8_t rtl = (uint8_t)(lev & 1u);
                    out_direction[run_start + k] =
                        rtl ? QWS_DIRECTION_RTL : QWS_DIRECTION_LTR;
                    out_rtl_flag[run_start + k] = rtl;
                    out_logical[run_start + k] += (uint32_t)run_start;
                }
            } else if (has_indic) {
                qws_indic_reorder(&clusters[run_start], run_count,
                                  &out_logical[run_start], run_start, options);
                for (k = 0u; k < run_count; ++k) {
                    out_logical[run_start + k] += (uint32_t)run_start;
                    out_direction[run_start + k] = QWS_DIRECTION_LTR;
                    out_rtl_flag[run_start + k] = 0u;
                }
            } else {
                for (k = 0u; k < run_count; ++k) {
                    out_logical[run_start + k] = (uint32_t)(run_start + k);
                    out_direction[run_start + k] = QWS_DIRECTION_LTR;
                    out_rtl_flag[run_start + k] = 0u;
                }
            }
        }
        run_start = index;
    }
    return QWS_OK;
}

QwsStatus qws_order_clusters(const QwsCluster *clusters, size_t count,
                             const QwsOptions *options, uint32_t *out_logical,
                             QwsDirection *out_direction,
                             uint8_t *out_rtl_flag, uint8_t *scratch) {
    return qws_order_impl(clusters, count, options, out_logical, out_direction,
                          out_rtl_flag, scratch, 0, NULL);
}

QwsStatus qws_order_clusters_brackets(const QwsCluster *clusters, size_t count,
                                      const QwsOptions *options,
                                      uint32_t *out_logical,
                                      QwsDirection *out_direction,
                                      uint8_t *out_rtl_flag, uint8_t *scratch,
                                      size_t scratch_size) {
    size_t pair_offset;
    size_t needed;
    if (options != NULL &&
        (options->struct_size < sizeof(QwsOptions) ||
         options->abi_version != QWS_ABI_VERSION ||
         options->reserved0 != 0u)) {
        return QWS_E_INVALID_ARGUMENT;
    }
    if (count == 0u) return QWS_OK;
    if (count > (size_t)UINT32_MAX) return QWS_E_OVERFLOW;
    if (count > SIZE_MAX / 6u) return QWS_E_OVERFLOW;
    if (scratch == NULL) {
        return QWS_E_INVALID_ARGUMENT;
    }
    /* classes and levels are byte arrays; the (open, close) pairs that follow
     * need uint32_t alignment regardless of the alignment of scratch. */
    {
        uintptr_t raw = (uintptr_t)scratch + 2u * count;
        raw = (raw + 3u) & ~(uintptr_t)3u;
        pair_offset = (size_t)(raw - (uintptr_t)scratch);
    }
    needed = pair_offset + 8u * (count / 2u);
    if (scratch_size < needed) {
        return QWS_E_INVALID_ARGUMENT;
    }
    return qws_order_impl(clusters, count, options, out_logical,
                          out_direction, out_rtl_flag, scratch, 1,
                          (uint32_t *)(void *)(scratch + pair_offset));
}

QwsStatus qws_mirror_scalars(const uint32_t *scalars,
                             const uint8_t *rtl_flags, size_t count,
                             uint32_t *out_scalars) {
    size_t i;
    if (count == 0u) {
        return QWS_OK;
    }
    if (scalars == NULL || out_scalars == NULL) {
        return QWS_E_INVALID_ARGUMENT;
    }
    for (i = 0u; i < count; ++i) {
        uint32_t scalar = scalars[i];
        if (rtl_flags != NULL && rtl_flags[i] != 0u) {
            scalar = qwu_bidi_mirror(scalar);
        }
        out_scalars[i] = scalar;
    }
    return QWS_OK;
}

QwsStatus qws_mirror_clusters(const QwsCluster *clusters, size_t count,
                              const uint8_t *rtl_flags, uint32_t *out_scalars,
                              size_t out_count) {
    size_t i, j;
    size_t total = 0u;
    size_t offset = 0u;
    if (count > 0u && clusters == NULL) {
        return QWS_E_INVALID_ARGUMENT;
    }
    for (i = 0u; i < count; ++i) {
        size_t n = clusters[i].scalar_count;
        if (n > 0u && clusters[i].scalars == NULL) {
            return QWS_E_INVALID_ARGUMENT;
        }
        if (n > SIZE_MAX - total) {
            return QWS_E_OVERFLOW;
        }
        total += n;
    }
    if (total != out_count) {
        return QWS_E_INVALID_ARGUMENT;
    }
    if (total == 0u) {
        return QWS_OK;
    }
    if (out_scalars == NULL) {
        return QWS_E_INVALID_ARGUMENT;
    }
    for (i = 0u; i < count; ++i) {
        size_t n = clusters[i].scalar_count;
        const uint32_t *source = clusters[i].scalars;
        int mirror = rtl_flags != NULL && rtl_flags[i] != 0u;
        for (j = 0u; j < n; ++j) {
            uint32_t scalar = source[j];
            if (mirror) scalar = qwu_bidi_mirror(scalar);
            out_scalars[offset + j] = scalar;
        }
        offset += n;
    }
    return QWS_OK;
}

int qws_cluster_has_attached_mark(const QwsCluster *cluster) {
    uint32_t index;

    if (cluster == NULL || cluster->scalars == NULL ||
        cluster->scalar_count == 0u) {
        return 0;
    }
    for (index = 0u; index < cluster->scalar_count; ++index) {
        switch (qwu_grapheme_cluster_break(cluster->scalars[index])) {
        case QWU_GCB_EXTEND:
        case QWU_GCB_ZWJ:
        case QWU_GCB_SPACING_MARK:
            return 1;
        default:
            break;
        }
    }
    return 0;
}

size_t qws_reset_trailing_whitespace(const QwsCluster *clusters, size_t count,
                                     uint8_t *rtl_flags) {
    return qws_reset_trailing_whitespace_level(clusters, count, rtl_flags, 0u);
}

size_t qws_reset_trailing_whitespace_level(const QwsCluster *clusters,
                                           size_t count,
                                           uint8_t *rtl_flags,
                                           uint8_t paragraph_rtl) {
    size_t changed = 0u;
    size_t i = count;
    if (rtl_flags == NULL) return 0u;
    if (count > 0u && clusters == NULL) return 0u;
    while (i > 0u && clusters[i - 1u].is_whitespace != 0) {
        --i;
        if (rtl_flags[i] != paragraph_rtl) {
            rtl_flags[i] = paragraph_rtl;
            changed++;
        }
    }
    return changed;
}

/* Only merge complete singleton graphemes. A following mark belongs to its
 * base and must never be swallowed by a substitution. */
static uint32_t qws_ligature(const uint32_t *s, size_t n) {
    if (n == 3u && s[0] == 'f' && s[1] == 'f') {
        if (s[2] == 'i') return 0xFB03u;
        if (s[2] == 'l') return 0xFB04u;
    }
    if (n == 2u && s[0] == 'f') {
        if (s[1] == 'f') return 0xFB00u;
        if (s[1] == 'i') return 0xFB01u;
        if (s[1] == 'l') return 0xFB02u;
    }
    return 0;
}

QwsStatus qws_shape_run(const uint32_t *scalars, size_t count,
                         QwsGlyphLookup lookup, void *user,
                         QwsShapeWork work, QwsGlyph *out,
                         size_t *out_count) {
    size_t i, boundary_count, n = 0u, written = 0u;
    int has_indic = 0, has_rtl = 0;
    uint8_t *types = (uint8_t *)work.words;
    uint8_t *levels;
    if (!out_count) return QWS_E_INVALID_ARGUMENT;
    *out_count = 0u;
    if (!count) return QWS_OK;
    if (count > UINT32_MAX || count > SIZE_MAX / sizeof(QwsCluster))
        return QWS_E_OVERFLOW;
    if (!scalars || !lookup || !out || !work.boundaries || !work.order ||
        !work.clusters || !work.words) return QWS_E_INVALID_ARGUMENT;
    for (i = 0u; i < count; ++i)
        if (!qwu_is_scalar_value(scalars[i])) return QWS_E_INVALID_ARGUMENT;
    boundary_count = qwu_grapheme_boundaries(scalars, count, work.boundaries,
                                               count + 1u);
    levels = types + count;
    for (i = 0u; i + 1u < boundary_count;) {
        size_t start = work.boundaries[i], span = 1u, k;
        QwsCluster *cluster = work.clusters + n;
        const uint32_t *s = scalars + start;
        for (k = 3u; k > 1u; --k) {
            uint16_t advance = 0u;
            uint32_t lig;
            if (k >= boundary_count - i ||
                work.boundaries[i + k] - start != k) continue;
            lig = qws_ligature(s, k);
            if (lig && lookup(user, lig, &advance)) {
                span = k;
                break;
            }
        }
        i += span;
        cluster->scalars = s;
        cluster->scalar_count = (uint32_t)(work.boundaries[i] - start);
        cluster->is_whitespace = qwu_bidi_class(*s) == QWU_BIDI_WS;
        types[n] = qws_cluster_class(cluster, &has_indic, &has_rtl);
        levels[n] = 0;
        work.order[n] = (uint32_t)n;
        ++n;
    }
    /* The first count words hold types and levels, the next count words
     * hold at most floor(n/2) pairs of bracket indices. */
    if (has_rtl)
        qws_bidi_resolve(types, n, levels, work.order, work.clusters, 1,
                         work.words + count);
    for (i = 0u; i < n; ++i) {
        size_t pos = work.order[i];
        const QwsCluster *cluster = work.clusters + pos;
        const uint32_t *s = cluster->scalars;
        uint32_t len = cluster->scalar_count, j;
        uint8_t rtl = (uint8_t)(levels[pos] & 1u);
        uint32_t lig = qws_ligature(s, len);
        int prebase = len == 2u && qwu_is_indic_base(s[0]) &&
                      qwu_is_prebase_matra(s[1]);
        for (j = 0u; j < len; ++j) {
            uint32_t cp = s[prebase ? 1u - j : j];
            QwsGlyph glyph = {0};
            glyph.source_first = (uint32_t)(s - scalars);
            glyph.source_count = len;
            glyph.rtl = rtl;
            glyph.scalar = lig ? lig : (rtl ? qwu_bidi_mirror(cp) : cp);
            glyph.gid = lookup(user, glyph.scalar, &glyph.advance);
            if (!glyph.gid && glyph.scalar != cp) {
                lig = 0u;
                glyph.scalar = cp;
                glyph.gid = lookup(user, cp, &glyph.advance);
            }
            if (!glyph.gid) glyph.advance = 0;
            out[written++] = glyph;
            if (lig) break;
        }
    }
    *out_count = written;
    return QWS_OK;
}

#include "opentype.h"
#include "contextual.h"
