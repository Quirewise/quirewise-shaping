# Quirewise Shaping

Version 0.1.0 / ABI 1 · Apache-2.0 · C11 · depends only on [Quirewise Unicode](https://github.com/Quirewise/quirewise-unicode) and libm.

`quirewise_shaping` owns deterministic **logical order** for painted glyph
clusters: line-run segmentation, the documented UAX #9 subset, and the Indic
pre-base vowel-sign move extracted from the PDF complex-text producer.

- `qws_shape_run` maps logical text to horizontal glyphs with source ranges,
  caller-supplied advances, basic Latin ligatures, Indic pre-base placement
  and bidirectional cluster order. See [docs/API.md](docs/API.md).
- The additional font-backed run API accepts a borrowed TrueType face.
  It supports canonical composition, Arabic joining and a bounded subset
  of Devanagari substitutions. See the API notes for lookup limits.
- Public header: `include/quirewise/shaping/shaping.h`; target
  `Quirewise::Shaping`; library `quirewise_shaping`.
- No PDF/core types, allocator, report object or global state. All buffers
  (including the caller-owned `2*count` byte scratch) are supplied by the
  caller; successful/failed calls perform no internal allocation.
- Warnings are explicit callback records (`mixed RTL+Indic run`,
  `unresolved pre-base vowel sign`). Unresolved input stays in paint order.
- Directions are LTR/RTL only. `qws_order_clusters_brackets` is the same
  ordering plus UAX #9 N0 paired-bracket resolution (single-scalar bracket
  clusters, BD16 stack of 63, canonical equivalence for U+2329/U+232A,
  N0a/N0b/N0c) using the Unicode library's BidiBrackets lookup; it needs a
  larger caller-owned scratch (`2*count` bytes plus aligned `count/2`
  uint32 pairs) and `qws_order_clusters` keeps its previous output.
  Explicit bidi embeddings/isolates, L1 trailing whitespace, NSM-after-bracket
  propagation, glyph substitution and font metrics are outside the
  painted-cluster ordering functions. `qws_mirror_scalars` is an optional UAX #9 L4 scalar-mirroring
  helper the caller applies with the resolved rtl flags; it does not reorder
  or shape. `qws_mirror_clusters` applies the same mirroring across a whole
  cluster array with one uniform rtl flag per cluster, flattening the
  clusters' scalars in input order into a caller buffer (validated before
  any write). `qws_reset_trailing_whitespace` is an optional UAX #9 L1
  helper for one already-ordered line: it clears non-zero rtl flags of
  trailing `is_whitespace` clusters to 0 and returns how many changed;
  `qws_reset_trailing_whitespace_level` takes the paragraph flag explicitly
  (0 LTR, non-zero RTL) and writes it to the trailing whitespace flags. See
  [docs/API.md](docs/API.md).
  `qws_cluster_has_attached_mark` is the first consumer of the Unicode
  library's `Grapheme_Cluster_Break` query: it returns 1 when any scalar in
  a cluster has GCB value Extend, ZWJ or SpacingMark (e.g. U+0300, U+200C,
  U+200D, U+093E), 0 for Regional_Indicator pairs, Hangul L+LVT, unknown
  scalars, NULL/empty clusters. It only inspects cluster scalars; it does
  not form or reorder clusters.

```sh
git clone https://github.com/Quirewise/quirewise-unicode.git ../quirewise-unicode
cmake -S . -B build-shaping \
  -DQUIREWISE_UNICODE_SOURCE_DIR=../quirewise-unicode \
  -DQUIREWISE_SHAPING_WARNINGS_AS_ERRORS=ON
cmake --build build-shaping
ctest --test-dir build-shaping --output-on-failure
```

Installed consumers use `find_package(QuirewiseShaping CONFIG REQUIRED)`;
the package config resolves `QuirewiseUnicode` as a dependency.

## Attribution

Quirewise Shaping is licensed under [Apache-2.0](LICENSE). Earlier Quirewise code retains the following notice.

```text
MIT License

Copyright (c) 2026 Quirewise contributors

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```
