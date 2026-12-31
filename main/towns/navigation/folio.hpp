// Match the existing city folio at native resolution. The shoulders and
// the thin rail use the actual castings from the 708 x 936 panel.
static Frame folioSource() {
    Frame panel(708, 936);
    FILE *fp = fopen("../assets/folio.rgba", "rb");
    if (!fp || fread(panel.pixels.data(), 4, 708 * 936, fp) != 708 * 936)
        abort();
    fclose(fp);
    return panel;
}
static void journalBed(Frame &out, const Frame &side, int y) {
    // The common spine is dark leather just like the lower half of the folio.
    for (int j = -41; j <= 44; j++)
        for (int i = 20; i <= 1038; i++) {
            Color c = side.point(551.f + abs((i + 79) % 150 - 75), 365.f + (j + 41) * 1.19);
            c.xyz *= .86f + .1f * cos(j * .069f);
            if (j > 38 || j < -37)
                c = rgb(0x301b10);
            out.put(i, y + j, c);
        }
    out.place(side, 20, y - 43, 1019, 9, 113, 250, 592, 259, .97);
    out.place(side, 20, y + 35, 1019, 10, 113, 310, 592, 321, .96);
    // Tiny diamonds at the four binding posts.
    for (int k = 0; k < 4; k++) {
        int x = 227 + 201 * k;
        line(out, x, y - 25, x, y + 25, .8, rgb(0x180d09));
        line(out, x + 1, y - 24, x + 1, y + 24, 1., rgb(0xa67b47, .48));
        roundel(out, x, y, 4);
    }
    for (int j = 0; j < 2; j++) {
        int x = j ? 1021 : 0;
        // Keep the side ornament round even inside the short end return.
        out.place(side, x, y - 29, 38, 58, j ? 639 : 0, 1, j ? 708 : 69, 105, .98);
        for (int v : {-1, 1}) {
            int yy = y + v * 37;
            roundel(out, x + 19, yy, 6.5);
            line(out, x + 19, yy - v * 5, x + 19, y + v * 26, 2.35, rgb(0x855528));
            line(out, x + 18, yy - v * 5, x + 18, y + v * 26, .88, rgb(0xe7c18a));
        }
    }
}
// The bookbinder's die has slightly waisted ends and a rounded shoulder.
static float edgeDistance(float u, float v) {
    float b = fabs(v);
    float x = 87.9f - fabs(u) - 3.45f * max(0.f, 1 - b * b / 805.f);
    float y = 28.85f - b;
    return min(min(x, y), .7071f * (x + y - 4.1f));
}
static Color journalSample(const Frame &side, const Frame &kit, int k, float u, float v, int state) {
    // Continuous cartography runs across the five leaves.
    float x = 161.f + 214 * k + u * 1.052;
    float y = 231.f + v * 1.44;
    Color paper = kit.point(x, y);
    float fx = 296.f + u * 1.06f;
    Color vellum = side.point(fx, 175 + v * 1.37);
    float mix = k == 0 || k == 4 ? .22f : .34f;
    Color c = paper * (1 - mix) + vellum * mix;
    c.w = 1.;
    float edge = edgeDistance(u, v);
    float stain = exp(-max(0.f, edge) * .135);
    c.xyz *= .988f - .037f * v / 29.f - .10f * stain;
    c.xyz += Color{.023, .017, .004, 0}.xyz * (1 - u * u * .00010f);
    if (state == 1)
        c.xyz = c.xyz * 1.055f + Color{.023, .018, .005, 0}.xyz;
    if (state == 2)
        c.xyz += Color{.033, .002, -.016, 0}.xyz;
    if (state == 2)
        c.xyz *= .87f - .21f * exp(-max(0.f, edge) / 5.5f);
    return c;
}
static void journalButton(Frame &out, const Frame &kit, const Frame &side, int x, int base, int k,
                          int state, NSString *word) {
    int shift = state == 1 ? -3 : state == 2 ? 2 : -1;
    int depth = state == 1 ? 6 : state == 2 ? 1 : 4;
    int y = base + shift;
    for (int j = -36; j <= 36; j++)
        for (int i = -91; i <= 90; i++) {
            auto background = out.get(x + i, base + j);
            Color sum = {};
            // Four samples in each axis, only at bake time.
            for (int v = 0; v < 4; v++)
                for (int u = 0; u < 4; u++) {
                    float dx = i + (u + .5f) / 4.f, dy = j + (v + .5f) / 4.f - shift;
                    float d = edgeDistance(dx, dy), sideD = edgeDistance(dx, dy - depth);
                    float halo = edgeDistance(dx - 1.35, dy - depth - 2);
                    Color c = background;
                    if (halo > -6)
                        c.xyz *= 1.f - .68f * sat(1 + halo * .158f);
                    if (sideD >= -.88f) {
                        c = rgb(0x22150e);
                        if (sideD >= .38)
                            c = rgb(0x77462a);
                        if (sideD >= 1.44)
                            c = rgb(0xae7742);
                        if (sideD >= 2.37)
                            c = rgb(0x60341d);
                    }
                    if (d >= -.66f) {
                        bool light = dy < 0;
                        float sideLight = abs(dx) > 80 ? (-dx / 86) : (-dy / 28);
                        float gleam = .08f * cosf(.027f * dx) + .046f * sinf(.1f * dx) + .054 * noise(i, j);
                        c = rgb(0x392111);
                        if (d > .21)
                            c = rgb(0xac7740);
                        if (d > 1.03)
                            c = light ? rgb(0xfae0a3) : rgb(0xe4b875);
                        if (d > 2.03)
                            c = rgb(0x774821);
                        if (d > 3.11)
                            c = rgb(0x472513);
                        if (d < 3.44)
                            c.xyz *= .95f + gleam + .16f * sideLight + (state == 1 ? .19f : 0.f);
                        else {
                            c = journalSample(side, kit, k, dx, dy, state);
                            if (d < 4.5)
                                c.xyz *= light ? 1.105 : .872;
                        }
                    }
                    sum += c;
                }
            out.put(x + i, base + j, sum / 16.f);
        }
    if (state) {
        int seal = x + 65;
        int cy = y + 1;
        float amount = state == 1 ? 1.01 : .86;
        out.place(kit, seal - 13, cy - 13, 26, 26, 491, 447, 759, 702, amount);
        for (int j = -7; j <= 7; j++)
            for (int i = -7; i <= 7; i++) {
                if (i * i + j * j <= 42)
                    out.put(seal + i, cy + j, rgb(0x762111));
                if (abs(i) + abs(j) < 7 && abs(i * j) <= 4)
                    out.put(seal + i, cy + j, rgb(0xefd195));
            }
        float l = k == 3 ? 54.f : k == 0 ? 48.f : 34.f;
        for (int i = -l; i <= l; i++)
            for (int j = 0; j < 2; j++)
                blend(out, x - 11 + i, y + 18 + j + int(.86 * sin(.064 * i)),
                      rgb(0x9a321f, sat((l - abs(i)) * .14f) * (.75 + .46 * noise(i, j))));
    }
    letter(out, word, x - (state ? 11 : 0), y - (state ? 1.5 : 0), k == 3 ? 29. : 33.,
           k == 3   ? 1.4
           : k == 0 ? 3.65
                    : 7.,
           1, state);
}

// The return-key hint sits on the same turquoise boss as the side panel.
// The red seal is reserved for the active entry.
static void journalKey(Frame &badge, const Frame &side) {
    for (int y = 0; y < 37; y++)
        for (int x = 0; x < 37; x++) {
            float u = x - 18.f, v = y - 18.f;
            float r = hypot(u, v);
            Color c = side.point(38.5f + u * 1.27f, 53.f + v * 1.27f);
            if (r < 13.f)
                c.xyz *= .71f;
            badge.put(x, y, c * sat(17.45f - r));
        }
    for (int i = 0; i < 3; i++) {
        float h = i == 0 ? 19.6 : 18.5;
        float pen = i == 0 ? 6.f : i == 1 ? 4.5f : 3.1f;
        Color metal = rgb(i == 0 ? 0x22170e : i == 1 ? 0xc08a44 : 0xffedbc);
        line(badge, h, h - 8, h, h + 8, pen, metal);
        line(badge, h - 8, h, h + 8, h, pen, metal);
    }
}
