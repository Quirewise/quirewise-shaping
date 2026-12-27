/*
 * Quirewise Shaping - deterministic logical ordering for painted clusters.
 *
 * Extracted from the PDF complex-text producer without PDF pointers or
 * allocator/report dependencies. Pure C11; Unicode classification comes from
 * Quirewise::Unicode. The caller owns all buffers, including scratch.
 *
 * Scope: line-run segmentation by baseline/horizontal gap, a UAX #9 subset
 * (first-strong base direction, W7, N1/N2, I1/I2, L2 reversal) and the single
 * Indic pre-base vowel-sign move. Numbers retain LTR order at even level.
 * qws_order_clusters() does not implement explicit bidi controls, bracket
 * pairs, L1 trailing whitespace, ligature shaping or mirroring; unresolved
 * Indic input is reported and left in paint order. qws_order_clusters_brackets()
 * is the same algorithm plus UAX #9 N0 bracket pairs. No glyph is
 * reshaped/mirrored in either entry point; qws_mirror_scalars() is an
 * optional L4 scalar-mirroring helper the caller applies with the resolved
 * per-cluster rtl flags.
 */
#ifndef QUIREWISE_SHAPING_SHAPING_H
#define QUIREWISE_SHAPING_SHAPING_H

#include <stddef.h>
#include <stdint.h>

#if defined(_WIN32) && defined(QUIREWISE_SHAPING_SHARED)
#if defined(QUIREWISE_SHAPING_EXPORTS)
#define QWS_API __declspec(dllexport)
#else
#define QWS_API __declspec(dllimport)
#endif
#elif defined(__GNUC__) && defined(QUIREWISE_SHAPING_SHARED)
#define QWS_API __attribute__((visibility("default")))
#else
#define QWS_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define QWS_VERSION_STRING "0.1.0"
#define QWS_ABI_VERSION 1u

typedef enum QwsStatus {
    QWS_OK = 0,
    QWS_E_INVALID_ARGUMENT = -1,
    QWS_E_OVERFLOW = -2
} QwsStatus;

typedef enum QwsDirection {
    QWS_DIRECTION_LTR = 1,
    QWS_DIRECTION_RTL = 2
} QwsDirection;

typedef enum QwsWarningCode {
    QWS_WARNING_REORDER_UNRESOLVED = 1,
    QWS_WARNING_MIXED_REORDER = 2
} QwsWarningCode;

typedef struct QwsPoint {
    double x;
    double y;
} QwsPoint;

typedef struct QwsVector {
    double dx;
    double dy;
} QwsVector;

/* One painted cluster. `scalars` is borrowed for the duration of the call. */
typedef struct QwsCluster {
    const uint32_t *scalars;
    uint32_t scalar_count;
    QwsPoint origin;       /* pen origin in page space */
    QwsVector baseline;    /* unit-ish text direction */
    QwsVector advance;     /* pen advance in page space */
    QwsVector up;          /* selection-cell height direction */
    int is_whitespace;     /* nonzero when cluster is Unicode whitespace */
} QwsCluster;

/* Warning detail. `cluster_index` is the painted (input) cluster index;
 * `mixed` warnings report the first cluster of the affected run and scalar=0;
 * `unresolved` reports the first pre-base scalar of that cluster. */
typedef struct QwsWarning {
    QwsWarningCode code;
    uint32_t cluster_index;
    uint32_t scalar;
} QwsWarning;

typedef void (*QwsWarningFn)(void *user_data, const QwsWarning *warning);

/* Future-extensible options; zero-initialize with QWS_OPTIONS_INIT or pass
 * NULL for defaults. struct_size must cover this ABI and abi_version==1. */
typedef struct QwsOptions {
    size_t struct_size;
    uint32_t abi_version;
    uint32_t reserved0;
    QwsWarningFn warning_fn;
    void *user_data;
} QwsOptions;

#define QWS_OPTIONS_INIT {sizeof(QwsOptions), QWS_ABI_VERSION, 0u, NULL, NULL}

QWS_API uint32_t qws_abi_version(void);
QWS_API const char *qws_version_string(void);
QWS_API const char *qws_status_name(QwsStatus status);

/* Logical UTF-32 to visual horizontal glyphs, one line in a single face.
 * The callback returns zero for a missing glyph and writes the advance
 * in 1000/em for a mapped glyph. Missing input glyphs stay visible to the
 * caller as gid=0, advance=0. No font data, scratch or results are retained.
 * Each glyph identifies its entire source cluster in logical scalar units. */
typedef uint32_t (*QwsGlyphLookup)(void *user, uint32_t scalar,
                                   uint16_t *advance);
typedef struct QwsGlyph {
    uint32_t gid, scalar;
    uint32_t source_first, source_count;
    uint16_t advance;
    uint8_t rtl;
} QwsGlyph;

/* All arrays are caller-owned and disjoint. For n input scalars supply
 * n output glyphs, n+1 boundaries, n clusters, n indices and 2*n words.
 * Scratch is unspecified on return. Count zero needs only out_count.
 * See docs/API.md for the bounded substitution and bidi rules. */
typedef struct QwsShapeWork {
    size_t *boundaries;
    QwsCluster *clusters;
    uint32_t *order;
    uint32_t *words;
} QwsShapeWork;
QWS_API QwsStatus qws_shape_run(const uint32_t *scalars, size_t count,
                                QwsGlyphLookup lookup, void *user,
                                QwsShapeWork work, QwsGlyph *out,
                                size_t *out_count);

/* Font-backed extension with the same scratch bounds and source ranges.
 * Both callbacks refer to the supplied SFNT face. The advance callback
 * measures substituted glyph IDs in units of 1/1000 em. */
typedef uint16_t (*QwsGlyphAdvance)(const uint8_t *data, size_t size, uint32_t gid);
QWS_API QwsStatus qws_shape_truetype_run(const uint32_t *scalars, size_t count,
                                         QwsGlyphLookup lookup, void *user,
                                         const uint8_t *data, size_t size,
                                         QwsGlyphAdvance advance, QwsShapeWork work,
                                         QwsGlyph *out, size_t *out_count);

/*
 * Orders painted clusters into reading order per line run.
 *
 * Inputs:
 *   clusters[count]       painted order; borrowed, never modified
 *   options               optional QwsOptions (NULL = no warning sink)
 * Outputs (caller-owned, arrays of count elements; may alias nothing else):
 *   out_logical[i]        painted cluster index at reading position i
 *   out_direction[c]      LTR/RTL assigned to cluster c
 *   out_rtl_flag[c]       1 when cluster c has an odd resolved level
 * Scratch:
 *   scratch               2*count bytes, caller-owned, contents unspecified
 *
 * The caller may pass out_logical as its only persistent order array; the
 * function performs no allocation and never calls external code except
 * Unicode classification and the optional warning callback. Validation
 * happens before output writes. count == 0 accepts NULL arrays and returns OK.
 * count > UINT32_MAX returns QWS_E_OVERFLOW. Invalid pointers/options return
 * QWS_E_INVALID_ARGUMENT. Warnings do not change the status.
 */
QWS_API QwsStatus qws_order_clusters(const QwsCluster *clusters, size_t count,
                                     const QwsOptions *options,
                                     uint32_t *out_logical,
                                     QwsDirection *out_direction,
                                     uint8_t *out_rtl_flag,
                                     uint8_t *scratch);

/*
 * Same contract, outputs, validation, scratch prefix and return values as
 * qws_order_clusters(), plus UAX #9 N0 paired-bracket resolution for the
 * strong-bracket cases (a, b.1, b.2, b.3) and "leave for N1/N2" (c).
 *
 * A cluster is a bracket only when it holds exactly one scalar whose
 * Bidi_Paired_Bracket_Type is Open or Close (qwu_bidi_bracket(); clusters
 * with several scalars are never brackets). BD16 pairs them with a stack of
 * at most 63 openings (further openings are ignored), matching openings by
 * their Bidi_Paired_Bracket value under the U+2329/U+3008 and U+232A/U+3009
 * canonical equivalences; a closing that does not match the top of the stack
 * is ignored. Pairs are processed in ascending opening position within each
 * run; EN and AN count as R inside N0; sos/eos are the run's first-strong
 * base direction. The existing run splitting, W7, N1/N2, I1/I2, L2, Indic
 * reorder and warnings are unchanged (qws_order_clusters() itself is not
 * affected by N0). L1 trailing whitespace, NSM-after-bracket handling,
 * explicit embeddings/overrides, nested isolate handling beyond this single
 * level-0 run model, glyph mirroring and shaping are still not implemented.
 *
 * scratch_size must be at least
 *   ((uintptr_t)(scratch + 2*count) rounded up to 4) - scratch + 8*(count/2)
 * bytes: the first 2*count bytes hold classes and levels exactly as in
 * qws_order_clusters(), followed (at a 4-byte aligned address) by up to
 * count/2 (open, close) uint32_t index pairs. A smaller buffer or NULL
 * scratch returns QWS_E_INVALID_ARGUMENT; count==0 returns QWS_OK; count >
 * UINT32_MAX or count > SIZE_MAX/6 returns QWS_E_OVERFLOW.
 */
QWS_API QwsStatus qws_order_clusters_brackets(
    const QwsCluster *clusters, size_t count, const QwsOptions *options,
    uint32_t *out_logical, QwsDirection *out_direction,
    uint8_t *out_rtl_flag, uint8_t *scratch, size_t scratch_size);

/*
 * Optional UAX #9 L4 mirroring helper for already ordered scalar runs.
 *
 * Writes out_scalars[i] = qwu_bidi_mirror(scalars[i]) when rtl_flags is
 * non-NULL and rtl_flags[i] != 0, otherwise scalars[i] unchanged. Order and
 * cluster boundaries are untouched; no reordering, shaping, ligature or
 * glyph substitution is performed and the input arrays are never modified.
 * scalars and out_scalars must be non-NULL when count > 0; out_scalars may
 * equal scalars (in-place, each position is read before it is written).
 * rtl_flags == NULL means "no mirroring" (plain copy). rtl_flags has count
 * bytes and must not overlap out_scalars. count == 0 accepts NULL arrays and
 * returns QWS_OK. Does not allocate; callers usually pass the uniform
 * per-cluster flag from qws_order_clusters() for each scalar of a cluster
 * (or call once per cluster with its scalar_count slice).
 */
QWS_API QwsStatus qws_mirror_scalars(const uint32_t *scalars,
                                     const uint8_t *rtl_flags, size_t count,
                                     uint32_t *out_scalars);

/*
 * Optional UAX #9 L4 mirroring for a whole cluster array, writing the
 * clusters' scalars flattened in input cluster order.
 *
 * For each cluster i, its scalar_count scalars are copied to out_scalars at
 * the running offset; when rtl_flags is non-NULL and rtl_flags[i] != 0 the
 * uniform per-cluster flag mirrors every scalar of that cluster with
 * qwu_bidi_mirror(), otherwise they are copied unchanged (rtl_flags == NULL
 * means a plain copy of all scalars). Cluster order, cluster boundaries and
 * the input scalars are never modified; no shaping/ligature/glyph
 * substitution is performed. out_scalars receives exactly out_count
 * scalars, which must equal the sum of all clusters' scalar_count.
 *
 * Validation happens before any output is written: clusters == NULL with
 * count > 0, a cluster with scalar_count > 0 and scalars == NULL, a total
 * different from out_count, or out_scalars == NULL with a non-zero total
 * returns QWS_E_INVALID_ARGUMENT; a total that overflows size_t returns
 * QWS_E_OVERFLOW. count == 0 with out_count == 0 returns QWS_OK (NULL arrays
 * allowed). rtl_flags has count bytes and must not overlap out_scalars.
 * For a single cluster out_scalars may equal clusters[i].scalars (each
 * position is read before it is written). Does not allocate.
 */
QWS_API QwsStatus qws_mirror_clusters(const QwsCluster *clusters, size_t count,
                                      const uint8_t *rtl_flags,
                                      uint32_t *out_scalars, size_t out_count);

/*
 * Optional UAX #9 L1 post-processing helper for ONE already-ordered line:
 * resets the resolved-direction flags of trailing whitespace clusters to 0
 * (left-to-right / paragraph level assumed). Scans from the end of the line
 * while clusters[i].is_whitespace != 0; the first non-whitespace cluster
 * stops the scan (whitespace earlier in the line is untouched). For each
 * trailing whitespace cluster with rtl_flags[i] != 0 the flag is set to 0.
 * Cluster order, scalars and every other QwsCluster field are unchanged.
 * Returns the number of flags that actually changed (non-zero → zero), so
 * an already-reset run returns 0. rtl_flags == NULL, or clusters == NULL
 * with count > 0, performs no write and returns 0; count == 0 returns 0.
 * It does not classify new whitespace or handle L1's isolate/formatting/
 * segment-separator resets; callers mark whitespace via is_whitespace and
 * apply this per line after qws_order_clusters. Does not allocate.
 */
QWS_API size_t qws_reset_trailing_whitespace(const QwsCluster *clusters,
                                             size_t count, uint8_t *rtl_flags);

/*
 * Generalized form of qws_reset_trailing_whitespace with an explicit
 * paragraph direction flag: scans from the end while
 * clusters[i].is_whitespace != 0 (first non-whitespace stops), and for each
 * trailing whitespace cluster whose rtl_flags[i] != paragraph_rtl writes
 * rtl_flags[i] = paragraph_rtl verbatim (0 = LTR, typically 1 or any
 * non-zero = RTL) and counts the change. Returns the number of flags that
 * actually changed. Non-whitespace flags, whitespace earlier in the line,
 * cluster order/scalars/other fields are untouched. rtl_flags == NULL, or
 * clusters == NULL with count > 0 → no write, return 0; count == 0 → 0.
 * Still assumes the caller resolves the paragraph level and marks
 * whitespace via is_whitespace; no L1 isolate/formatting/segment-separator
 * reset, no classification, no allocation. O(trailing whitespace).
 */
QWS_API size_t qws_reset_trailing_whitespace_level(
    const QwsCluster *clusters, size_t count, uint8_t *rtl_flags,
    uint8_t paragraph_rtl);

/*
 * Returns 1 when any scalar in the cluster has Grapheme_Cluster_Break value
 * Extend, ZWJ or SpacingMark (queried through qwu_grapheme_cluster_break),
 * i.e. a scalar that attaches to the preceding base when clusters are
 * formed; returns 0 otherwise. NULL cluster, NULL scalars or zero
 * scalar_count return 0. Pure inspection; the cluster is not modified.
 */
QWS_API int qws_cluster_has_attached_mark(const QwsCluster *cluster);

#ifdef __cplusplus
}
#endif

#endif /* QUIREWISE_SHAPING_SHAPING_H */
