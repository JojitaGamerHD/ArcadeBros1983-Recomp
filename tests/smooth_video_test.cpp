#include "smooth_video.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); return 1; } } while (0)
constexpr uint32_t BG = 0xff102030u;
constexpr uint32_t RED = 0xffef3020u;
constexpr uint32_t GREEN = 0xff30ed20u;
constexpr int SW = 256 * 6;
constexpr int SH = 240 * 6;

void blank(ArcadeSmoothFrame &f) {
    std::memset(&f, 0, sizeof(f));
    std::fill_n(f.background, ARCADE_SMOOTH_PIXELS, BG);
    std::fill_n(f.native, ARCADE_SMOOTH_PIXELS, BG);
    std::fill_n(f.oam, 256, uint8_t(255));
    std::fill_n(f.mask, 240, uint8_t(0x1e));
    f.palette[17] = RED;
    f.palette[18] = GREEN;
    f.palette[21] = GREEN;
    f.scene = 1;
    f.eligible = 1;
}
void sprite(ArcadeSmoothFrame &f, int slot, int x, int y, int group = 0, uint8_t attr = 0) {
    f.oam[slot * 4] = uint8_t(y - 1);
    f.oam[slot * 4 + 1] = 0;
    f.oam[slot * 4 + 2] = attr;
    f.oam[slot * 4 + 3] = uint8_t(x);
    f.group[slot] = uint8_t(group);
    if (group) {
        f.group_active[group] = 1;
        f.group_x[group] = int16_t(x);
        f.group_y[group] = int16_t(y);
    }
    std::fill_n(f.chr, 8, uint8_t(255));
}
uint64_t hash(const uint32_t *p) {
    uint64_t value = 1469598103934665603ull;
    for (int i = 0; i < SW * SH; ++i) value = (value ^ p[i]) * 1099511628211ull;
    return value;
}
size_t count(const uint32_t *p, uint32_t color) {
    return size_t(std::count(p, p + SW * SH, color));
}

// Check each compact texture, then compare its nearest-neighbor expansion
// on the common grid used by the geometry and outline assertions below.
const uint32_t *render_on_test_grid(const ArcadeSmoothFrame *from, const ArcadeSmoothFrame *to,
                                    unsigned numerator, unsigned denominator, int *w, int *h) {
    const uint32_t *pixels = arcade_smooth_render_pair(from, to, numerator, denominator, w, h);
    if (!pixels) return nullptr;
    const int scale = numerator ? int(denominator) : 1;
    if (*w != 256 * scale || *h != 240 * scale) return nullptr;
    const int step = 6 / scale;
    static std::vector<uint32_t> expanded(SW * SH);
    for (int y = 0; y < SH; ++y)
        for (int x = 0; x < SW; ++x)
            expanded[y * SW + x] = pixels[(y / step) * *w + x / step];
    *w = SW;
    *h = SH;
    return expanded.data();
}

int main() {
    auto a = std::make_unique<ArcadeSmoothFrame>();
    auto b = std::make_unique<ArcadeSmoothFrame>();
    int w, h;
    blank(*a); sprite(*a,0,30,40,1); *b = *a;
    b->group_x[1] = 34; b->oam[3] = 34;
    auto p = render_on_test_grid(a.get(),b.get(),0,1,&w,&h);
    CHECK(p && w == SW && h == SH);
    CHECK(count(p,RED) == 64u*36u);
    const auto h0 = hash(p);
    p = render_on_test_grid(a.get(),b.get(),1,3,&w,&h);
    CHECK(p && p[40*6*SW + 188] == RED && p[40*6*SW + 187] == BG);
    const auto h1 = hash(p);
    p = render_on_test_grid(a.get(),b.get(),1,2,&w,&h);
    CHECK(p && p[40*6*SW + 192] == RED && p[40*6*SW + 191] == BG);
    CHECK(count(p,RED) == 64u*36u); // no old image or translucent duplicate
    const auto h2 = hash(p);
    p = render_on_test_grid(a.get(),b.get(),2,3,&w,&h);
    CHECK(p && p[40*6*SW + 196] == RED);
    const auto h3 = hash(p);
    CHECK(h0 != h1 && h0 != h2 && h0 != h3 && h1 != h2 && h1 != h3 && h2 != h3);

    // A composite entity keeps its tile spacing when OAM slots are reassigned.
    sprite(*a,1,38,40,1); a->group_x[1] = 30;
    *b = *a; b->group_x[1] = 34;
    b->oam[3] = 42; b->oam[7] = 34; // slot order changed, identity did not
    p = render_on_test_grid(a.get(),b.get(),1,2,&w,&h);
    CHECK(p && count(p,RED) == 128u*36u);
    CHECK(p[40*6*SW+192] == RED && p[40*6*SW+239] == RED && p[40*6*SW+240] == RED);

    blank(*a); sprite(*a,0,254,40,1); *b = *a;
    b->group_x[1] = 2; b->oam[3] = 2;
    p = render_on_test_grid(a.get(),b.get(),1,2,&w,&h);
    CHECK(p && p[40*6*SW] == RED && p[40*6*SW+128*6] == BG);
    b->group_x[1] = 40;
    CHECK(!render_on_test_grid(a.get(),b.get(),1,2,&w,&h));
    *b = *a; b->scene = 2;
    CHECK(!render_on_test_grid(a.get(),b.get(),1,2,&w,&h));
    *b = *a; b->oam[0] = 255;
    CHECK(!render_on_test_grid(a.get(),b.get(),1,2,&w,&h));
    *b = *a; b->group_active[1] = 0;
    CHECK(!render_on_test_grid(a.get(),b.get(),1,2,&w,&h));
    CHECK(!render_on_test_grid(a.get(),a.get(),1,5,&w,&h));

    // Priority arbitration must hide a later front sprite when the earlier
    // sprite is behind the opaque background at the same location.
    blank(*a); sprite(*a,0,20,40,0,0x20); sprite(*a,1,20,40,0,1);
    a->bg_opaque[40*256+20] = 1; *b = *a;
    p = render_on_test_grid(a.get(),b.get(),1,2,&w,&h);
    CHECK(p && p[40*6*SW+20*6] == BG && p[40*6*SW+21*6] == RED);
    CHECK(count(p,GREEN) == 0);

    blank(*a);
    for (int i = 0; i < 9; ++i) sprite(*a,i,20+i*10,40);
    *b = *a; p = render_on_test_grid(a.get(),b.get(),1,2,&w,&h);
    CHECK(p && count(p,RED) == 8u*64u*36u);
    CHECK(p[40*6*SW+100*6] == BG);

    blank(*a); sprite(*a,0,0,40); std::fill_n(a->mask,240,uint8_t(0x18));
    *b = *a; p = render_on_test_grid(a.get(),b.get(),1,2,&w,&h);
    CHECK(p && count(p,RED) == 0);
    std::fill_n(a->mask,240,uint8_t(0x1c)); *b = *a;
    p = render_on_test_grid(a.get(),b.get(),1,2,&w,&h);
    CHECK(p && count(p,RED) == 64u*36u);

    blank(*a); sprite(*a,0,40,40); std::fill_n(a->chr,8192,uint8_t(0));
    a->chr[0] = 0x80; a->oam[2] = 0xc0; *b = *a;
    p = render_on_test_grid(a.get(),b.get(),1,2,&w,&h);
    CHECK(p && count(p,RED) == 36 && p[47*6*SW+47*6] == RED);

    blank(*a); sprite(*a,0,40,40); std::fill_n(a->chr,8192,uint8_t(0));
    std::fill_n(a->sprite16,240,uint8_t(1)); a->oam[1] = 1;
    a->chr[0x1000] = 0x80;
    a->chr[0x1010+8] = 0x80;
    *b = *a; p = render_on_test_grid(a.get(),b.get(),1,2,&w,&h);
    CHECK(p && p[40*6*SW+40*6] == RED && p[48*6*SW+40*6] == GREEN);

    // Exact source at alpha zero can use the real hardware frame directly.
    a->native_valid = 1; a->native[0] = GREEN; *b = *a;
    p = render_on_test_grid(a.get(),b.get(),0,1,&w,&h);
    CHECK(p && p[0] == GREEN && p[SW*6+6] == BG && count(p,GREEN) == 36);
    // Character identity, not palette/RGB equality, chooses replacements.
    blank(*a); sprite(*a,0,20,40,1); sprite(*a,1,40,40,2); sprite(*a,2,60,40,3);
    a->native_valid=1; a->color_enabled=3;
    a->player_colors[0][0]=0xffaa00aau; a->player_colors[1][0]=0xff00aaaau;
    *b=*a;
    p=render_on_test_grid(a.get(),b.get(),0,1,&w,&h);
    CHECK(p && p[40*6*SW+20*6]==0xffaa00aau && p[40*6*SW+40*6]==0xff00aaaau);
    CHECK(p[40*6*SW+60*6]==RED && p[0]==BG); // same original RGB, enemy and background unchanged
    for (unsigned d=2;d<=3;++d) {
        p=render_on_test_grid(a.get(),b.get(),1,d,&w,&h);
        CHECK(p && count(p,0xffaa00aau)==64u*36u && count(p,0xff00aaaau)==64u*36u);
    }
    a->oam[2]=0x20; a->bg_opaque[40*256+20]=1; *b=*a;
    p=render_on_test_grid(a.get(),b.get(),0,1,&w,&h); CHECK(p && p[40*6*SW+20*6]==BG);
    a->eligible=0; CHECK(!render_on_test_grid(a.get(),b.get(),0,1,&w,&h));

    constexpr uint32_t PHOTO = 0xff402080u;
    constexpr uint32_t BLACK = 0xff000000u;
    std::vector<uint32_t> backdrop(ARCADE_SMOOTH_PIXELS, PHOTO);
    blank(*a); sprite(*a,0,20,40,1,0x20);
    a->backdrop = backdrop.data();
    a->native_valid = 1;
    a->bg_opaque[40*256+20] = 1;
    a->bg_opaque[40*256+22] = 1;
    a->mask[39] &= ~0x08;
    *b = *a; b->group_x[1] = 24; b->oam[3] = 24;
    p = render_on_test_grid(a.get(), b.get(), 0, 2, &w, &h);
    CHECK(p && p[39*6*SW] == BG && p[40*6*SW] == PHOTO);
    CHECK(p[40*6*SW+20*6] == BG && p[40*6*SW+21*6] == RED);
    p = render_on_test_grid(a.get(), b.get(), 1, 2, &w, &h);
    CHECK(p && p[40*6*SW+21*6] == BLACK && p[40*6*SW+19*6] == PHOTO);
    CHECK(p[40*6*SW+22*6] == BG && p[40*6*SW+23*6] == RED);

    // Closing a hole uses the whole actor, including adjacent sprite tiles.
    std::vector<uint8_t> sprite_pixels(ARCADE_SMOOTH_PIXELS), holes(ARCADE_SMOOTH_PIXELS);
    std::vector<uint8_t> outline(ARCADE_SMOOTH_PIXELS);
    uint8_t sprite_groups[64] = {3, 2};
    for (int y = 40; y <= 44; ++y) {
        for (int x = 20; x <= 30; ++x) {
            if (y == 40 || y == 44 || x == 20 || x == 30)
                sprite_pixels[y*256 + x] = (3 << 2) | 1;
        }
    }
    sprite_pixels[0] = 1; // A visible sprite without an interpolation group.
    arcade_sprite_backdrop_masks(sprite_pixels.data(), sprite_groups, nullptr, holes.data(), outline.data());
    CHECK(holes[42*256+28] == 3 && holes[42*256+20] == 0 && holes[42*256+19] == 0);
    CHECK(outline[257] && !outline[2] && !outline[255]);
    CHECK(outline[39*256+19] && !outline[38*256+19] && !outline[42*256+27]);
    sprite_pixels[44*256+29] = 0;
    arcade_sprite_backdrop_masks(sprite_pixels.data(), sprite_groups, nullptr, holes.data(), outline.data());
    CHECK(holes[42*256+28] == 0);
    sprite_pixels[52*256+20] = (3 << 2) | 1;
    sprite_pixels[52*256+21] = sprite_pixels[52*256+22] = (2 << 2) | 1;
    arcade_sprite_backdrop_masks(sprite_pixels.data(), sprite_groups, nullptr, holes.data(), outline.data());
    CHECK(!outline[52*256+20] && outline[52*256+21] && !outline[52*256+22]);
    std::swap(sprite_groups[0], sprite_groups[1]);
    arcade_sprite_backdrop_masks(sprite_pixels.data(), sprite_groups, nullptr, holes.data(), outline.data());
    CHECK(outline[52*256+20] && !outline[52*256+21] && !outline[52*256+22]);

    // The dark interior travels with the actor in a subframe; terrain is fixed.
    blank(*a); sprite(*a,0,20,40,3);
    std::fill_n(a->chr, 8, uint8_t(0));
    a->chr[0] = a->chr[4] = 0xf8;
    a->chr[1] = a->chr[2] = a->chr[3] = 0x88;
    std::fill(holes.begin(), holes.end(), uint8_t(0));
    holes[42*256+22] = 3;
    std::vector<uint8_t> terrain(ARCADE_SMOOTH_PIXELS);
    terrain[41*256+50] = 1;
    a->backdrop = backdrop.data();
    a->backdrop_tiles = terrain.data();
    a->backdrop_sprite_holes = holes.data();
    *b = *a; b->group_x[3] = 24; b->oam[3] = 24;
    p = render_on_test_grid(a.get(), b.get(), 1, 2, &w, &h);
    CHECK(p && p[42*6*SW+24*6] == BG && p[42*6*SW+25*6] == BLACK);
    CHECK(p[42*6*SW+22*6] == RED);
    CHECK(p[41*6*SW+50*6] == BG && p[41*6*SW+51*6] == PHOTO);

    // Fractional motion moves the whole outline and never leaves a seam
    // between two tiles, including where another sprite crosses the border.
    blank(*a); sprite(*a,0,20,40,1); sprite(*a,1,28,40,1);
    a->group_x[1] = 20;
    a->backdrop = backdrop.data();
    *b = *a; b->group_x[1] = 21; b->group_y[1] = 41;
    b->oam[3] = 21; b->oam[7] = 29;
    b->oam[0] = b->oam[4] = 40;
    for (unsigned d = 2; d <= 3; ++d) {
        for (unsigned n = 1; n < d; ++n) {
            p = render_on_test_grid(a.get(), b.get(), n, d, &w, &h);
            CHECK(p && count(p, RED) == 128u*36u && count(p, BLACK) == 52u*36u);
            const int shift = int(n) * (6 / int(d));
            const int top = 40*6 + shift, left = 20*6 + shift;
            CHECK(p[(top-6)*SW+left-6] == BLACK && p[(top-7)*SW+left-6] == PHOTO);
            CHECK(p[top*SW+left-7] == PHOTO && p[top*SW+left-6] == BLACK);
            CHECK(p[top*SW+left+47] == RED && p[top*SW+left+48] == RED);
        }
    }
    sprite(*a,2,36,40,0,1); sprite(*b,2,36,40,0,1);
    p = render_on_test_grid(a.get(), b.get(), 1, 2, &w, &h);
    CHECK(p && p[40*6*SW+36*6] == BLACK && p[40*6*SW+38*6] == GREEN);
    CHECK(p[41*6*SW+36*6] == RED);

    // The seam belongs to the foreground actor even when its group number
    // is greater. Contact with terrain does not drop the silhouette.
    blank(*a); sprite(*a,0,20,40,4); sprite(*a,1,27,40,1,1);
    a->backdrop = backdrop.data();
    *b = *a;
    p = render_on_test_grid(a.get(), b.get(), 1, 3, &w, &h);
    CHECK(p && p[43*6*SW+27*6] == RED && p[43*6*SW+28*6] == BLACK &&
          p[43*6*SW+29*6] == GREEN);
    blank(*a); sprite(*a,0,27,40,1,1); sprite(*a,1,20,40,4);
    a->backdrop = backdrop.data();
    *b = *a;
    p = render_on_test_grid(a.get(), b.get(), 1, 2, &w, &h);
    CHECK(p && p[43*6*SW+25*6] == RED && p[43*6*SW+26*6] == BLACK &&
          p[43*6*SW+27*6] == GREEN);

    blank(*a); sprite(*a,0,20,40,3);
    a->backdrop = backdrop.data();
    a->backdrop_terrain = terrain.data();
    a->bg_opaque[43*256+28] = a->bg_opaque[43*256+29] = 1;
    a->bg_opaque[42*256+28] = 1;
    terrain[43*256+28] = terrain[43*256+29] = 1;
    *b = *a;
    p = render_on_test_grid(a.get(), b.get(), 1, 3, &w, &h);
    CHECK(p && p[43*6*SW+27*6] == RED && p[43*6*SW+28*6] == BLACK &&
          p[43*6*SW+29*6] == BG && p[42*6*SW+28*6] == BG);

    // A fully hidden sprite must never leave a silhouette across a pipe.
    blank(*a); sprite(*a,0,20,40,0,0x20);
    a->backdrop = backdrop.data();
    for (int y = 40; y < 48; ++y) std::fill_n(a->bg_opaque + y*256+20, 8, uint8_t(1));
    *b = *a;
    p = render_on_test_grid(a.get(), b.get(), 1, 3, &w, &h);
    CHECK(p && count(p, BLACK) == 0 && count(p, RED) == 0);

    // A player can cross HUD glyphs and the timer's black interior without
    // erasing either the original pixels or their one-pixel outline.
    blank(*a); sprite(*a,0,20,40,1);
    a->backdrop = backdrop.data();
    std::vector<uint8_t> hud(ARCADE_SMOOTH_PIXELS);
    a->backdrop_hud = hud.data();
    for (int y = 40; y < 47; ++y) {
        hud[y*256+24] = ARCADE_HUD_OUTLINE;
        std::fill_n(hud.data()+y*256+25, 4, uint8_t(ARCADE_HUD_CONTENT | ARCADE_HUD_OUTLINE));
        hud[y*256+29] = ARCADE_HUD_OUTLINE;
        a->background[y*256+25] = GREEN;
        a->background[y*256+26] = BLACK;
    }
    *b = *a; b->group_x[1] = 22; b->oam[3] = 22;
    for (unsigned denominator = 2; denominator <= 3; ++denominator) {
        p = render_on_test_grid(a.get(), b.get(), 1, denominator, &w, &h);
        CHECK(p && p[43*6*SW+23*6] == RED && p[43*6*SW+24*6] == BLACK);
        CHECK(p[43*6*SW+25*6] == GREEN && p[43*6*SW+26*6] == BLACK &&
              p[43*6*SW+28*6] == BG && p[43*6*SW+29*6] == BLACK);
    }

    std::fill(sprite_pixels.begin(), sprite_pixels.end(), uint8_t(0));
    sprite_pixels[43*256+29] = (3 << 2) | 1;
    arcade_sprite_backdrop_masks(sprite_pixels.data(), sprite_groups, hud.data(), holes.data(), outline.data());
    CHECK(!outline[43*256+30]); // A pixel hidden under the HUD casts no outline.

    // The shadow follows the visible actor at the intermediate position.
    blank(*a); sprite(*a, 0, 20, 40, 1); sprite(*a, 1, 48, 40);
    const std::vector<uint32_t> unshaded(ARCADE_SMOOTH_PIXELS, BG);
    a->shadow_backdrop = unshaded.data();
    a->shadow_core = 0xff081018u;
    a->shadow_edge = 0xff0c1824u;
    std::fill(terrain.begin(), terrain.end(), uint8_t(0));
    std::fill(hud.begin(), hud.end(), uint8_t(0));
    a->bg_opaque[49*256+25] = 1;
    terrain[49*256+26] = 1;
    hud[49*256+27] = ARCADE_HUD_CONTENT;
    a->backdrop_tiles = terrain.data();
    a->backdrop_hud = hud.data();
    *b = *a; b->group_x[1] = 24; b->oam[3] = 24;
    p = render_on_test_grid(a.get(), b.get(), 1, 2, &w, &h);
    CHECK(p && p[40*6*SW+22*6] == RED && p[49*6*SW+22*6] == BG);
    CHECK(p[49*6*SW+24*6] == a->shadow_core && p[49*6*SW+32*6] == a->shadow_edge);
    CHECK(p[49*6*SW+25*6] == BG && p[49*6*SW+26*6] == BG && p[49*6*SW+27*6] == BG);
    CHECK(p[49*6*SW+50*6] == BG);
    a->shadow_core = a->shadow_edge = 0;
    p = render_on_test_grid(a.get(), b.get(), 1, 2, &w, &h);
    CHECK(p && p[49*6*SW+24*6] == BG && p[40*6*SW+22*6] == RED);

    std::puts("PASS geometry, priority, clipping, flips, independent player colors and safe fallback.");
    return 0;
}
