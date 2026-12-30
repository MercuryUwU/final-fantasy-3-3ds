// The way through the story: which goal is next, and which exit leads there. guide_data.h holds the goals and what can
// be reached from where; the doors themselves come from the player's ROM, the flags and the present map from the game's
// memory. Included by panel.c, runs on the panel's core.
#include "guide_data.h"
#define NSTEP ((int)(sizeof steps / sizeof *steps))
#define NWAY ((int)(sizeof ways / sizeof *ways))
#define NAT ((int)(sizeof at_map / sizeof *at_map))
#define FAR 60                                  // an exit that seems out of reach: a puzzle or an event has to open the way

static struct { int on, x, y, leave, here, dir, d, dx, dy, step, more, spot, ship; char where[64]; const char *what, *say; } goal;    // x, y: tile on this map
static int pick;                                // tap on the box: another of the goals that can be done in any order

static int flag(u32 f) { return pram[0x1E80 + (f >> 3)] >> (f & 7) & 1; }
static int in_party(int c) { u8 p = pram[0x1850 + c] & 7; return p && p == (pram[0x1A6D] & 7); }
static int holds(u16 c, int map) {
    if (c >= 0xC000) return map != (c & 0x3FFF);
    if (c & 0x8000) return !flag(c & 0x7FFF);
    if (c & 0x4000) return map == (c & 0x3FFF);
    if (c == 0x2022 || c == 0x2023) { for (int i = 0; i < 13; i++) if (flag((c == 0x2022 ? 0x524u : 0x531u) + (u32)i)) return 0; return 1; }      // Cyan's dream: the friend in that spot has joined
    if (c == 0x2020) { int n = 0; for (int i = 0; i < 16; i++) n += in_party(i); return n > 3; }
    if (c >= 0x2010 && c < 0x2020) return in_party(c & 15);
    if (c == 0x2004) return map >= 0xD8 && map <= 0xDB;                // Terra's dream of the Espers' world
    if (c == 0x2003) { for (int i = 0; i < 256; i++) if (pram[0x1869 + i] == 0xFE) return 1; return 0; }      // Dried Meat in the bag
    if (c & 0x2000) return c == 0x2000 ? in_party(1) : c == 0x2001 ? in_party(0) || in_party(4) : in_party(5) || in_party(2);
    return flag(c);
}
static int done(const Step *s, int map) { for (int i = 0; i < 6; i++) if (s->done[i] != 0xFFFF && holds(s->done[i], map)) return 1; return 0; }
static u8 at_hand[NSTEP];                        // goals that can be walked to on this map
static int ready(const Step *s, int map) { if (s->how & H_HERE && !at_hand[s - steps]) return 0; for (int i = 0; i < 3; i++) if (s->when[i] != 0xFFFF && !holds(s->when[i], map)) return 0; return 1; }

// ------------------------------------------------------------------ exits
typedef struct { int m, x, y, n, v, d, dx, dy; const u16 *c; int goal; } Exit;
// doors that somebody stands in front of: map, x, y, and the flags that must be set (|8000 = clear) before they can be used
static const struct { u16 m; u8 x, y; u16 c[4]; } shut[] = {
    { 0x4B, 48, 37, { 0x1D, 0xFFFF, 0xFFFF, 0xFFFF } },         // the back door of the cellar in occupied South Figaro
    { 0x26, 49, 21, { 0x1D, 0x801D, 0xFFFF, 0xFFFF } },         // a cave mouth of Moogle's Cave that is walled up
    { 0x4B, 15, 18, { 0x1D, 0xFFFF, 0xFFFF, 0xFFFF } },         // the front door of the rich man there
};
static void guarded(Exit *e) { for (unsigned i = 0; i < sizeof shut / sizeof *shut; i++) if (shut[i].m == e->m && shut[i].x == e->x && shut[i].y == e->y) e->c = shut[i].c; }
static int first_way[416], map_now = -1;
static int exit_get(int m, int i, Exit *e) {        // exit number i of map m
    u32 a = rom16(0x1FBB00 + 2 * (u32)m), b = rom16(0x1FBB02 + 2 * (u32)m); int n = (int)(b - a) / 6;
    memset(e, 0, sizeof *e); e->m = m; e->n = 1; e->goal = -1;
    if (i < n) { const u8 *p = g_rom + 0x1FBB00 + a + 6 * (u32)i; e->x = p[0]; e->y = p[1]; e->d = (p[2] | p[3] << 8) & 0x1FF; e->dx = p[4]; e->dy = p[5]; guarded(e); return 1; }
    i -= n; a = rom16(0x2DF480 + 2 * (u32)m); b = rom16(0x2DF482 + 2 * (u32)m); n = (int)(b - a) / 7;
    if (i < n) { const u8 *p = g_rom + 0x2DF480 + a + 7 * (u32)i; e->x = p[0]; e->y = p[1]; e->n = (p[2] & 0x7F) + 1; e->v = p[2] >> 7; e->d = (p[3] | p[4] << 8) & 0x1FF; e->dx = p[5]; e->dy = p[6]; guarded(e); return 1; }
    i -= n;
    for (int k = first_way[m]; k < NWAY && ways[k].m == m; k++) if (!i--) { const Way *w = &ways[k]; e->x = w->x; e->y = w->y; e->d = w->d; e->dx = w->dx; e->dy = w->dy; e->c = w->c; return 1; }
    for (int k = 0; k < NSTEP; k++) if (steps[k].map == m && !(steps[k].how & H_TEXT) && !i--) { e->x = steps[k].x; e->y = steps[k].y; e->d = -1; e->goal = k;
        const u8 *o = pram + 0x867 + 41 * steps[k].who;            // people walk about: where that one is now
        if (steps[k].who && m == map_now && !(o[0] & 0x40) && ram16(o, 34) != 0x5EB3) for (int j = 16; j < 48; j++) { const u8 *q = pram + 0x867 + 41 * j; if (q[0] & 0x40 && !memcmp(q + 34, o + 34, 3)) { o = q; break; } }     // somebody else says the same
        if (steps[k].who && m == map_now && o[0] & 0x40) { e->x = (ram16(o, 3) + 8) >> 4 & 255; e->y = (ram16(o, 6) + 8) >> 4 & 255; }
        return 1; }
    return 0;
}
static int seen_who(int n) {
    const u8 *o = pram + 0x867 + 41 * n; if (o[0] & 0x40) return 1;
    if (ram16(o, 34) == 0x5EB3) return 0;
    for (int j = 16; j < 48; j++) if (o[41 * (j - n)] & 0x40 && !memcmp(o + 41 * (j - n) + 34, o + 34, 3)) return 1;
    return 0;
}
static int exit_open(const Exit *e) { if (e->c) for (int i = 0; i < 4; i++) if (e->c[i] != 0xFFFF && !holds(e->c[i], -1)) return 0; return 1; }
static int leads_to(int g, int ruin) {
    if (ruin) for (unsigned i = 0; i < sizeof leads_ruin / sizeof *leads_ruin; i += 2) if (leads_ruin[i] == g) return leads_ruin[i + 1];
    return leads[g];
}

// ------------------------------------------------------------------ where the player can walk from here (the rules of C048C1 and C04E48)
static u8 seen[0x10000]; static u16 todo[0x20000], len[0x10000];       // len: steps from the player
static int fw, fh; static const u8 *ftile, *fprop;
#define PA(x, y) fprop[ftile[(y) << 8 | (x)]]
#define PB(x, y) fprop[0x100 + ftile[(y) << 8 | (x)]]
static int todo_n, len_here;
static void step_to(int x, int y, int z, int a) {
    if (!(a & 4) && (a & 3) != 3) z = a & 3 ? a & 3 : 2;
    int t = PA(x, y); if (!(t & 4) && (t & 3) != 3) z = t & 3 ? t & 3 : 2;
    if (seen[y << 8 | x] & z) return;
    if (!seen[y << 8 | x]) len[y << 8 | x] = (u16)(len_here + 1);
    seen[y << 8 | x] |= (u8)z;
    if (todo_n < 0x20000) todo[todo_n++] = (u16)(y << 8 | x);
}
static void walk_field(int m, int px0, int py0) {
    static u8 door[0x2000]; Exit e; int gate = m == 0x14 && flag(0x03) && !flag(0x48), post = m == 0xF2 && flag(0x62B);       // guards turn everybody back at the gate of Narshe, and below the factory of Vector
    memset(seen, 0, sizeof seen); memset(door, 0, sizeof door); todo_n = 0;
    for (int i = 0; exit_get(m, i, &e); i++) if (!e.c && e.goal < 0) for (int k = 0; k < e.n; k++) { int p = ((e.y + (e.v ? k : 0)) & 255) << 8 | ((e.x + (e.v ? 0 : k)) & 255); door[p >> 3] |= (u8)(1 << (p & 7)); }
    int a = PA(px0, py0), z0 = !(a & 4) && (a & 3) != 3 ? a & 3 : pram[0xB2] & 1;    // 1 upper, 2 lower
    if (!z0) z0 = 2;
    seen[py0 << 8 | px0] = (u8)z0; len[py0 << 8 | px0] = 0; todo[todo_n++] = (u16)(py0 << 8 | px0);
    for (int i = 0; i < todo_n; i++) {
        int p = todo[i], x = p & 255, y = p >> 8, b; len_here = len[p];
        a = PA(x, y); b = PB(x, y); int stop = i && door[p >> 3] >> (p & 7) & 1;      // under a bridge (z = 2) no door or trigger works
        for (int z = 1; z < 3; z++) if (seen[p] & z && !(stop && !(a & 4 && z == 2))) for (int d = 0; d < 4; d++) {
            static const signed char DX[4] = { 0, 1, 0, -1 }, DY[4] = { -1, 0, 1, 0 }; static const u8 BIT[4] = { 8, 1, 4, 2 };
            int nx = x + DX[d], ny = y + DY[d];
            if (DX[d] && a & 0xC0 && !(a & 4 && z == 2)) {      // stairs that go up or down sideways
                int up = (DX[d] > 0) == !(a & 0x80), sy = up ? y - 1 : y + 1, q = a & 0x80 ? 0x80 : 0x40;
                if (nx >= 0 && nx < fw && sy >= 0 && sy < fh) { int t = PA(nx, sy); if (t & q && t != 0xF7) { step_to(nx, sy, z, a); continue; } }
            }
            if (!(b & BIT[d]) || nx < 0 || ny < 0 || nx >= fw || ny >= fh) continue;
            int t = PA(nx, ny);
            if ((t & 7) == 7) continue;
            if (a & 4) { if (t & (z & 1 ? 2 : 1)) continue; }
            else if ((t & 3) != 3) { if ((a & 3) == 3) { if (t & 4) continue; } else if (((a & 3) ^ 3) & t) continue; }
            if ((gate && ny == 50 && nx > 36 && nx < 40) || (post && ny == 39 && nx > 55 && nx < 59)) continue;
            step_to(nx, ny, z, a);
        }
    }
}
// on the world map: how to walk to a point. seen[] gets the direction to take from every tile, 0: no way
static int world_ok(int p) { return !(rom16(0x2E9B14 + (world_id == 1 ? 0x200u : 0u) + 2u * wmap[p]) & 0x10); }
static void walk_world(int x, int y) {
    static u8 door[0x2000]; Exit e;
    memset(seen, 0, sizeof seen); memset(door, 0, sizeof door); todo_n = 0;
    for (int i = 0; exit_get(world_id, i, &e); i++) if (e.goal < 0 && exit_open(&e)) for (int k = 0; k < e.n; k++) { int p = ((e.y + (e.v ? k : 0)) & 255) << 8 | ((e.x + (e.v ? 0 : k)) & 255); door[p >> 3] |= (u8)(1 << (p & 7)); }
    for (int dy = -1; dy < 2; dy++) for (int dx = -1; dx < 2; dx++) if (!dx || !dy) { int p = (y + dy & 255) << 8 | (x + dx & 255); if ((!dx && !dy) || world_ok(p)) { seen[p] = (u8)(!dx && !dy ? 5 : dy ? (dy < 0 ? 3 : 1) : dx < 0 ? 2 : 4); len[p] = 0; if (todo_n < 0x20000) todo[todo_n++] = (u16)p; } }
    for (int i = 0; i < todo_n; i++) {
        static const short D[4] = { 0x100, -1, -0x100, 1 };         // seen: 1 go up, 2 go right, 3 go down, 4 go left
        int p = todo[i];
        if (door[p >> 3] >> (p & 7) & 1 && p != (y << 8 | x)) continue;           // that way leads into a town or cave
        for (int d = 0; d < 4; d++) { int q = d & 1 ? (p & 0xFF00) | ((p + D[d]) & 255) : (p + D[d]) & 0xFFFF; if (!seen[q] && world_ok(q)) { seen[q] = (u8)(d + 1); len[q] = (u16)(len[p] + 1); todo[todo_n++] = (u16)q; } }
    }
}

static int seen_near(int x, int y) { return seen[y << 8 | ((x + 1) & 255)] || seen[y << 8 | ((x - 1) & 255)] || seen[((y + 1) & 255) << 8 | x] || seen[((y - 1) & 255) << 8 | x]; }
// ------------------------------------------------------------------ the way
static u16 exlen[64]; static u8 exat[64];                  // of the exits here: how far, and which tile of a wide one is nearest
static int near_seen(int n, const Exit *e, int npc) {
    int best = 0xFFFF;
    for (int k = 0; k < e->n; k++) {
        int x = e->x + (e->v ? 0 : k), y = e->y + (e->v ? k : 0);
        static const signed char O[9][2] = { { 0, 0 }, { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 2, 0 }, { -2, 0 }, { 0, 2 }, { 0, -2 } };
        int blocked = x >= fw || y >= fh || ((PA(x, y) & 7) == 7 && e->n < 4);         // (a closed door opens; a long way out behind trees does not)
        for (int i = 0; i < (npc ? 9 : blocked ? 5 : 1); i++) {
            int X = x + O[i][0], Y = y + O[i][1];
            if (X >= 0 && Y >= 0 && X < fw && Y < fh && (i || !(PA(X, Y) & 4) ? seen[Y << 8 | X] : seen[Y << 8 | X] & 1) && len[Y << 8 | X] < best) { best = len[Y << 8 | X]; exat[n] = (u8)k; }
        }
    }
    if (best > 1000) best = best == 0xFFFF ? best : 1000;
    exlen[n] = (u16)best;
    return best != 0xFFFF;
}
// cheapest way from here to step s; returns its cost, or -1. *out = the exit to take, or the goal when it is on this map
static u32 dist[NAT]; static s16 from[NAT]; static u8 wait[NAT];
static int way_first;
static int find_way(int map, u64 mask, int s, int ruin, Exit *out) {
    static u16 q[NAT + 1]; int qa = 0, qb = 0, best = 0x7FFFFFFF, first = -1, tm = steps[s].map; Exit e;
    memset(dist, 0xFF, sizeof dist); memset(wait, 0, sizeof wait);
    int ship = pram[0x1EB7] & 2 || (map < 2 && pram[0x20] == 1), air = steps[s].how & H_AIR || ship;        // the airship stands somewhere on the world map
    for (int at = -1;;) {
        int m = at < 0 ? map : at_map[at], d = at < 0 ? 0 : (int)dist[at]; u64 k = at < 0 ? mask : at_exits[at];
        if (d < best) for (int i = 0; exit_get(m, i, &e); i++) {
            if (e.goal >= 0 ? e.goal != s : !exit_open(&e)) continue;
            int c = d + 1024 * (i < 64 && k >> i & 1 ? 1 : i < 64 && air && m < 2 && air_exits[m] >> i & 1 ? 2 : FAR) + (at < 0 && i < 64 && mask >> i & 1 ? exlen[i] : 0);      // of two equal ways the nearer one
            if (e.goal == s) { if (c < best) { best = c; first = at < 0 ? i : from[at]; } continue; }
            if (map > 2 && e.d == map && e.dx < fw && e.dy < fh && seen[e.dy << 8 | e.dx]) continue;     // only back to where the player already is
            int n = leads_to(exit_base[m] + i, ruin);
            if (n == 0xFFFF || (u32)c >= dist[n]) continue;
            dist[n] = (u32)c; from[n] = (s16)(at < 0 ? i : from[at]);
            if (!wait[n]) { wait[n] = 1; q[qb] = (u16)n; qb = (qb + 1) % (NAT + 1); }
        }
        if (qa == qb) break;
        at = q[qa]; qa = (qa + 1) % (NAT + 1); wait[at] = 0;
    }
    (void)tm;
    if (first < 0) return -1;
    exit_get(map, first, out);
    int at = first < 64 && mask >> first & 1 ? exat[first] : (out->n - 1) / 2;
    if (out->v) out->y += at; else out->x += at;
    out->n = 1; way_first = first;
    return best / 1024;
}

static int next_step(int map) {
    int from_ = 0;
    // the story goes on: when a later part is done, so are the earlier ones
    for (int i = 0; i < NSTEP; i++) {
        const Step *s = &steps[i];
        if (s->how & (H_FREE | H_NEAR) || (s->when[0] & 0xFFF8) == 0x2000 || (s->when[0] & 0xC000) == 0x4000 || s->done[0] >= 0xF0) continue;
        if (flag(s->done[0])) from_ = i + 1;
    }
    for (int i = from_; i < NSTEP; i++) if (!done(&steps[i], map) && ready(&steps[i], map)) return i;
    return -1;
}
static void place_name(char *o, u32 i);
static int map_place(int m) { return m < 3 ? -1 : g_rom[0x2D8F00 + 33 * (m >= 0x78 && m <= 0x7E ? 0x11D : m)]; }

// how many doors a map is away from the world map: a door to a smaller number is a way out
static u8 deep[416]; static u16 outer[416];         // and the map that its first door was found on
static void depths(void) {
    Exit e; memset(deep, 255, sizeof deep); deep[0] = deep[1] = 0;
    for (int d = 0, more = 1; more && d < 40; d++) { more = 0; for (int m = 0; m < 415; m++) if (deep[m] == d) for (int i = 0; exit_get(m, i, &e); i++) if (e.goal < 0 && e.d > 2 && e.d < 415 && deep[e.d] == 255) { deep[e.d] = (u8)(d + 1); outer[e.d] = (u16)m; more = 1; } }
}

// "%s, to %s" or, when that is too wide for the box, without the first word
static void say_where(const char *form, const char *a, const char *b, const char *shorter) {
    snprintf(goal.where, sizeof goal.where, form, a, b); if (text_w(&font_11, goal.where) > 174) snprintf(goal.where, sizeof goal.where, shorter, form[4] == 't' ? b : a);
}
static void tables(void) {
    if (first_way[415]) return;
    for (int m = 0, k = 0; m < 416; m++) { while (k < NWAY && ways[k].m < m) k++; first_way[m] = k; } first_way[415] = NWAY; depths();
}
static void guide(int map, int x, int y) {
    static struct { int map, x, y, pick, age; u8 flags[0xE0]; } last = { -1, 0, 0, 0, 0, { 0 } };
    if (map == last.map && x == last.x && y == last.y && pick == last.pick && last.age++ < 8 && !memcmp(last.flags, pram + 0x1E80, sizeof last.flags)) return;
    tables();
    if (map > 2) { ftile = pram + 0x10000; fprop = pram + 0x7600; fw = pram[0x86] + 1; fh = pram[0x87] + 1; if (map == last.map && (PA(x, y) & 7) == 7) return; }     // between two tiles of a slope
    last.map = map; last.x = x; last.y = y; last.age = 0; memcpy(last.flags, pram + 0x1E80, sizeof last.flags);
    int ruin = flag(0xA4), world = map < 3; Exit e, w; map_now = map;
    memset(&goal, 0, sizeof goal); goal.what = "";
    u64 mask = 0; memset(at_hand, 0, sizeof at_hand);
    if (world) {
        if (map != 2 && world_id == map) walk_world(x, y);
        if (map != 2 && world_id == map) for (int i = 0; i < 64 && exit_get(map, i, &e); i++) if (e.goal < 0 || world_ok(e.y << 8 | e.x)) for (int k = 0; k < e.n && !(mask >> i & 1); k++)
            for (int o = 0; o < 5; o++) {
                static const signed char O[5][2] = { { 0, 0 }, { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } }; int p = ((e.y + (e.v ? k : 0) + O[o][1]) & 255) << 8 | ((e.x + (e.v ? 0 : k) + O[o][0]) & 255);
                if (seen[p] && !(mask >> i & 1)) { mask |= 1ull << i; exlen[i] = (u16)((len[p] > 1000 ? 1000 : len[p]) + (o ? 3 : 0)); exat[i] = (u8)k; }
            }
    } else {
        walk_field(map, x, y);
        for (int i = 0; i < 64 && exit_get(map, i, &e); i++) if (near_seen(i, &e, e.goal >= 0 && steps[e.goal].how & H_NPC)) { mask |= 1ull << i; if (e.goal >= 0) at_hand[e.goal] = !steps[e.goal].who || seen_who(steps[e.goal].who); }
    }
    int s = next_step(map);
    if (s < 0) { last.pick = pick; return; }
    if (steps[s].how & H_FREE) {                    // any order: the box can be tapped
        int list[32], n = 0;
        for (int i = s; i < NSTEP && n < 32; i++) if (steps[i].how & H_FREE && !done(&steps[i], map) && ready(&steps[i], map)) list[n++] = i;
        pick %= n; s = list[pick]; goal.more = n > 1;
    }
    last.pick = pick;
    if (map == 2 || (world && world_id != map)) { goal.what = steps[s].what; goal.step = s; return; }
    int c = steps[s].how & H_TEXT ? -1 : find_way(map, mask, s, ruin, &e);
    if (steps[s].how & H_NEAR) for (int i = s + 1; i < NSTEP; i++) if (steps[i].how & H_NEAR && !done(&steps[i], map) && ready(&steps[i], map)) {
        int d = find_way(map, mask, i, ruin, &w); if (d >= 0 && (c < 0 || d < c)) { c = d; s = i; e = w; }
    }
    goal.what = steps[s].what; goal.step = s;
    if (steps[s].how & H_TEXT) return;
    if (map == 0x31 && c >= 0 && e.d == 0x32) {         // the lights in the mine of Narshe: only one way over the floor is safe, from spot to spot
        static const u8 SAFE[][3] = { { 0, 110, 23 }, { 1, 106, 20 }, { 3, 109, 20 }, { 4, 109, 17 }, { 9, 112, 17 }, { 16, 112, 20 }, { 6, 113, 20 },
            { 7, 113, 23 }, { 2, 116, 23 }, { 21, 116, 20 }, { 8, 116, 16 }, { 18, 112, 16 }, { 17, 112, 13 } };
        u32 at = ram16(pram, 0x1FC2); if (y > 12) for (unsigned i = 0; i < sizeof SAFE / sizeof *SAFE; i++) if (SAFE[i][0] == at) {
            goal.on = 1; goal.d = -1; goal.x = SAFE[i][1]; goal.y = SAFE[i][2]; goal.spot = 1; goal.say = "GO HERE"; snprintf(goal.where, sizeof goal.where, "Walk from dot to dot"); return; }
    }
    int gp = map_place(steps[s].map), hp = map_place(map); char nm[40];
    if (world && ((c >= 0 && (e.d == 6 || e.d == 11)) || (c >= 0 && pram[0x20] != 1 && !(way_first < 64 && mask >> way_first & 1)))) {       // too far to walk: first to the airship
        int ax = pram[0x1F62], ay = pram[0x1F63]; nm[0] = 0; if (gp > 0) place_name(nm, (u32)gp);
        if (e.d == 6 || e.d == 11) snprintf(goal.where, sizeof goal.where, pram[0x20] == 1 ? "Press X to go inside" : "In the airship: X in the air");
        else if (!(pram[0x1EB7] & 2) && pram[0x20] != 1) snprintf(goal.where, sizeof goal.where, nm[0] ? "In %s" : "%s", nm);
        else if (nm[0]) say_where("%s, by %s", nm, "airship", "Fly: %s"); else snprintf(goal.where, sizeof goal.where, "By airship");
        if (pram[0x20] != 1 && pram[0x1EB7] & 2 && (seen[ay << 8 | ax] || seen_near(ax, ay))) { goal.on = 1; goal.ship = 1; goal.d = -1; goal.x = ax; goal.y = ay; goal.say = "GO HERE"; }
        return;
    }
    nm[0] = 0; if (gp > 0 && gp != hp) place_name(nm, (u32)gp);
    int sure = way_first < 64 && mask >> way_first & 1;                    // the player can walk to it; if not, a puzzle or an event has to open the way
    if (c >= 0) {
        goal.on = sure ? 1 : world ? 0 : 2;      /* 2: draw_field shows it only when it lies in the same room */
        goal.d = e.d; goal.dx = e.dx; goal.dy = e.dy; goal.x = e.x; goal.y = e.y; goal.leave = e.goal < 0 && !world;
        goal.here = goal.leave && e.d != 0x1FF && e.d > 2 && map_place(e.d) == hp;     // a door inside the same place
        goal.say = goal.leave ? e.d > 2 && e.d < 415 && deep[e.d] >= deep[map] ? "GO HERE" : "LEAVE HERE" : e.goal >= 0 && steps[s].how & H_TALK ? "TALK HERE" : e.goal >= 0 && steps[s].how & H_SLEEP ? "SLEEP HERE" : "GO HERE";
        int dx = goal.x - x, dy = goal.y - y;
        if (world) { dx = ((dx + 128) & 255) - 128; dy = ((dy + 128) & 255) - 128; }
        if (dx > 2 * (dy < 0 ? -dy : dy) || -dx > 2 * (dy < 0 ? -dy : dy)) dy = 0; else if (dy > 2 * (dx < 0 ? -dx : dx) || -dy > 2 * (dx < 0 ? -dx : dx)) dx = 0;
        const char *cp = rpg_compass(dx, dy);
        if (!cp[0]) snprintf(goal.where, sizeof goal.where, "Right here");
        else if (goal.leave && nm[0]) say_where("%s, to %s", cp, nm, "To %s");
        else if (nm[0]) say_where("%s, %s", nm, cp, "In %s");
        else {      // the dot has no words of its own: say here what to do at it, unless the goal's text does
            const char *t = steps[s].what, *k = goal.leave ? "Exit: " : world ? "" : steps[s].how & H_TALK && !strstr(t, "Talk") && !strstr(t, "Ask") && !strstr(t, "Tell") ? "Talk: " : "";
            snprintf(goal.where, sizeof goal.where, "%s%s of here", k, cp);
        }
    } else if (nm[0]) snprintf(goal.where, sizeof goal.where, "In %s", nm);
    if (goal.more && !goal.where[0]) snprintf(goal.where, sizeof goal.where, "Tap for another goal");
}
