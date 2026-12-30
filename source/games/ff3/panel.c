// Final Fantasy III: what the bottom screen shows about the game. Everything is read from the game's
// memory while it runs and from the player's own ROM; nothing is written back.
// panel_tick() runs with the game and may look at anything; panel_draw() runs on another core and
// reads the copy of the memory, pram[], and what panel_tick() left in the statics below.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "snes.h"
#include "rpg.h"

static inline u32 ram16(const u8 *m, u32 a) { return m[a] | m[a + 1] << 8; }
static inline u32 rom16(u32 o) { return o + 1 < g_rom_size ? g_rom[o] | g_rom[o + 1] << 8 : 0u; }
static u16 mix(u16 a, u16 b, int k) {           // k/255 of b
    int r = ((a >> 11) * (255 - k) + (b >> 11) * k) / 255, g = ((a >> 5 & 63) * (255 - k) + (b >> 5 & 63) * k) / 255, l = ((a & 31) * (255 - k) + (b & 31) * k) / 255;
    return (u16)(r << 11 | g << 5 | l);
}

// ------------------------------------------------------------------ the game's text
static void str(char *o, const u8 *p, int n) {          // names of people and items
    int k = 0;
    for (int i = 0; i < n && p[i] != 0xFF; i++) {
        u8 c = p[i]; char r = 0;
        if (c >= 0x80 && c < 0x9A) r = (char)('A' + c - 0x80);
        else if (c >= 0x9A && c < 0xB4) r = (char)('a' + c - 0x9A);
        else if (c >= 0xB4 && c < 0xBE) r = (char)('0' + c - 0xB4);
        else switch (c) {
            case 0xBE: r = '!'; break; case 0xBF: r = '?'; break; case 0xC0: r = '/'; break; case 0xC1: r = ':'; break;
            case 0xC3: r = '\''; break; case 0xC4: r = '-'; break; case 0xC5: r = '.'; break; case 0xFE: r = ' '; break;
        }
        if (r) o[k++] = r;
    }
    o[k] = 0;
}
static void place_name(char *o, u32 i) {
    int k = 0; o[0] = 0;
    if (i > 72) return;
    for (u32 p = 0xEF100 + rom16(0x268400 + 2 * i); p < g_rom_size && g_rom[p] && k < 30; p++) {
        u8 c = g_rom[p];
        o[k++] = c >= 0x20 && c < 0x3A ? (char)('A' + c - 0x20) : c >= 0x54 && c < 0x5E ? (char)('0' + c - 0x54) : c == 0x63 ? '\'' : c == 0x65 ? '.' : c == 0x60 ? '-' : ' ';
    }
    o[k] = 0;
    for (int i = 1; i < k; i++) if (o[i] >= 'A' && o[i] <= 'Z' && o[i - 1] != ' ' && o[i - 1] != '.') o[i] = (char)(o[i] + 32);
}

// ------------------------------------------------------------------ which part of the game runs (its interrupt handler tells)
enum { FIELD, WORLD, BATTLE, OTHER };
static int where(const u8 *m) {
    if (m[0x1500] != 0x5C) return OTHER;
    u32 a = ram16(m, 0x1501); u8 b = m[0x1503];
    return b == 0xC0 && a == 0x0182 ? FIELD : b == 0xEE ? WORLD : b == 0xC1 ? BATTLE : OTHER;
}
static int playing(void) {      // a game has been started or loaded: somebody is in the party
    for (int c = 0; c < 16; c++) if (pram[0x1850 + c] & 7 && pram[0x1608 + 37 * c] && pram[0x1608 + 37 * c] < 100) return 1;
    return 0;
}

// ------------------------------------------------------------------ party
static u16 face[4][36][32];      // the middle of the 40 x 40 picture, point for point: leaves room for SHADOW and a level
 static int face_of[4] = { -1, -1, -1, -1 };
static void load_face(int slot, int who) {
    static const u8 order[25] = { 0, 1, 2, 3, 8, 16, 17, 18, 19, 9, 4, 5, 6, 7, 10, 20, 21, 22, 23, 11, 13, 14, 15, 24, 12 };
    if (face_of[slot] == who) return;
    face_of[slot] = who;
    if (who > 18) { memset(face[slot], 0, sizeof face[slot]); return; }
    u16 pal[16];
    for (int i = 0; i < 16; i++) { u32 c = rom16(0x2D5860 + 32 * (u32)who + 2 * (u32)i); pal[i] = (u16)((c & 31) << 11 | (c >> 5 & 31) << 6 | (c >> 10 & 31)); }
    for (int t = 0; t < 25; t++) {
        const u8 *g = g_rom + 0x2D1D00 + 0x320 * who + 32 * order[t];
        for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) {
            int s = 7 - x, v = (g[2 * y] >> s & 1) | (g[2 * y + 1] >> s & 1) << 1 | (g[16 + 2 * y] >> s & 1) << 2 | (g[17 + 2 * y] >> s & 1) << 3;
            int fx = t % 5 * 8 + x - 4, fy = t / 5 * 8 + y - 2;
            if (fx >= 0 && fx < 32 && fy >= 0 && fy < 36) face[slot][fy][fx] = pal[v];
        }
    }
}
static void draw_party(void) {
    static RpgMember mb[4]; static char name[4][8]; int n = 0, bat = where(pram) == BATTLE, party = pram[0x1A6D] & 7;
    for (int s = 0; s < 4; s++) {
        int who = -1;
        if (bat) { u32 rec = ram16(pram, 0x3010 + 2 * (u32)s); if (pram[0x3ED8 + 2 * s] != 0xFF && rec % 37 == 0 && rec < 16 * 37) who = (int)rec / 37; }
        else for (int c = 0; c < 16; c++) { u8 v = pram[0x1850 + c]; if ((v & 7) && (v & 7) == party && (v >> 3 & 3) == s) who = c; }
        if (who < 0) continue;
        const u8 *r = pram + 0x1600 + 37 * who; RpgMember *m = &mb[n];
        u32 a = bat ? 0x3BF4 + 2 * (u32)s : 0, st = bat ? pram[0x3EE4 + 2 * s] : r[0x14];
        m->hp = bat ? (int)ram16(pram, a) : r[9] | r[10] << 8; m->hpmax = bat ? (int)ram16(pram, a + 0x28) : (r[11] | r[12] << 8) & 0x3FFF;
        m->mp = bat ? (int)ram16(pram, a + 0x14) : r[13] | r[14] << 8; m->mpmax = bat ? (int)ram16(pram, a + 0x3C) : (r[15] | r[16] << 8) & 0x3FFF;
        if (!m->mpmax) m->mpmax = -1;                         // Gogo, Umaro: no magic points
        m->lv = r[8]; load_face(n, r[1] < 19 ? r[1] : r[0] < 14 ? r[0] : r[2] == 0x81 ? 17 : 99); /* (Banon) */ m->face = face[n][0]; m->fw = 32; m->fh = 36;
        str(name[n], r + 2, 6); m->name = name[n];
        static const struct { u8 bit; const char *n; } ST[] = { { 0x80, "KO" }, { 0x40, "Stone" }, { 0x02, "Zombie" }, { 0x04, "Poison" }, { 0x20, "Imp" }, { 0x01, "Dark" } };
        m->state = NULL; for (unsigned i = 0; i < sizeof ST / sizeof *ST && !m->state; i++) if (st & ST[i].bit) m->state = ST[i].n;
        n++;
    }
    rpg_party(mb, n);
}
static void draw_enemies(void) {
    static RpgEnemy e[6]; static char name[6][12]; int n = 0;
    for (u32 i = 0; i < 6; i++) {
        u32 id = ram16(pram, 0x2001 + 2 * i); if (id >= 384 || (pram[0x2F2F] && !(pram[0x2F2F] >> i & 1))) continue;
        e[n].hp = (int)ram16(pram, 0x3BFC + 2 * i); e[n].hpmax = (int)ram16(pram, 0x3C24 + 2 * i);
        if (!e[n].hp || !e[n].hpmax) continue;
        str(name[n], g_rom + 0xFC050 + 10 * id, 10); for (int L = (int)strlen(name[n]); L && name[n][L - 1] == ' '; ) name[n][--L] = 0;
        e[n].name = name[n]; n++;
    }
    rpg_enemies(e, n);
}

// ------------------------------------------------------------------ map
// Copies made by panel_tick, because battles, menus and the next map reuse the game's memory: pictures and colours of the tiles,
// the two layers of the field (up to 128 x 128 tiles of 16 x 16 pixels), and the world map.
static volatile int reading;
static u16 vcopy[0x8000], ccopy[256]; static u8 lay[2][0x4000], tabs[0x1000]; static int msk[2][2], off2[2], lo2[2], hi2[2], cam[2][2], rate[2], org[2], tile_at[2], serial, shot_map = -1, px_x, px_y;
static u8 wmap[0x10000], wtab[0x400]; static int world_id = -1, world_x, world_y;
static int now_world, shot_world, shot_new;               // where the player is; what the copies show

static void take(int map) {
    memcpy(vcopy, P.vram, sizeof vcopy); memcpy(ccopy, P.cgram, sizeof ccopy);
    shot_world = now_world;
    if (now_world) { memcpy(wtab, S.ram + 0x6F50, sizeof wtab); if (world_id != map) memcpy(wmap, S.ram + 0x10000, sizeof wmap); world_id = map; }
    else {
        memcpy(tabs, S.ram + 0x1C000, sizeof tabs);
        for (int l = 0; l < 2; l++) {
            memcpy(lay[l], S.ram + 0x10000 + 0x4000 * l, 0x4000); tile_at[l] = P.bgLayer[l].tileAdr;
            msk[l][0] = S.ram[0x86 + 2 * l]; msk[l][1] = S.ram[0x87 + 2 * l];
        }
        for (int k = 0; k < 2; k++) {
            int half = 8 - k, n = S.ram[0x86 + k] + 1, a = S.ram[0x62C + 2 * k], z = S.ram[0x62D + 2 * k];
            cam[k][0] = z == 0xFF || a < half || z < a ? half : a; cam[k][1] = z == 0xFF || z < a ? n - half : z;       // where the middle of the game's picture may be
            if (cam[k][1] < cam[k][0]) cam[k][1] = cam[k][0];
            int r = S.ram[0x553 + k], o = (s16)ram16(S.ram, 0x64 + 4 * (u32)k) - (s16)ram16(S.ram, 0x5C + 4 * (u32)k) * r / 16;
            if (shot_map != map || shot_new || (r == 16 && rate[k] == 16)) { rate[k] = r; org[k] = o; }
        }
        shot_map = map; shot_new = 0;
    }
    serial++;
}
// once per picture while the game runs
static void update_map(void) {
    static int last = -1, dark, lit, age, loads; int w = where(S.ram), map = (int)(ram16(S.ram, 0x1F64) & 0x1FF), light;
    if (w == WORLD && P.mode == 7 && map < 3) {
        world_x = (P.m7matrix[4] & 0xFFF) >> 4; world_y = (P.m7matrix[5] & 0xFFF) >> 4;
        if (S.ram[0x20] == 3) { world_x = S.ram[0xE0]; world_y = S.ram[0xE2]; }       // on foot
        now_world = 1; light = P.brightness;
    } else if (w == FIELD && (map = (int)(ram16(S.ram, 0x82) & 0x1FF)) > 2) {
        px_x = S.ram[0xAF]; px_y = S.ram[0xB0]; now_world = 0; light = S.ram[0x4C] >> 4;      // on the field the screen is off at this moment, 4C is what it will be
    } else { dark = 1; lit = 0; return; }
    // The number of the map changes well before its picture: until the screen has been dark once, everything still belongs to the old map
    if (loads != snes_loads) { loads = snes_loads; last = map; dark = 1; lit = 0; }
    if (map != last) { last = map; dark = 0; lit = 0; }
    if (light < 2) { dark = 1; lit = 0; return; }
    lit++;
    int have = now_world ? shot_world && world_id == map : !shot_world && shot_map == map;
    if (reading || (have && light < 15)) return;
    if (!have ? (dark && lit > 2) || lit > 150 : ++age > 90) { age = 0; if (!have) panel_again = shot_new = 1; take(map); }
}
static int here(void) { return now_world == shot_world && (now_world ? world_id >= 0 : shot_map == (int)(ram16(pram, 0x82) & 0x1FF)); }     // the copies are those of the present map

// ---- the field. Every tile of both layers is made t x t pixels once (colour and how much of the pixel it covers), then the map is put together
enum { BIG = 12 };
static u16 tcol[2][256][BIG * BIG]; static u8 tcov[2][256][BIG * BIG], front[2][256], flat[2][256]; static int tiles_t, tiles_of = -1;
static void tiles(int t) {
    if (tiles_of == serial && tiles_t == t) return;
    tiles_of = serial; tiles_t = t;
    for (int l = 0; l < 2; l++) for (int id = 0; id < 256; id++) {
        u32 a[BIG * BIG][4]; int first = -2, same = 1; memset(a, 0, sizeof a); front[l][id] = 0;
        for (int q = 0; q < 4; q++) {
            u32 w = ram16(tabs, 0x800 * (u32)l + 2 * (u32)(id | q << 8)), g = (u32)tile_at[l] + (w & 0x3FF) * 16, p = (w >> 10 & 7) * 16;
            if (w & 0x2000) front[l][id] |= (u8)(1 << q);
            for (int y = 0; y < 8; y++) {
                u32 v0 = vcopy[(g + (u32)y) & 0x7FFF], v1 = vcopy[(g + 8 + (u32)y) & 0x7FFF];
                for (int x = 7; x >= 0; x--, v0 >>= 1, v1 >>= 1) {
                    u32 k = (v0 & 1) | (v0 >> 7 & 2) | (v1 & 1) << 2 | (v1 >> 5 & 8); int c = k ? ccopy[p + k] : -1;
                    int X = (q & 1) * 8 + (w & 0x4000 ? 7 - x : x), Y = (q >> 1) * 8 + (w & 0x8000 ? 7 - y : y);
                    if (first == -2) first = c; else if (c != first) same = 0;
                    // a pixel of the tile spreads over the points of the small picture that it covers, in sixteenths
                    int x0 = X * t, x1 = x0 + t, y0 = Y * t, y1 = y0 + t;
                    for (int yy = y0 >> 4; yy << 4 < y1; yy++) for (int xx = x0 >> 4; xx << 4 < x1; xx++) {
                        int hx = (x1 < (xx + 1) << 4 ? x1 : (xx + 1) << 4) - (x0 > xx << 4 ? x0 : xx << 4), hy = (y1 < (yy + 1) << 4 ? y1 : (yy + 1) << 4) - (y0 > yy << 4 ? y0 : yy << 4);
                        u32 *o = a[yy * t + xx], n = (u32)(hx * hy);
                        if (c >= 0) { o[0] += n * (c & 31); o[1] += n * (c >> 5 & 31); o[2] += n * (c >> 10 & 31); o[3] += n; }
                    }
                }
            }
        }
        for (int i = 0; i < t * t; i++) {
            u32 n = a[i][3], r = 0, g = 0, b = 0;
            if (n) { r = a[i][0] * 10 / n + 4; g = a[i][1] * 20 / n + 8; b = a[i][2] * 10 / n + 4; r = r >> 3; g = g >> 3; b = b >> 3; if (r > 31) r = 31; if (g > 63) g = 63; if (b > 31) b = 31; }
            tcol[l][id][i] = (u16)(r << 11 | g << 5 | b); tcov[l][id][i] = (u8)(n * 255 / 256);
        }
        flat[l][id] = (u8)(same ? first == -1 ? 1 : (first & 31) < 5 && (first >> 5 & 31) < 5 && (first >> 10 & 31) < 5 ? 2 : 0 : 0);        // 1 a hole, 2 plain darkness
    }
}
static int id_at(int l, int x, int y) {
    if (l) { x += off2[0]; y += off2[1]; int n = hi2[0] - lo2[0] + 1; if (n > 0 && (x < lo2[0] || x > hi2[0])) x = lo2[0] + ((x - lo2[0]) % n + n) % n; y = y < lo2[1] ? lo2[1] : y > hi2[1] ? hi2[1] : y; }
    return lay[l][((y & msk[l][1]) << 8 | (x & msk[l][0])) & 0x3FFF]; }
// What belongs to the place the player is in: everything joined to its tile without the empty darkness in between. Other rooms on the
// same map are left out. in[]: 1 for such a tile; b: x0, y0, x1, y1 around them
static u8 in[0x4000]; static int room_of = -1;
static int void_at(int x, int y) { int a = flat[0][id_at(0, x, y)], b = flat[1][id_at(1, x, y)]; return a == 2 || (a == 1 && b); }
static void room(int px, int py, int *b) {
    static u16 q[0x4000]; static int rx, ry, rb[4]; int W = msk[0][0] + 1, H = msk[0][1] + 1, n = 0;
    if (room_of == serial && px < W && py < H && in[py << 7 | px] && rx < W) { memcpy(b, rb, sizeof rb); return; }        // still in the same one
    room_of = serial; rx = px; ry = py; memset(in, 0, sizeof in);
    if (px >= W || py >= H) { memset(in, 1, sizeof in); rb[0] = rb[1] = 0; rb[2] = W - 1; rb[3] = H - 1; memcpy(b, rb, sizeof rb); return; }
    rb[0] = rb[2] = px; rb[1] = rb[3] = py; q[n++] = (u16)(py << 7 | px); in[q[0]] = 1;
    for (int i = 0; i < n; i++) for (int k = 0; k < 9; k++) {
        int x = (q[i] & 127) + k % 3 - 1, y = (q[i] >> 7) + k / 3 - 1;
        if ((unsigned)x >= (unsigned)W || (unsigned)y >= (unsigned)H || in[y << 7 | x] || void_at(x, y)) continue;
        in[y << 7 | x] = 1; q[n++] = (u16)(y << 7 | x);
        if (x < rb[0]) rb[0] = x; if (x > rb[2]) rb[2] = x; if (y < rb[1]) rb[1] = y; if (y > rb[3]) rb[3] = y;
    }
    if (n < 12) { memset(in, 1, sizeof in); rb[0] = rb[1] = 0; rb[2] = W - 1; rb[3] = H - 1; }           // in the dark itself: show what is around
    memcpy(b, rb, sizeof rb);
}
#include "guide.h"

static u16 pic[RPG_MW * RPG_MH];                // the map as it was drawn last; also shown, without marks, until the next one is there
static int have_pic;
static void put_pic(void) { if (have_pic) for (int x = 0; x < RPG_MW; x++) { u16 *o = &bfb[x * 240 + 239 - RPG_MY]; for (int y = 0; y < RPG_MH; y++) o[-y] = pic[y * RPG_MW + x]; } }
static void small_dot(int x, int y, u16 c) { for (int a = -2; a <= 1; a++) for (int b = -2; b <= 1; b++) if ((a != -2 && a != 1) || (b != -2 && b != 1)) rpg_mpix(x + b, y + a, a == -2 || a == 1 || b == -2 || b == 1 ? 0 : c); }
static int clamp(int v, int lo, int hi) { return hi < lo ? (lo + hi) / 2 : v < lo ? lo : v > hi ? hi : v; }

static void world_tiles(int zoomed, u8 (*c)[16][3]) {          // every tile 4 x 4 points
    (void)zoomed;
    for (int t = 0; t < 256; t++) for (int i = 0; i < 16; i++) {
        const u8 *v = (const u8 *)vcopy + wtab[4 * t + ((i >> 3) << 1 | (i >> 1 & 1))] * 128; u32 r = 0, g = 0, b = 0, n = 0;
        for (int k = 0; k < 16; k++) { int p = v[2 * (((i >> 2 & 1) * 4 + (k >> 2)) * 8 + (i & 1) * 4 + (k & 3)) + 1]; if (p) { u32 q = ccopy[p]; r += q & 31; g += q >> 5 & 31; b += q >> 10 & 31; n++; } }
        if (n) { r = r * 10 / n; g = g * 10 / n; b = b * 10 / n; }
        c[t][i][0] = (u8)(r > 255 ? 255 : r); c[t][i][1] = (u8)(g > 255 ? 255 : g); c[t][i][2] = (u8)(b > 255 ? 255 : b);
    }
}
static void draw_world(void) {
    static const u8 z[5][2] = { { 4, 1 }, { 3, 1 }, { 2, 1 }, { 3, 2 }, { 1, 1 } }; static u8 c[256][16][3]; static int c_of = -1, ps = -1; static RpgView pv;
    int px = world_x & 255, py = world_y & 255, gx = px, gy = py, k = 0, w = world_id, n = w == 2 ? 128 : 256, h = RPG_MH;
    if (goal.on) { gx = px + ((goal.x - px + n / 2) & (n - 1)) - n / 2; gy = py + ((goal.y - py + n / 2) & (n - 1)) - n / 2; }
    while (k < 4 && ((abs(gx - px) + 8) * z[k][0] / z[k][1] > RPG_MW - 20 || (abs(gy - py) + 8) * z[k][0] / z[k][1] > h - 20)) k++;
    RpgView v = { (px + gx) / 2 - RPG_MW * z[k][1] / z[k][0] / 2, (py + gy) / 2 - h * z[k][1] / z[k][0] / 2, z[k][0], z[k][1] };
    if (c_of != serial) { c_of = serial; world_tiles(0, c); }
    if (ps != serial || !have_pic || memcmp(&pv, &v, sizeof v)) {
        ps = serial; pv = v; have_pic = 1;
        int two = v.num >= 4 * v.den ? 0 : v.num >= 2 * v.den ? 1 : 2, m = 1 << two; static s16 cx[RPG_MW * 4], cy[RPG_MH * 4];
        for (int i = 0; i < RPG_MW * m; i++) cx[i] = (s16)(i * 4 * v.den / (v.num * m));
        for (int i = 0; i < h * m; i++) cy[i] = (s16)(i * 4 * v.den / (v.num * m));
        for (int y = 0; y < h; y++) for (int x = 0; x < RPG_MW; x++) {
            int r = 0, g = 0, b = 0;
            for (int j = 0; j < m; j++) {
                int fy = cy[(y << two) + j]; const u8 *row = &wmap[((v.y0 + (fy >> 2)) & (n - 1)) * n];
                for (int i = 0; i < m; i++) { int fx = cx[(x << two) + i]; const u8 *o = c[row[(v.x0 + (fx >> 2)) & (n - 1)]][(fy & 3) << 2 | (fx & 3)]; r += o[0]; g += o[1]; b += o[2]; }
            }
            pic[y * RPG_MW + x] = rgb(r >> 2 * two, g >> 2 * two, b >> 2 * two);
        }
    }
    put_pic();
    int half = v.num / v.den / 2;
    rpg_you(rpg_vx(v, px) + half, rpg_vy(v, py) + half);
    if (goal.on) rpg_goal(rpg_vx(v, gx) + half, rpg_vy(v, gy) + half, goal.say);
}
static void draw_field(void) {
    static int key[13], dt = 8; int b[4], h = RPG_MH;
    int s[4] = { 255, 255, 0, 0 }, box[4];      // only as far as the game's own picture can go from where the player can walk; beyond that the maps are unfinished
    for (int y = 0; y < fh; y++) for (int x = 0; x < fw; x++) if (seen[y << 8 | x]) { if (x < s[0]) s[0] = x; if (x > s[2]) s[2] = x; if (y < s[1]) s[1] = y; s[3] = y; }
    if (s[2] < s[0] || px_x < s[0] || px_x > s[2] || px_y < s[1] || px_y > s[3]) s[0] = s[1] = 0, s[2] = s[3] = 255;
    for (int k = 0; k < 2; k++) {
        int half = 8 - k, a = clamp(s[k], cam[k][0], cam[k][1]) - half, z = clamp(s[k + 2], cam[k][0], cam[k][1]) - half;
        box[k] = a; box[k + 2] = z + 2 * half - 1;
        // the second layer often lies further away and moves slower (sky, sea): put it where it is seen from the middle of this area,
        // and never show what lies beyond the part that the game itself can show
        int m = (a + z) * 8, r = rate[k], o = org[k], off = (m * r / 16 + o - m + 8192 + 8) / 16 - 512, lo = -512, hi = 512;
        if (r != 16) { lo = (a * r + o + 8 + 8192) / 16 - 512; hi = (z * r + o + 32 * half + 8192) / 16 - 513; }
        if (off != off2[k] || lo != lo2[k] || hi != hi2[k]) { off2[k] = off; lo2[k] = lo; hi2[k] = hi; room_of = -1; }
    }
    tiles(dt); room(px_x, px_y, b);
    if (goal.on == 2) {                         // something has to open the way first: a dot only when the place is in the same room
        int near = 0; for (int k = 0; k < 9; k++) { int x = goal.x + k % 3 - 1, y = goal.y + k / 3 - 1; if ((unsigned)x < 128 && (unsigned)y < 128 && in[y << 7 | x]) near = 1; }
        if (!near) goal.on = 0;
    }
    for (int k = 0; k < 2; k++) { if (b[k] < box[k]) b[k] = box[k]; if (b[k + 2] > box[k + 2]) b[k + 2] = box[k + 2]; }
    if (goal.on && abs(goal.x - px_x) + abs(goal.y - px_y) < 60) { if (goal.x < b[0]) b[0] = goal.x; if (goal.x > b[2]) b[2] = goal.x; if (goal.y < b[1]) b[1] = goal.y; if (goal.y > b[3]) b[3] = goal.y; }       // the way out may lie in the dark
    if (b[2] - b[0] < 60) b[0]--, b[2]++;
    if (b[3] - b[1] < 60) b[1]--, b[3]++;
    int bw = b[2] - b[0] + 1, bh = b[3] - b[1] + 1, W = msk[0][0] + 1, H = msk[0][1] + 1, t = BIG;
    while (t > 6 && (bw * t > RPG_MW || bh * t > h)) t--;               // the whole place if it fits
    // else the player and the goal together, as large as that goes, but not smaller than 4 pixels a tile
    int gx = goal.on ? goal.x : px_x, gy = goal.on ? goal.y : px_y, far_ = 0;
    if (bw * t > RPG_MW || bh * t > h) {
        t = 8;
        while (t > 4 && ((abs(gx - px_x) + 3) * t > RPG_MW || (abs(gy - px_y) + 3) * t > h)) t -= t > 6 ? 2 : 1;
        if ((abs(gx - px_x) + 3) * t > RPG_MW || (abs(gy - px_y) + 3) * t > h) { far_ = 1; t = 6; }
    }
    if (t != dt) { dt = t; tiles(t); }
    int cx = far_ ? px_x * t + t / 2 : (px_x + gx + 1) * t / 2, cy = far_ ? px_y * t + t / 2 : (px_y + gy + 1) * t / 2;
    int x0 = clamp(cx - RPG_MW / 2, b[0] * t, (b[2] + 1) * t - RPG_MW), y0 = clamp(cy - h / 2, b[1] * t, (b[3] + 1) * t - h);
    int k[13] = { serial, x0, y0, t, b[0], b[1], b[2], b[3], shot_map, off2[0], off2[1], lo2[0] * 64 + hi2[0], lo2[1] * 64 + hi2[1] };
    if (!have_pic || memcmp(k, key, sizeof k)) {
        memcpy(key, k, sizeof k); have_pic = 1; u16 bg = mix(0, (u16)((ccopy[0] & 31) << 11 | (ccopy[0] >> 5 & 31) << 6 | (ccopy[0] >> 10 & 31)), 255);
        int r = (bg >> 11) * 5 / 4, g = (bg >> 5 & 63) * 5 / 4, l = (bg & 31) * 5 / 4; bg = (u16)((r > 31 ? 31 : r) << 11 | (g > 63 ? 63 : g) << 5 | (l > 31 ? 31 : l));
        for (int i = 0; i < RPG_MW * RPG_MH; i++) pic[i] = 0;
        for (int ty = y0 < 0 ? 0 : y0 / t; ty < H && ty * t < y0 + h; ty++) for (int tx = x0 < 0 ? 0 : x0 / t; tx < W && tx * t < x0 + RPG_MW; tx++) {
            if (!in[ty << 7 | tx] || tx < b[0] || tx > b[2] || ty < b[1] || ty > b[3]) continue;
            int i0 = id_at(0, tx, ty), i1 = id_at(1, tx, ty);
            for (int y = 0; y < t; y++) { int Y = ty * t + y - y0; if ((unsigned)Y >= (unsigned)h) continue;
                for (int x = 0; x < t; x++) { int X = tx * t + x - x0; if ((unsigned)X >= RPG_MW) continue;
                    int q = (2 * y >= t) << 1 | (2 * x >= t), p = y * t + x, top = front[1][i1] >> q & 1 && !(front[0][i0] >> q & 1);
                    u16 c = bg;
                    if (top) { c = mix(c, tcol[0][i0][p], tcov[0][i0][p]); c = mix(c, tcol[1][i1][p], tcov[1][i1][p]); }
                    else { if (tcov[0][i0][p] < 255) c = mix(c, tcol[1][i1][p], tcov[1][i1][p]); c = mix(c, tcol[0][i0][p], tcov[0][i0][p]); }
                    pic[Y * RPG_MW + X] = c;
                } }
        }
    }
    put_pic();
    #define FX(T) ((T) * t + t / 2 - x0)
    #define FY(T) (RPG_MY + (T) * t + t / 2 - y0)
    for (u32 o = rom16(0x2D82F4 + 2 * (u32)shot_map), e = rom16(0x2D82F6 + 2 * (u32)shot_map); o + 4 < e + 1u; o += 5) {     // treasure not opened yet
        const u8 *c = g_rom + 0x2D8634 + o; u32 f = c[2] | (c[3] & 1) << 8;
        if (!(pram[0x1E40 + (f >> 3)] >> (f & 7) & 1) && c[0] >= b[0] && c[0] <= b[2] && c[1] >= b[1] && c[1] <= b[3] && in[c[1] << 7 | c[0]]) small_dot(FX(c[0]), FY(c[1]), RPG_YELLOW);
    }
    rpg_you(FX(px_x), FY(px_y));
    if (goal.on) rpg_goal(FX(goal.x), FY(goal.y), goal.say);
}
// The name of a place. A room without one: that of the place it belongs to, found through its doors
static void room_name(char *t, int m, int walked) {
    static const struct { u16 a, b; const char *n; } NAMES[] = {
        { 69, 70, "Cave to Figaro" }, { 72, 73, "Cave to Figaro" }, { 90, 90, "Cave to Figaro" }, { 93, 93, "House" }, { 131, 131, "House" }, { 185, 185, "House" }, { 113, 115, "Lete River" }, { 117, 119, "Imperial Camp" }, { 137, 153, "Phantom Train" }, { 155, 155, "The Veldt" }, { 159, 159, "The Veldt" }, { 175, 175, "Serpent Trench" },
        { 218, 219, "Esper World" }, { 267, 267, "Magitek Factory" }, { 272, 272, "Vector" }, { 276, 280, "Zone Eater" }, { 297, 297, "Darill's Tomb" }, { 317, 317, "Cyan's Dream" }, { 319, 322, "Cyan's Dream" }, { 334, 334, "Kefka's Tower" },
        { 351, 351, "Thamasa" }, { 362, 362, "Phoenix Cave" }, { 371, 371, "Esper Mountain" }, { 393, 393, "The Floating Land" }, { 396, 400, "Solitary Island" }, { 401, 402, "Ancient Castle" }, { 404, 407, "Ancient Castle" } };
    static u8 was[416]; static u16 q[416]; int a = 0, b = 0; Exit e; memset(was, 0, sizeof was); q[b++] = (u16)m; was[m] = 1; t[0] = 0;
    while (a < b && !t[0]) {
        int k = q[a++]; place_name(t, map_place(k));
        for (unsigned i = 0; i < sizeof NAMES / sizeof *NAMES && !t[0]; i++) if (k >= NAMES[i].a && k <= NAMES[i].b) strcpy(t, NAMES[i].n);
        if (t[0] || walked) break;
        if (deep[k] != 255 && outer[k] > 2 && !was[outer[k]]) { was[outer[k]] = 1; q[b++] = outer[k]; continue; }
        for (int i = 0; exit_get(k, i, &e); i++) if (e.goal < 0 && e.d > 2 && e.d < 415 && !was[e.d]) { was[e.d] = 1; q[b++] = e.d; }
    }
}
static void draw_map(void) {
    static char place[40]; char gp[16]; int w = where(pram), map = (int)(ram16(pram, 0x82) & 0x1FF), ok = here();
    if (w == WORLD && ok && now_world) guide(world_id, world_x & 255, world_y & 255);
    else if (w == FIELD && ok && !now_world) guide(map, px_x, px_y);
    else if (w != BATTLE && w != OTHER) goal.on = 0;            // between two maps: no dot
    static int at = -1, loads; int m = now_world ? world_id : w == FIELD ? map : (int)(ram16(pram, 0x1F64) & 0x1FF);
    if (loads != snes_loads) { loads = snes_loads; at = -1; place[0] = 0; }
    if (m != at && m >= 0 && m < 415 && (ok || at < 0)) {
        tables(); char t[40]; t[0] = 0; int was = at;
        if (m > 2) {
            room_name(t, m, was > 12 && place[0]); if (!t[0] && was > 12 && place[0]) strcpy(t, place);       // (walked in from there)
            if (!t[0] && m >= 6 && m <= 0xC) strcpy(t, "Airship");
        } else snprintf(t, sizeof t, "%s", m == 1 ? "World of Ruin" : m == 2 ? "Serpent Trench" : "World of Balance");
        at = m; if (t[0] || was < 3) snprintf(place, sizeof place, "%s", t);
    }
    snprintf(gp, sizeof gp, "%u GP", (unsigned)(ram16(pram, 0x1860) | (u32)pram[0x1862] << 16));
    rpg_title(place, gp);
    if (w == BATTLE) { draw_enemies(); return; }
    rpg_area(RPG_MH);
    if (!ok && have_pic) put_pic();
    else if (!ok) text_c(&font_11, RPG_MW / 2, RPG_MY + RPG_MH / 2, "Walk around to see the map.", RPG_GREY);
    else if (now_world) draw_world(); else draw_field();
    if (goal.what) rpg_next(goal.what, goal.where);
}

// ------------------------------------------------------------------ items
static int item_page, item_pages = 1;
static void draw_items(void) {
    static char name[256][14]; static const char *np[256]; static int cnt[256]; int n = 0; char gp[16];
    for (int pass = 0; pass < 2; pass++) for (int i = 0; i < 256; i++) {     // what can be used up first, then the rest of the bag
        int id = pram[0x1869 + i], c = pram[0x1969 + i]; if (id == 0xFF || !c || (id >= 0xE7) != !pass) continue;
        str(name[n], g_rom + 0x12B300 + 13 * id + 1, 12); for (int L = (int)strlen(name[n]); L && name[n][L - 1] == ' '; ) name[n][--L] = 0;
        np[n] = name[n]; cnt[n++] = c;
    }
    snprintf(gp, sizeof gp, "%u GP", (unsigned)(ram16(pram, 0x1860) | (u32)pram[0x1862] << 16));
    rpg_title("Items", gp);
    item_pages = rpg_list(np, NULL, cnt, n, item_page, "No items yet");
}

// ------------------------------------------------------------------ START skips dialogue
// Asked before every emulated frame. 0: no dialogue; 1: dialogue or a scene that runs by itself; 2: a page waits for A; -1: stop skipping.
// Maps: $BA/$0568 dialogue window, $D3 page waits for A, $056F answers of a question listed so far, $E5-$E7 event script (CA0000 = none).
// Battles: the wait for A counts frames in $7EE9F5 (C15E91); there are no questions, and between two pages the scene plays on.
int game_talk(void) {
    static u8 last; static int recent;
    const u8 *m = S.ram; int w = where(m);
    if (w == BATTLE) {
        u8 n = m[0xE9F5]; int wait = n && n != last;
        last = n;
        if (wait) { recent = 120; return 2; }
        return recent && --recent ? 1 : -1;
    }
    recent = 0; last = m[0xE9F5];
    if (w == WORLD) return 0;
    if (w != FIELD || m[0x56F]) return -1;
    if (m[0xBA] || m[0x568]) return m[0xD3] ? 2 : 1;
    return m[0xE5] || m[0xE6] || m[0xE7] != 0xCA;
}

void game_where(char *out, int size) {
    static const char *const n[] = { "map", "world", "battle", "menu" };
    int w = where(S.ram);
    if (w == FIELD) snprintf(out, (size_t)size, "map %d", (int)(ram16(S.ram, 0x1F64) & 511)); else snprintf(out, (size_t)size, "%s", n[w]);
}

const char *const panel_tabs[] = { "Map", "Items", NULL };
void panel_tick(void) { update_map(); }
int panel_tap(int tab, int x, int y) {
    if (tab == 1) { item_page = (item_page + 1) % item_pages; return 1; }
    if (tab == 0 && x < RPG_MW && y > RPG_MY + RPG_MH && goal.more) { pick++; return 1; }
    return 0;
}
void panel_draw(int tab) {
    reading = 1; __sync_synchronize();
    if (!playing()) { frame(0, 0, PANEL_W, PANEL_H); text_c(&font_14, PANEL_W / 2, PANEL_H / 2, "Start or load a game", RPG_GREY); }
    else if (tab == 0) { draw_map(); draw_party(); } else draw_items();
    __sync_synchronize(); reading = 0;
}
