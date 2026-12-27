/* Arabic Presentation Forms A/B, indexed by Unicode compatibility
 * decomposition (isolated, final, initial, medial). No font-specific IDs. */
typedef struct QwsJoining {
    uint32_t base, form[4];
} QwsJoining;

static const QwsJoining qws_joining[] = {
    {0x0621, {0xFE80, 0, 0, 0}},
    {0x0622, {0xFE81, 0xFE82, 0, 0}},
    {0x0623, {0xFE83, 0xFE84, 0, 0}},
    {0x0624, {0xFE85, 0xFE86, 0, 0}},
    {0x0625, {0xFE87, 0xFE88, 0, 0}},
    {0x0626, {0xFE89, 0xFE8A, 0xFE8B, 0xFE8C}},
    {0x0627, {0xFE8D, 0xFE8E, 0, 0}},
    {0x0628, {0xFE8F, 0xFE90, 0xFE91, 0xFE92}},
    {0x0629, {0xFE93, 0xFE94, 0, 0}},
    {0x062A, {0xFE95, 0xFE96, 0xFE97, 0xFE98}},
    {0x062B, {0xFE99, 0xFE9A, 0xFE9B, 0xFE9C}},
    {0x062C, {0xFE9D, 0xFE9E, 0xFE9F, 0xFEA0}},
    {0x062D, {0xFEA1, 0xFEA2, 0xFEA3, 0xFEA4}},
    {0x062E, {0xFEA5, 0xFEA6, 0xFEA7, 0xFEA8}},
    {0x062F, {0xFEA9, 0xFEAA, 0, 0}},
    {0x0630, {0xFEAB, 0xFEAC, 0, 0}},
    {0x0631, {0xFEAD, 0xFEAE, 0, 0}},
    {0x0632, {0xFEAF, 0xFEB0, 0, 0}},
    {0x0633, {0xFEB1, 0xFEB2, 0xFEB3, 0xFEB4}},
    {0x0634, {0xFEB5, 0xFEB6, 0xFEB7, 0xFEB8}},
    {0x0635, {0xFEB9, 0xFEBA, 0xFEBB, 0xFEBC}},
    {0x0636, {0xFEBD, 0xFEBE, 0xFEBF, 0xFEC0}},
    {0x0637, {0xFEC1, 0xFEC2, 0xFEC3, 0xFEC4}},
    {0x0638, {0xFEC5, 0xFEC6, 0xFEC7, 0xFEC8}},
    {0x0639, {0xFEC9, 0xFECA, 0xFECB, 0xFECC}},
    {0x063A, {0xFECD, 0xFECE, 0xFECF, 0xFED0}},
    {0x0641, {0xFED1, 0xFED2, 0xFED3, 0xFED4}},
    {0x0642, {0xFED5, 0xFED6, 0xFED7, 0xFED8}},
    {0x0643, {0xFED9, 0xFEDA, 0xFEDB, 0xFEDC}},
    {0x0644, {0xFEDD, 0xFEDE, 0xFEDF, 0xFEE0}},
    {0x0645, {0xFEE1, 0xFEE2, 0xFEE3, 0xFEE4}},
    {0x0646, {0xFEE5, 0xFEE6, 0xFEE7, 0xFEE8}},
    {0x0647, {0xFEE9, 0xFEEA, 0xFEEB, 0xFEEC}},
    {0x0648, {0xFEED, 0xFEEE, 0, 0}},
    {0x0649, {0xFEEF, 0xFEF0, 0xFBE8, 0xFBE9}},
    {0x064A, {0xFEF1, 0xFEF2, 0xFEF3, 0xFEF4}},
    {0x0671, {0xFB50, 0xFB51, 0, 0}},
    {0x0677, {0xFBDD, 0, 0, 0}},
    {0x0679, {0xFB66, 0xFB67, 0xFB68, 0xFB69}},
    {0x067A, {0xFB5E, 0xFB5F, 0xFB60, 0xFB61}},
    {0x067B, {0xFB52, 0xFB53, 0xFB54, 0xFB55}},
    {0x067E, {0xFB56, 0xFB57, 0xFB58, 0xFB59}},
    {0x067F, {0xFB62, 0xFB63, 0xFB64, 0xFB65}},
    {0x0680, {0xFB5A, 0xFB5B, 0xFB5C, 0xFB5D}},
    {0x0683, {0xFB76, 0xFB77, 0xFB78, 0xFB79}},
    {0x0684, {0xFB72, 0xFB73, 0xFB74, 0xFB75}},
    {0x0686, {0xFB7A, 0xFB7B, 0xFB7C, 0xFB7D}},
    {0x0687, {0xFB7E, 0xFB7F, 0xFB80, 0xFB81}},
    {0x0688, {0xFB88, 0xFB89, 0, 0}},
    {0x068C, {0xFB84, 0xFB85, 0, 0}},
    {0x068D, {0xFB82, 0xFB83, 0, 0}},
    {0x068E, {0xFB86, 0xFB87, 0, 0}},
    {0x0691, {0xFB8C, 0xFB8D, 0, 0}},
    {0x0698, {0xFB8A, 0xFB8B, 0, 0}},
    {0x06A4, {0xFB6A, 0xFB6B, 0xFB6C, 0xFB6D}},
    {0x06A6, {0xFB6E, 0xFB6F, 0xFB70, 0xFB71}},
    {0x06A9, {0xFB8E, 0xFB8F, 0xFB90, 0xFB91}},
    {0x06AD, {0xFBD3, 0xFBD4, 0xFBD5, 0xFBD6}},
    {0x06AF, {0xFB92, 0xFB93, 0xFB94, 0xFB95}},
    {0x06B1, {0xFB9A, 0xFB9B, 0xFB9C, 0xFB9D}},
    {0x06B3, {0xFB96, 0xFB97, 0xFB98, 0xFB99}},
    {0x06BA, {0xFB9E, 0xFB9F, 0, 0}},
    {0x06BB, {0xFBA0, 0xFBA1, 0xFBA2, 0xFBA3}},
    {0x06BE, {0xFBAA, 0xFBAB, 0xFBAC, 0xFBAD}},
    {0x06C0, {0xFBA4, 0xFBA5, 0, 0}},
    {0x06C1, {0xFBA6, 0xFBA7, 0xFBA8, 0xFBA9}},
    {0x06C5, {0xFBE0, 0xFBE1, 0, 0}},
    {0x06C6, {0xFBD9, 0xFBDA, 0, 0}},
    {0x06C7, {0xFBD7, 0xFBD8, 0, 0}},
    {0x06C8, {0xFBDB, 0xFBDC, 0, 0}},
    {0x06C9, {0xFBE2, 0xFBE3, 0, 0}},
    {0x06CB, {0xFBDE, 0xFBDF, 0, 0}},
    {0x06CC, {0xFBFC, 0xFBFD, 0xFBFE, 0xFBFF}},
    {0x06D0, {0xFBE4, 0xFBE5, 0xFBE6, 0xFBE7}},
    {0x06D2, {0xFBAE, 0xFBAF, 0, 0}},
    {0x06D3, {0xFBB0, 0xFBB1, 0, 0}},
};

static const QwsJoining *qws_letter(uint32_t c) {
    size_t lo = 0, hi = sizeof(qws_joining) / sizeof(qws_joining[0]);
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (qws_joining[mid].base == c) return qws_joining + mid;
        if (qws_joining[mid].base < c) lo = mid + 1;
        else hi = mid;
    }
    return NULL;
}

static int qws_neighbor(const uint32_t *s, size_t count, size_t i, int before) {
    while (before ? i > 0 : i + 1 < count) {
        uint32_t c;
        const QwsJoining *a;
        if (before) --i;
        else ++i;
        c = s[i];
        if (c == 0x200D || c == 0x640) return 1;
        if (qwu_canonical_combining_class(c) != 0) continue;
        a = qws_letter(c);
        return a && a->form[before ? 2 : 1] != 0;
    }
    return 0;
}

static int qws_try_scalar(QwsGlyph *g, uint32_t cp, QwsGlyphLookup lookup, void *user) {
    uint16_t width = 0;
    uint32_t gid = cp ? lookup(user, cp, &width) : 0;
    if (!gid) return 0;
    g->gid = gid;
    g->scalar = cp;
    g->advance = width;
    return 1;
}

static uint32_t qws_lam_alef(uint32_t alef) {
    switch (alef) {
    case 0x622: return 0xFEF5;
    case 0x623: return 0xFEF7;
    case 0x625: return 0xFEF9;
    case 0x627: return 0xFEFB;
    default: return 0;
    }
}

/* Prefer the font's own single substitutions. Some faces intentionally
 * map several joining states to the same outline. */
static int qws_arabic_form(QwsTable font, QwsTable table, QwsGlyph *g,
                           unsigned form, QwsGlyphAdvance advance) {
    static const char *const tags[] = {"isol", "fina", "init", "medi"};
    QwsTable lang = qws_default_lang(qws_at(table, 4), "arab");
    QwsSubst run = {qws_at(table, 8), qws_u16(qws_sfnt(font, "maxp"), 4), g, 1, 1024};
    uint32_t before = g->gid;
    if (!before || !lang.p) return 0;
    if (!qws_feature(&run, qws_at(table, 6), lang, tags[form])) return 0;
    g->advance = advance(font.p, font.size, g->gid);
    return 1;
}

static size_t qws_devanagari(QwsTable font, QwsTable gsub, QwsGlyph *g,
                             size_t n, QwsGlyphAdvance advance) {
    QwsTable lang = qws_default_lang(qws_at(gsub, 4), "dev2");
    QwsTable features = qws_at(gsub, 6);
    QwsSubst run = {qws_at(gsub, 8), qws_u16(qws_sfnt(font, "maxp"), 4), g, n, 8192};
    size_t i;
    if (!lang.p || !run.glyph_count || n > 64) return n;
    for (i = 0; i < n; ++i) if (!g[i].gid) return n;
    qws_feature(&run, features, lang, "nukt");
    qws_feature(&run, features, lang, "akhn");
    if (run.count >= 3 && g[0].scalar == 0x0930 && g[1].scalar == 0x094D &&
        qwu_is_indic_base(g[2].scalar)) {
        QwsSubst prefix = run;
        prefix.count = 2;
        if (qws_feature(&prefix, features, lang, "rphf") && prefix.count == 1) {
            QwsGlyph reph = g[0];
            memmove(g, g + 2, (run.count - 2) * sizeof(*g));
            g[--run.count - 1] = reph;
        }
    }
    for (i = 1; i < run.count; ++i) {
        if (g[i].scalar == 0x093F) {
            QwsGlyph vowel = g[i];
            memmove(g + 1, g, i * sizeof(*g));
            g[0] = vowel;
            break;
        }
    }
    if (run.count > 1 && g[run.count - 1].scalar != 0x094D)
        qws_feature(&run, features, lang, "half");
    qws_feature(&run, features, lang, "cjct");
    qws_feature(&run, features, lang, "pres");
    for (i = 0; i < run.count; ++i)
        g[i].advance = advance(font.p, font.size, g[i].gid);
    return run.count;
}

/* A face may draw lam-alef as a ligature or two contextual forms.
 * The lookups run in logical order, before the final visual reversal. */
static size_t qws_join_pair(QwsTable font, QwsTable table, QwsGlyph *alef,
                            QwsGlyph *lam, int joined, QwsGlyphAdvance advance) {
    QwsGlyph pair[2] = {*lam, *alef};
    QwsTable lang = qws_default_lang(qws_at(table, 4), "arab");
    QwsSubst run = {qws_at(table, 8), qws_u16(qws_sfnt(font, "maxp"), 4), pair, 2, 2048};
    if (!qws_arabic_form(font, table, pair, joined ? 3u : 2u, advance) ||
        !qws_arabic_form(font, table, pair + 1, 1, advance) ||
        !qws_feature(&run, qws_at(table, 6), lang, "rlig")) return 0;
    *alef = pair[run.count - 1];
    alef->advance = advance(font.p, font.size, alef->gid);
    if (run.count == 2) {
        *lam = pair[0];
        lam->advance = advance(font.p, font.size, lam->gid);
    }
    return run.count;
}

QwsStatus qws_shape_truetype_run(const uint32_t *s, size_t count,
                                  QwsGlyphLookup lookup, void *user,
                                  const uint8_t *data, size_t size,
                                  QwsGlyphAdvance advance, QwsShapeWork work,
                                  QwsGlyph *out, size_t *out_count) {
    size_t i = 0, used = 0;
    QwsTable font = {data, size}, gsub = {NULL, 0};
    QwsStatus status;
    if (!out_count) return QWS_E_INVALID_ARGUMENT;
    *out_count = 0;
    if (count && (!data || !size || !advance)) return QWS_E_INVALID_ARGUMENT;
    status = qws_shape_run(s, count, lookup, user, work, out, out_count);
    if (status != QWS_OK || !count) return status;
    gsub = qws_sfnt(font, "GSUB");
    while (i < *out_count) {
        QwsGlyph *g = out + i;
        size_t first = g->source_first, end = i + 1, n, j;
        uint32_t cp = s[first];
        while (end < *out_count && out[end].source_first == first) ++end;
        n = end - i;
        if (cp >= 0x600 && cp <= 0x6FF) {
            const QwsJoining *letter = qws_letter(cp);
            uint32_t pair = qws_lam_alef(cp);
            size_t lam = first, joined_count = 0;
            while (lam && qwu_canonical_combining_class(s[lam - 1])) --lam;
            if (pair && lam && s[lam - 1] == 0x644 && g->source_count == n &&
                end < *out_count && out[end].source_first == lam - 1 &&
                out[end].source_count == first - lam + 1) {
                size_t len = out[end].source_count, total = len + n;
                int joined = qws_neighbor(s, count, lam - 1, 1);
                joined_count = qws_join_pair(font, gsub, g, out + end, joined, advance);
                if (!joined_count && qws_try_scalar(g, pair + (uint32_t)joined, lookup, user))
                    joined_count = 1;
                if (joined_count) {
                    if (joined_count == 1) {
                        memmove(g + n, g + n + 1, (len - 1) * sizeof(*g));
                        n = total - 1;
                        for (j = 0; j < n; ++j) {
                            g[j].source_first = (uint32_t)(lam - 1);
                            g[j].source_count = (uint32_t)total;
                        }
                    } else n += len;
                    end += len;
                }
            }
            if (!joined_count && letter) {
                unsigned form = (letter->form[1] && qws_neighbor(s, count, first, 1)) ? 1u : 0u;
                if (letter->form[2] && qws_neighbor(s, count, first, 0)) form += 2;
                if (!qws_arabic_form(font, gsub, g, form, advance))
                    (void)qws_try_scalar(g, letter->form[form], lookup, user);
            }
            if (g->rtl && n > 1 && joined_count != 2) {
                QwsGlyph base = g[0];
                memmove(g, g + 1, (n - 1) * sizeof(*g));
                g[n - 1] = base;
            }
        } else if (cp >= 0x900 && cp <= 0x97F && n > 1 && gsub.p) {
            n = qws_devanagari(font, gsub, g, n, advance);
        } else if (n > 1 && n <= 8 && g->source_count == n) {
            uint32_t norm[32];
            if (qwu_nfc_normalize(s + first, n, norm, 32) == 1 &&
                qws_try_scalar(g, norm[0], lookup, user)) n = 1;
        }
        /* A join control may be isolated or attached to any script. Its
         * diagnostic outline must never be painted as ordinary text. */
        for (j = 0; j < n; ++j) {
            if (qwu_is_join_control(g[j].scalar)) {
                g[j].gid = lookup(user, ' ', &g[j].advance);
                g[j].advance = 0;
            }
        }
        if (used != i) memmove(out + used, g, n * sizeof(*g));
        used += n;
        i = end;
    }
    *out_count = used;
    return QWS_OK;
}
