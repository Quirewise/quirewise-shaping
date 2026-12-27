# API contract

## Types

- `QwsCluster`: borrowed Unicode scalars of one painted cluster, page-space
  `origin`, `baseline`, `advance`, `up`, and `is_whitespace`.
- `QwsDirection`: `LTR=1`, `RTL=2`.
- `QwsWarning`: `{code, cluster_index, scalar}`. Codes:
  `REORDER_UNRESOLVED=1` (Indic sign not directly before a base; reports the
  first pre-base scalar), `MIXED_REORDER=2` (run mixes RTL and Indic; only
  bidi ordering is applied and the run-start cluster is reported).
- `QwsOptions`: `struct_size`, `abi_version=1`, `reserved0=0`, optional
  warning callback and user data. Use `QWS_OPTIONS_INIT`.

## `qws_order_clusters`

```c
QwsStatus qws_order_clusters(const QwsCluster *clusters, size_t count,
                             const QwsOptions *options,
                             uint32_t *out_logical,
                             QwsDirection *out_direction,
                             uint8_t *out_rtl_flag, uint8_t *scratch);
```

Inputs are painted order. Outputs are caller-owned arrays of `count`
elements; `scratch` must point to at least `2*count` writable bytes and must
not alias the outputs. Arrays may alias each other only if the caller accepts
the resulting overwrite; normal usage keeps them separate. The function
validates all pointers/options before writing. `count==0` accepts null arrays
and returns `QWS_OK`; `count>UINT32_MAX` returns `QWS_E_OVERFLOW`; invalid
arguments return `QWS_E_INVALID_ARGUMENT`.

`out_logical` is a permutation: for each reading position it holds the input
painted-cluster index. `out_direction[c]` is the resolved direction of input
cluster `c`; `out_rtl_flag[c]` is 1 for odd resolved level (RTL).

No dynamic allocation occurs. Unicode scalar classification comes from
`QuirewiseUnicode`; no external libraries except libm are linked.

## `qws_order_clusters_brackets`

```c
QwsStatus qws_order_clusters_brackets(const QwsCluster *clusters,
                                      size_t count, const QwsOptions *options,
                                      uint32_t *out_logical,
                                      QwsDirection *out_direction,
                                      uint8_t *out_rtl_flag, uint8_t *scratch,
                                      size_t scratch_size);
```

The same contract, validation, outputs, warnings and return values as
`qws_order_clusters`, plus UAX #9 **N0 paired-bracket resolution**. A cluster
counts as a bracket only when it holds exactly one scalar whose
`Bidi_Paired_Bracket_Type` (`qwu_bidi_bracket`) is Open or Close; clusters
with several scalars are never brackets. BD16 pairs openings and closings with
a stack of at most 63 openings (further openings are ignored); matching uses
the `Bidi_Paired_Bracket` value under the `U+2329`/`U+3008` and
`U+232A`/`U+3009` canonical equivalences, and a closing that does not match
the stack top is ignored. Pairs are processed in ascending opening position
within each run, EN and AN count as R inside N0, and sos/eos are the run's
first-strong base direction. N0a (embedding strong inside), N0b.1/b.2/b.3
(opposite strong inside with preceding/following context) and N0c (no strong
inside: leave for N1/N2) are implemented. Run splitting, W7, N1/N2, I1/I2, L2,
the Indic reorder and warnings are otherwise identical; `qws_order_clusters`
itself does not apply N0 and keeps its previous output.

`scratch_size` must cover the `2*count` byte classes/levels prefix plus, at a
4-byte aligned address after it, `count/2` `(open, close)` pairs of
`uint32_t` (8 bytes each): `((uintptr_t)(scratch + 2*count) rounded up to 4)
- scratch + 8*(count/2)` bytes. The pair area is aligned internally, so
`scratch` itself need not be aligned. A NULL `scratch` or a smaller
`scratch_size` returns `QWS_E_INVALID_ARGUMENT`; `count==0` returns `QWS_OK`;
`count>UINT32_MAX` or `count>SIZE_MAX/6` returns `QWS_E_OVERFLOW`. No dynamic
allocation occurs in this entry point either. Limitations: single level-0 run
model only (no explicit embeddings/isolates/overrides), no NSM-after-bracket
propagation, no L1 trailing whitespace, no bracket mirroring/glyph shaping in
the ordering entry points; optional L4 scalar mirroring is provided separately
by `qws_mirror_scalars`.

## Optional L4 scalar mirroring

`QwsStatus qws_mirror_scalars(const uint32_t *scalars, const uint8_t *rtl_flags,
size_t count, uint32_t *out_scalars)` writes `out_scalars[i] =
qwu_bidi_mirror(scalars[i])` when `rtl_flags` is non-NULL and
`rtl_flags[i] != 0`, otherwise copies `scalars[i]` unchanged. Order and
cluster boundaries are untouched; neither ordering entry point calls it.
`rtl_flags == NULL` means a plain copy; `out_scalars` may equal `scalars`
(in place); `rtl_flags` has `count` bytes and must not overlap
`out_scalars`. `count == 0` accepts NULL arrays and returns `QWS_OK`;
otherwise NULL `scalars` or `out_scalars` returns `QWS_E_INVALID_ARGUMENT`
without writing. No allocation. A caller typically passes the uniform
per-cluster flag from `qws_order_clusters()` for each scalar of that cluster,
or calls once per cluster with its `scalar_count` slice. Mirroring only
remaps `Bidi_Mirrored` scalars to their `Bidi_Mirroring_Glyph`; it performs
no glyph substitution, ligature, reordering or font selection.

## Run rules (extracted behavior)

- New run when baseline dot product `< 0.999`, height `< 1e-6` falls back to
  1.0, perpendicular offset `> 0.5*height`, or advance gap outside
  `±3*height`.
- Cluster class: first strong L/R scalar wins; otherwise EN, AN, WS (when
  whitespace flag or all scalars whitespace), else ON.
- For runs with RTL clusters: base direction is first strong cluster;
  W7 converts EN after L to L; N1/N2 resolve WS/ON from surrounding strong
  types (EN/AN act as R); I1/I2 assign levels; L2 reverses from highest level
  down to 1. Direction is the parity of the resolved level.
- Otherwise, if Indic clusters exist: a pre-base vowel-sign cluster directly
  before an Indic base cluster swaps once with it; other signs report
  unresolved and stay in order.
- RTL+Indic run: emit mixed warning, run bidi only.

Known inherited limits: this is not a full UAX #9 implementation (no explicit
controls/L1; N0 only in `qws_order_clusters_brackets`) and not a glyph
shaping/font layout engine. L2 reverses the order of mirrored scalars as any
other scalar; `qws_mirror_scalars` only replaces scalar values.

## Forward glyph runs

`qws_shape_run` converts one logical UTF-32 run to horizontal glyphs in visual
order. The caller supplies a deterministic glyph and advance lookup for one
face. Return zero for missing coverage. The shaper groups extended grapheme
clusters, substitutes supported ff/fi/fl/ffi/ffl presentation forms longest
first, moves the pre-base vowel sign before a single Indic base, and applies
the documented first-strong bidi subset with paired brackets and mirroring.
A missing mirrored glyph falls back to its original scalar. Missing source
glyphs have zero ID and advance. Each `QwsGlyph` carries its logical scalar
range, chosen scalar, direction parity, glyph ID and advance in 1/1000 em.
There is no GSUB/GPOS interpretation, Arabic joining, mark positioning or
explicit embedding/isolate support.

The additional `qws_shape_truetype_run` entry point accepts an SFNT byte span,
the same scalar lookup, and a glyph-advance callback for the same face. It
keeps original scalar ranges when composing a grapheme to one NFC scalar,
joining Arabic letters or forming a lam-alef pair. It prefers the face's
Arabic single substitutions and falls back to mapped presentation forms.
For Devanagari it consults the default `dev2` language system, moves the
short i sign within its cluster and applies a bounded subset of nukt, akhn,
half, cjct and pres. Supported lookups include single substitutions,
ligatures and format 3 chaining with one input and one nested single
substitution, including extension wrappers. Other lookups are ignored.
This is partial support. It does not interpret GPOS or all lookup flags,
shape across clusters in Indic scripts, or position marks. The Devanagari
pass is limited to 64 glyphs per cluster. No font or callback is retained.

For n scalars, pass n output slots and disjoint `QwsShapeWork` arrays of n+1
size_t boundaries, n QwsCluster records, n uint32_t indices and 2n uint32_t
words. The returned count is at most n. Empty input requires only out_count.
Invalid pointers or non-scalar input yield QWS_E_INVALID_ARGUMENT. Inputs
exceeding the index or object-size limit yield QWS_E_OVERFLOW. On failure,
the count is zero if supplied. No memory is allocated or retained.
