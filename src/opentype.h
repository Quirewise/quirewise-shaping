/* Read-only OpenType substitution views. All offsets are relative to the
 * table that owns them. Unknown formats leave the input sequence alone. */
typedef struct QwsTable {
    const uint8_t *p;
    size_t size;
} QwsTable;

static QwsTable qws_slice(QwsTable t, size_t off, size_t len) {
    QwsTable empty = {NULL, 0};
    if (!off || off > t.size || !len || len > t.size - off) return empty;
    t.p += off;
    t.size = len;
    return t;
}

static unsigned qws_u16(QwsTable t, size_t off) {
    if (off >= t.size || t.size - off < 2) return 0;
    return ((unsigned)t.p[off] << 8) | t.p[off + 1];
}

static uint32_t qws_u32(QwsTable t, size_t off) {
    return ((uint32_t)qws_u16(t, off) << 16) | qws_u16(t, off + 2);
}

static QwsTable qws_sub(QwsTable t, size_t off) {
    return qws_slice(t, off, off < t.size ? t.size - off : 0);
}

static QwsTable qws_at(QwsTable t, size_t field) {
    return qws_sub(t, qws_u16(t, field));
}

static QwsTable qws_sfnt(QwsTable font, const char tag[4]) {
    unsigned i, n = qws_u16(font, 4);
    QwsTable empty = {NULL, 0};
    if (font.size < 12u + n * 16u) return empty;
    for (i = 0; i < n; ++i) {
        size_t off = 12u + i * 16u;
        if (!memcmp(font.p + off, tag, 4))
            return qws_slice(font, qws_u32(font, off + 8), qws_u32(font, off + 12));
    }
    return empty;
}

static int qws_coverage(QwsTable t, uint32_t gid) {
    unsigned fmt = qws_u16(t, 0), lo = 0, hi = qws_u16(t, 2);
    unsigned step = fmt == 1 ? 2u : 6u;
    if (!gid || (fmt != 1 && fmt != 2) || t.size < 4 + hi * step) return -1;
    while (lo < hi) {
        unsigned mid = lo + (hi - lo) / 2;
        size_t off = 4 + mid * step;
        unsigned first = qws_u16(t, off);
        if (gid < first) hi = mid;
        else if (fmt == 1 && gid == first) return (int)mid;
        else if (fmt == 2 && gid <= qws_u16(t, off + 2))
            return (int)(qws_u16(t, off + 4) + gid - first);
        else lo = mid + 1;
    }
    return -1;
}

typedef struct QwsSubst {
    QwsTable lookups;
    unsigned glyph_count;
    QwsGlyph *g;
    size_t count;
    unsigned budget;
} QwsSubst;

static int qws_apply(QwsSubst *s, unsigned index, size_t pos, int nested);

static int qws_context(QwsSubst *s, QwsTable t, size_t pos) {
    unsigned j, part, n;
    size_t off = 2;
    if (qws_u16(t, 0) != 3) return 0;
    for (part = 0; part < 3; ++part) {
        n = qws_u16(t, off);
        off += 2;
        if (off + 2u * n > t.size || (part == 1 && n != 1)) return 0;
        for (j = 0; j < n; ++j, off += 2) {
            size_t k;
            if (part == 0 && pos <= j) return 0;
            k = part == 0 ? pos - 1 - j : pos + j + (part == 2 ? 1u : 0u);
            if (k >= s->count || qws_coverage(qws_at(t, off), s->g[k].gid) < 0)
                return 0;
        }
    }
    if (t.size < off + 6 || qws_u16(t, off) != 1 || qws_u16(t, off + 2)) return 0;
    return qws_apply(s, qws_u16(t, off + 4), pos, 1);
}

static int qws_apply(QwsSubst *s, unsigned index, size_t pos, int nested) {
    unsigned i, n, type;
    QwsTable lookup;
    if (index >= qws_u16(s->lookups, 0) || pos >= s->count || !s->budget) return 0;
    --s->budget;
    lookup = qws_at(s->lookups, 2 + 2 * index);
    type = qws_u16(lookup, 0);
    n = qws_u16(lookup, 4);
    if (lookup.size < 6 + 2 * n) return 0;
    for (i = 0; i < n && s->budget; ++i) {
        QwsTable t = qws_at(lookup, 6 + 2 * i);
        unsigned kind = type, gid = 0, fmt;
        int cov;
        --s->budget;
        if (kind == 7 && qws_u16(t, 0) == 1) {
            kind = qws_u16(t, 2);
            t = qws_sub(t, qws_u32(t, 4));
        }
        if (nested && kind != 1) continue;
        if (kind == 6) {
            if (qws_context(s, t, pos)) return 1;
            continue;
        }
        fmt = qws_u16(t, 0);
        cov = qws_coverage(qws_at(t, 2), s->g[pos].gid);
        if (cov < 0 || t.size < 6) continue;
        if (kind == 1 && fmt == 1)
            gid = (s->g[pos].gid + qws_u16(t, 4)) & 65535u;
        else if (kind == 1 && fmt == 2 && (unsigned)cov < qws_u16(t, 4))
            gid = qws_u16(t, 6u + 2u * (unsigned)cov);
        else if (kind == 4 && fmt == 1 && (unsigned)cov < qws_u16(t, 4)) {
            QwsTable set = qws_at(t, 6u + 2u * (unsigned)cov);
            unsigned j, m = qws_u16(set, 0);
            if (set.size < 2 + 2 * m) continue;
            for (j = 0; j < m && s->budget; ++j) {
                QwsTable lig = qws_at(set, 2 + 2 * j);
                unsigned k, len = qws_u16(lig, 2);
                --s->budget;
                if (len < 2 || len > s->count - pos || lig.size < 2 + 2 * len) continue;
                for (k = 1; k < len; ++k)
                    if (!s->g[pos+k].gid || s->g[pos+k].gid != qws_u16(lig, 2 + 2 * k)) break;
                if (k != len) continue;
                gid = qws_u16(lig, 0);
                if (!gid || gid >= s->glyph_count) continue;
                memmove(s->g + pos + 1, s->g + pos + len,
                        (s->count - pos - len) * sizeof(*s->g));
                s->count -= len - 1;
                break;
            }
        }
        if (gid && gid < s->glyph_count) {
            s->g[pos].gid = gid;
            return 1;
        }
    }
    return 0;
}

static QwsTable qws_default_lang(QwsTable scripts, const char tag[4]) {
    unsigned i, n = qws_u16(scripts, 0);
    QwsTable empty = {NULL, 0};
    if (scripts.size < 2 + 6 * n) return empty;
    for (i = 0; i < n; ++i)
        if (!memcmp(scripts.p + 2 + 6 * i, tag, 4))
            return qws_at(qws_at(scripts, 6 + 6 * i), 0);
    return empty;
}

static int qws_feature(QwsSubst *s, QwsTable features, QwsTable lang,
                        const char tag[4]) {
    unsigned i, n = qws_u16(lang, 4);
    int applied = 0;
    if (lang.size < 6 + 2 * n) return 0;
    for (i = 0; i < n && s->budget; ++i) {
        unsigned index = qws_u16(lang, 6 + 2 * i), j, m;
        size_t off = 2 + 6 * index;
        QwsTable ft;
        --s->budget;
        if (index >= qws_u16(features, 0) || features.size < off + 6 ||
            memcmp(features.p + off, tag, 4)) continue;
        ft = qws_at(features, off + 4);
        m = qws_u16(ft, 2);
        if (ft.size < 4 + 2 * m) continue;
        for (j = 0; j < m && s->budget; ++j) {
            size_t pos;
            unsigned lookup = qws_u16(ft, 4 + 2 * j);
            --s->budget;
            for (pos = 0; pos < s->count && s->budget; ++pos)
                applied |= qws_apply(s, lookup, pos, 0);
        }
    }
    return applied;
}
