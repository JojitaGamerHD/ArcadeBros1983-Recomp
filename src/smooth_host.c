/* ARCADE_SMOOTH_VIDEO_V090: observe the original game; never write its RAM. */
#include "smooth_host.h"
#include "smooth_video.h"
#include "player_colors.h"
#include "player_sprite.h"
#include "cyc_render.h"
#include "cyc_mod.h"
#ifdef ARCADE_STAGE_EFFECTS
#include "cyc_settings.h"
#endif
#include <string.h>

enum { ENTITIES = 10 };
typedef struct {
    uint8_t oam[256], group[64], active[33];
    int16_t x[33], y[33];
    uint32_t signature[33], scene;
    int valid;
} PreparedSprites;
static PreparedSprites previous, prepared;
static ArcadeSmoothFrame from, to;
static ArcadeVideoStats stats;
static unsigned part, parts = 1, current_scale = 1;
static uint32_t colored_native[256*240];
static bool interpolation;
static bool pair_has_motion;

#ifdef ARCADE_STAGE_EFFECTS
static bool outlines_enabled;
static bool shadows_enabled;
static unsigned shadow_intensity = CYC_DEFAULT_SHADOW_INTENSITY;
static uint32_t game_background[ARCADE_SMOOTH_PIXELS];
static uint32_t shadow_backdrop[ARCADE_SMOOTH_PIXELS];
static uint32_t composed_native[ARCADE_SMOOTH_PIXELS];
static uint8_t backdrop_tiles[ARCADE_SMOOTH_PIXELS];
static uint8_t backdrop_terrain[ARCADE_SMOOTH_PIXELS];
static uint8_t backdrop_hud[ARCADE_SMOOTH_PIXELS];
static uint8_t backdrop_sprite_holes[ARCADE_SMOOTH_PIXELS];
static uint8_t backdrop_sprite_outline[ARCADE_SMOOTH_PIXELS];
static uint8_t shadow_terrain[ARCADE_SMOOTH_PIXELS];
static uint8_t shadow_terrain_previous[ARCADE_SMOOTH_PIXELS];
static bool shadow_backdrop_valid;
/* This cartridge's CHR ROM is fixed for the session. */
static uint8_t tile_holes[512][8];
static bool tile_holes_ready[512];
static uint8_t solid_tile_columns[512];
static uint64_t background_frame;
static uint64_t backdrop_masks_frame;

void arcade_video_set_outlines(bool enabled) {
    if (outlines_enabled == enabled) return;
    outlines_enabled = enabled;
    if (!interpolation && background_frame) cyc_render_capture_background(enabled || shadows_enabled);
}

void arcade_video_set_shadows(bool enabled, unsigned intensity) {
    if (intensity > 100) intensity = 100;
    if (shadows_enabled == enabled && shadow_intensity == intensity) return;
    shadows_enabled = enabled;
    shadow_intensity = intensity;
    shadow_backdrop_valid = false;
    backdrop_masks_frame = 0;
    if (!interpolation && background_frame) cyc_render_capture_background(enabled || outlines_enabled);
}

void arcade_video_set_background_color(uint32_t rgb) {
    const uint32_t color = 0xFF000000u | (rgb & 0xFFFFFFu);
    if (game_background[0] == color) return;
    shadow_backdrop_valid = false;
    backdrop_masks_frame = 0;
    for (unsigned i = 0; i < ARCADE_SMOOTH_PIXELS; ++i)
        game_background[i] = color;
}

static const uint32_t *active_background(void) {
    if ((!outlines_enabled && !shadows_enabled) ||
        !background_frame || background_frame != cyc_render_generation() ||
        cyc_mod_peek(0x30)) return NULL;

    const unsigned mode = cyc_mod_peek(0x40);
    /* Stage introductions and Game Over still draw the playfield. */
    if (mode == 2 || mode == 3 || mode == 8 || mode == 11) return game_background;

    const unsigned bonus_count = cyc_mod_peek(0x4B4);
    /* The first results-mode frames still show the bonus playfield. */
    if (mode == 6 && bonus_count == 0) return game_background;

    ArcadeSpriteLayout scene = {0};
    arcade_sprite_scene(&scene, mode, cyc_mod_peek(0x3B),
                        bonus_count, 0, cyc_mod_peek(0x51));
    return scene.gameplay && !scene.bonus_results ? game_background : NULL;
}

static uint8_t pattern_coverage(uint16_t pattern, unsigned row) {
    return cyc_render_chr((uint16_t)(pattern + row)) |
           cyc_render_chr((uint16_t)(pattern + row + 8));
}

static bool platform_tile(unsigned tile) {
    return (tile >= 0x92 && tile <= 0x97) || (tile >= 0xA0 && tile < 0xFA);
}

static uint16_t adjacent_tile(uint16_t address, int offset) {
    const unsigned column = ((address & 31) + (unsigned)offset) & 63;
    return (uint16_t)(((address & ~31u) ^ ((column & 32u) << 5)) | (column & 31));
}

static uint8_t static_platform_coverage(uint16_t address, unsigned tile, uint16_t table) {
    /* Only trim transparent columns at the exposed end of a run. The
     * same dark columns between tiles are part of the platform's art. */
    const bool left = platform_tile(cyc_render_nametable(adjacent_tile(address, -1)));
    const bool right = platform_tile(cyc_render_nametable(adjacent_tile(address, 1)));
    if (left && right) return 0xFF;

    const unsigned index = (table >> 4) + tile;
    uint8_t columns = solid_tile_columns[index];
    if (!columns) {
        for (unsigned row = 0; row < 8; ++row)
            columns |= pattern_coverage((uint16_t)(index * 16), row);
        solid_tile_columns[index] = columns;
    }
    if (!columns) return 0;

    uint8_t span = 0xFF;
    if (!left)
        for (uint8_t edge = 0x80; !(columns & edge); edge >>= 1) span &= (uint8_t)~edge;
    if (!right)
        for (uint8_t edge = 1; !(columns & edge); edge <<= 1) span &= (uint8_t)~edge;
    return span;
}

static uint8_t bumped_platform_coverage(uint16_t address, unsigned tile,
                                        unsigned row, uint16_t pattern_table) {
    /* An animated platform is a two-row strip. Preserve the solid surface
     * along each column without filling the empty space above or below it. */
    const bool lower = (tile - 0xA0) % 6 >= 3;
    const unsigned upper = lower ? tile - 3 : tile;
    const unsigned partner = lower ? tile - 3 : tile + 3;
    if (cyc_render_nametable((uint16_t)(lower ? address - 32 : address + 32)) != partner)
        return 0;

    const unsigned scanline = row + (lower ? 8 : 0);
    uint8_t above = 0, below = 0;
    for (unsigned r = 0; r < 16; ++r) {
        const unsigned tile_row = r >= 8 ? upper + 3 : upper;
        const uint8_t filled = pattern_coverage((uint16_t)(pattern_table + tile_row * 16), r & 7);
        if (r <= scanline) above |= filled;
        if (r >= scanline) below |= filled;
    }
    return above & below;
}

static uint8_t tile_interior_coverage(unsigned tile, unsigned row, uint16_t pattern_table) {
    const unsigned index = (pattern_table >> 4) + tile;
    if (tile_holes_ready[index]) return tile_holes[index][row];

    uint8_t transparent[8], exterior[8];
    const uint16_t pattern = (uint16_t)(index * 16);
    for (unsigned y = 0; y < 8; ++y) {
        transparent[y] = (uint8_t)~pattern_coverage(pattern, y);
        exterior[y] = transparent[y] & ((y == 0 || y == 7) ? 0xFF : 0x81);
    }
    /* In an ordinary tile, protect only holes disconnected from its edge. */
    bool changed;
    do {
        changed = false;
        for (unsigned y = 1; y < 7; ++y) {
            const unsigned expanded = exterior[y] | (exterior[y] << 1) | (exterior[y] >> 1) |
                                      exterior[y - 1] | exterior[y + 1];
            const uint8_t next = (uint8_t)(expanded & transparent[y]);
            changed |= next != exterior[y];
            exterior[y] = next;
        }
    } while (changed);
    for (unsigned y = 0; y < 8; ++y)
        tile_holes[index][y] = transparent[y] & (uint8_t)~exterior[y];
    tile_holes_ready[index] = true;
    return tile_holes[index][row];
}

static bool is_hud_text_tile(uint16_t address, unsigned tile) {
    /* The top row uses the score digits and its separate set of labels. */
    if (address >= 0x2063 && address <= 0x207C)
        return tile <= 9 || (tile >= 0x29 && tile <= 0x2D);

    /* The bonus intro and Game Over share a field. The phase announcement
     * and the phase number by the floor each have their own field. */
    if (tile >= 0x24 && tile != 0x2E) return false;
    return (address >= 0x2189 && address <= 0x2197) ||
           (address >= 0x224C && address <= 0x2253) ||
           (address >= 0x2341 && address <= 0x2344);
}

static void protect_outlined_span(uint8_t *mask, int y, unsigned x, unsigned length) {
    const unsigned width = ARCADE_SMOOTH_WIDTH;
    const unsigned left = x > 0 ? x - 1 : x;
    const unsigned end = x + length < width ? x + length + 1 : width;
    const int top = y > 0 ? y - 1 : y;
    const int bottom = y < ARCADE_SMOOTH_HEIGHT - 1 ? y + 1 : y;
    for (int row = top; row <= bottom; ++row)
        for (unsigned px = left; px < end; ++px)
            mask[row * width + px] |= ARCADE_HUD_OUTLINE;
}

static void protect_hud_span(int y, unsigned x, unsigned length) {
    protect_outlined_span(backdrop_hud, y, x, length);
    for (unsigned px = x; px < x + length; ++px)
        backdrop_hud[y * ARCADE_SMOOTH_WIDTH + px] |= ARCADE_HUD_CONTENT;
}

static void protect_hud_outline(const uint8_t *native_bg, int y, unsigned x, unsigned length) {
    for (unsigned px = x; px < x + length; ++px) {
        if (native_bg[y * ARCADE_SMOOTH_WIDTH + px])
            protect_hud_span(y, px, 1);
    }
}

static void protect_terrain_span(int y, unsigned x, unsigned length) {
    protect_outlined_span(backdrop_tiles, y, x, length);
    if (shadows_enabled && shadow_intensity)
        memset(shadow_terrain + y * ARCADE_SMOOTH_WIDTH + x, 1, length);
}

static void protect_terrain_outline(int y, unsigned x, unsigned length,
                                    unsigned first_column, uint8_t coverage) {
    if (!coverage) return;
    memset(backdrop_terrain + y * ARCADE_SMOOTH_WIDTH + x, 1, length);
    if (coverage == 0xFF) {
        protect_terrain_span(y, x, length);
        return;
    }
    for (unsigned end = 0; end < length;) {
        if (!(coverage & (0x80u >> (first_column + end)))) {
            ++end;
            continue;
        }
        const unsigned start = end++;
        while (end < length && (coverage & (0x80u >> (first_column + end)))) ++end;
        protect_terrain_span(y, x + start, end - start);
    }
}

static uint8_t pow_coverage(unsigned tile, unsigned row) {
    const uint8_t rounded_corner = tile & 1 ? 0xFE : 0x7F;
    if (tile >= 0xFA) return row == 0 ? rounded_corner : 0xFF;

    /* The three lower tile pairs have different heights. Keep the lettering
     * and its dark base opaque up to the current rounded bottom edge. */
    static const uint8_t bottom_rows[3] = {7, 4, 0};
    const unsigned last_row = bottom_rows[(tile - 0x8C) / 2];
    if (row > last_row) return 0;
    return row == last_row ? rounded_corner : 0xFF;
}

static void protect_bonus_timer(const CycLine *lines) {
    enum { FIRST_TILE = 0x208D, LAST_COLUMN = 0x12, FIRST_COLUMN = 0x0D };
    /* These six border tiles identify the in-game timer, even at 00.0. */
    static const uint8_t left_border[3] = {0x30, 0x33, 0x35};
    static const uint8_t right_border[3] = {0x32, 0x34, 0x37};
    for (unsigned row = 0; row < 3; ++row) {
        const uint16_t address = (uint16_t)(FIRST_TILE + row * 32);
        if (cyc_render_nametable(address) != left_border[row] ||
            cyc_render_nametable(address + LAST_COLUMN - FIRST_COLUMN) != right_border[row])
            return;
    }

    for (int y = 0; y < ARCADE_SMOOTH_HEIGHT; ++y) {
        const unsigned tile_row = (lines[y].v >> 5) & 31;
        if (!(lines[y].mask & 8) || (lines[y].v & 0x0800) || tile_row < 4 || tile_row > 6)
            continue;
        const unsigned row = (lines[y].v >> 12) & 7;
        const unsigned table = cyc_render_line_bg_table(y);
        const uint8_t left = pattern_coverage((uint16_t)(table + left_border[tile_row - 4] * 16), row);
        const uint8_t right = pattern_coverage((uint16_t)(table + right_border[tile_row - 4] * 16), row);
        if (!left || !right) continue;

        /* Fill between the original outer edges, including the border tiles'
         * transparent interior pixels and preserving the rounded corners. */
        int left_x = FIRST_COLUMN * 8, right_x = LAST_COLUMN * 8 + 7;
        for (uint8_t bit = 0x80; !(left & bit); bit >>= 1) ++left_x;
        for (uint8_t bit = 1; !(right & bit); bit <<= 1) --right_x;
        const int scroll = cyc_render_line_scroll_x(y);
        left_x -= scroll;
        right_x -= scroll;
        if (right_x < 0) { left_x += 512; right_x += 512; }
        const int first_visible = (lines[y].mask & 2) ? 0 : 8;
        if (left_x < first_visible) left_x = first_visible;
        if (right_x >= ARCADE_SMOOTH_WIDTH) right_x = ARCADE_SMOOTH_WIDTH - 1;
        if (left_x <= right_x)
            protect_hud_span(y, (unsigned)left_x, (unsigned)(right_x - left_x + 1));
    }
}

static void capture_backdrop_tiles(void) {
    const CycLine *lines = cyc_frame_lines();
    const uint8_t *native_bg = cyc_frame_bg_opaque();
    memset(backdrop_tiles, 0, sizeof(backdrop_tiles));
    memset(backdrop_terrain, 0, sizeof(backdrop_terrain));
    memset(backdrop_hud, 0, sizeof(backdrop_hud));
    if (shadows_enabled && shadow_intensity) memset(shadow_terrain, 0, sizeof(shadow_terrain));
    for (int y = 0; y < ARCADE_SMOOTH_HEIGHT; ++y) {
        const unsigned tile_row = lines[y].v & 0x03E0;
        if (!(lines[y].mask & 8) || tile_row >= 960) continue;
        const unsigned page = 0x2000 | (lines[y].v & 0x0800) | tile_row;
        const unsigned scroll = (unsigned)cyc_render_line_scroll_x(y);
        const unsigned pattern_row = (lines[y].v >> 12) & 7;
        const uint16_t table = cyc_render_line_bg_table(y);
        uint8_t *row = backdrop_tiles + y * ARCADE_SMOOTH_WIDTH;
        for (unsigned x = (lines[y].mask & 2) ? 0 : 8; x < ARCADE_SMOOTH_WIDTH;) {
            const unsigned source_x = (x + scroll) & 511;
            const uint16_t address = (uint16_t)(page | ((source_x & 256) << 2) | ((source_x >> 3) & 31));
            const unsigned first_column = source_x & 7;
            unsigned length = 8 - first_column;
            if (length > ARCADE_SMOOTH_WIDTH - x) length = ARCADE_SMOOTH_WIDTH - x;
            const unsigned tile = cyc_render_nametable(address);
            if (is_hud_text_tile(address, tile))
                protect_hud_outline(native_bg, y, x, length);
            /* Tile runs covering the floor and static platforms are solid. */
            if (tile >= 0x92 && tile <= 0x97) {
                const uint8_t columns = static_platform_coverage(address, tile, table);
                protect_terrain_outline(y, x, length, first_column, columns);
            } else if ((tile >= 0x8C && tile <= 0x91) || tile >= 0xFA) {
                protect_terrain_outline(y, x, length, first_column, pow_coverage(tile, pattern_row));
            } else if (tile != 0x24) {
                const uint8_t columns = tile >= 0xA0
                    ? bumped_platform_coverage(address, tile, pattern_row, table)
                    : tile_interior_coverage(tile, pattern_row, table);
                if ((tile >= 0x39 && tile <= 0x61) || (tile >= 0xA0 && columns)) {
                    /* Follow the pipe curves and the moving platform surface. */
                    const uint8_t occupied = pattern_coverage((uint16_t)(table + tile * 16), pattern_row);
                    protect_terrain_outline(y, x, length, first_column, columns | occupied);
                } else if (columns) {
                    for (unsigned offset = 0; offset < length; ++offset)
                        row[x + offset] |= (uint8_t)((columns >> (7 - (first_column + offset))) & 1);
                }
            }
            x += length;
        }
    }
    protect_bonus_timer(lines);
}

static uint32_t shade(uint32_t color, unsigned default_brightness) {
    /* The 60% setting reproduces the original shadow colors. */
    const unsigned darkness = (256u - default_brightness) * shadow_intensity / CYC_DEFAULT_SHADOW_INTENSITY;
    const unsigned brightness = 256u - darkness;
    const uint32_t rb = ((color & 0xFF00FFu) * brightness >> 8) & 0xFF00FFu;
    const uint32_t g = ((color & 0xFF00u) * brightness >> 8) & 0xFF00u;
    return 0xFF000000u | rb | g;
}

static void capture_terrain_shadows(void) {
    if (shadow_backdrop_valid &&
        !memcmp(shadow_terrain_previous, shadow_terrain, sizeof(shadow_terrain))) return;

    memcpy(shadow_terrain_previous, shadow_terrain, sizeof(shadow_terrain));
    shadow_backdrop_valid = true;
    const uint32_t background = game_background[0];
    const uint32_t core = shade(background, 106u);
    const uint32_t edge = shade(background, 174u);
    enum { WIDTH = ARCADE_SMOOTH_WIDTH, HEIGHT = ARCADE_SMOOTH_HEIGHT, X = 3, Y = 4 };
    for (int y = 0; y < HEIGHT; ++y) {
        for (int x = 0; x < WIDTH; ++x) {
            const int at = y * WIDTH + x;
            const int source = at - Y * WIDTH - X;
            if (y >= Y && x >= X && shadow_terrain[source])
                shadow_backdrop[at] = core;
            else if ((y >= Y && x > X && shadow_terrain[source - 1]) ||
                     (y > Y && x >= X && shadow_terrain[source - WIDTH]))
                shadow_backdrop[at] = edge;
            else
                shadow_backdrop[at] = background;
        }
    }
}

static uint32_t native_shadow_color(const uint8_t *sprites, unsigned x, unsigned y, uint32_t base) {
    enum { WIDTH = ARCADE_SMOOTH_WIDTH, X = ARCADE_SPRITE_SHADOW_X, Y = ARCADE_SPRITE_SHADOW_Y };
    if (x < X || y < Y) return base;
    const unsigned source = (y - Y) * WIDTH + x - X;
    if ((sprites[source] >> 2) && from.shadow_core < base) return from.shadow_core;
    if (((x > X && (sprites[source - 1] >> 2)) ||
         (y > Y && (sprites[source - WIDTH] >> 2))) && from.shadow_edge < base)
        return from.shadow_edge;
    return base;
}
#endif

static unsigned observe_sprite_owner(unsigned slot, const uint8_t entry[4], void *ctx) {
    (void)ctx;
    ArcadeSpriteLayout layout;
    memset(&layout,0,sizeof layout);
    /* Identify the scene at upload time, including the retained phase-end
     * picture and the bonus results' separate, fixed portrait table. */
    arcade_sprite_scene(&layout,cyc_mod_peek(0x40),cyc_mod_peek(0x3B),cyc_mod_peek(0x4B4),
                        cyc_mod_peek(0x30),cyc_mod_peek(0x51));
    if (!layout.gameplay && !layout.bonus_results) return 0;
    for (unsigned e=0;e<ENTITIES;++e) {
        uint16_t base=(uint16_t)(0x300+0x20*e);
        layout.active[e]=cyc_mod_peek(base);
        layout.draw[e]=cyc_mod_peek(base+5);
        layout.offset[e]=cyc_mod_peek(base+10);
        if (e<2) layout.state[e]=cyc_mod_peek(base+22);
    }
    if (layout.bonus_results)
        for (unsigned i=0;i<12*4;++i) layout.shadow[i]=cyc_mod_peek((uint16_t)(0x200+i));
    for (unsigned i=0;i<4;++i) layout.shadow[slot*4+i]=cyc_mod_peek((uint16_t)(0x200+slot*4+i));
#ifdef ARCADE_STAGE_EFFECTS
    return arcade_sprite_group(&layout, slot, entry);
#else
    return arcade_player_sprite_owner(&layout,slot,entry);
#endif
}

static void capture_player_preview(unsigned player) {
    const uint8_t *oam=cyc_render_oam();
    int left=256, top=240, right=0, bottom=0;
    for (unsigned slot=0;slot<64;++slot) {
        if (cyc_render_sprite_owner(slot)!=player+1 || oam[slot*4]>=0xEF) continue;
        const uint8_t *s=oam+slot*4;
        int y=s[0]+1, height=cyc_render_line_sprite16(y)?16:8;
        if (s[3]<left) left=s[3]; if (y<top) top=y;
        if (s[3]+8>right) right=s[3]+8; if (y+height>bottom) bottom=y+height;
    }
    int width=right-left, height=bottom-top;
    if (width<=0 || width>32 || height<=0 || height>32) return;
    uint8_t indices[32*32]={0};
    for (unsigned slot=0;slot<64;++slot) {
        if (cyc_render_sprite_owner(slot)!=player+1 || oam[slot*4]>=0xEF) continue;
        const uint8_t *s=oam+slot*4; int y=s[0]+1;
        int tall=cyc_render_line_sprite16(y), rows=tall?16:8;
        for (int row=0;row<rows;++row) {
            int r=(s[2]&0x80)?rows-1-row:row;
            unsigned pattern=tall?(s[1]&1u)*0x1000u+(s[1]&0xFEu)*16u+(unsigned)(r/8)*16u:
                cyc_render_line_sprite_table(y)+(unsigned)s[1]*16u;
            unsigned lo=cyc_render_chr((uint16_t)(pattern+(r&7)));
            unsigned hi=cyc_render_chr((uint16_t)(pattern+(r&7)+8));
            for (int column=0;column<8;++column) {
                int bit=(s[2]&0x40)?column:7-column;
                uint8_t color=(uint8_t)(((lo>>bit)&1u)|(((hi>>bit)&1u)<<1));
                unsigned at=(unsigned)((y-top+row)*width+s[3]-left+column);
                if (color && !indices[at]) indices[at]=color;
            }
        }
    }
    arcade_colors_capture_preview(player,indices,width,height);
}

static int prepare_sprites(PreparedSprites *out) {
    static const unsigned counts[8] = {6,4,2,2,2,2,2,1};
    memset(out, 0, sizeof(*out));
    const unsigned mode = cyc_mod_peek(0x40), phase = cyc_mod_peek(0x41);
    out->scene = (mode << 16) | phase;
    for (unsigned i = 0; i < 256; ++i) out->oam[i] = cyc_mod_peek((uint16_t)(0x200 + i));
    /* Bonus layout and transition scenes retain the exact original picture. */
    if (mode != 4 || !phase || cyc_mod_peek(0x30) || cyc_mod_peek(0x51) ||
        cyc_mod_peek(0x4B0) || cyc_mod_peek(0x6A2) || cyc_mod_peek(0xFD)) return 0;
    const int mario = cyc_mod_peek(0x300) && !cyc_mod_peek(0x316);
    const int luigi = cyc_mod_peek(0x320) && !cyc_mod_peek(0x336);
    if (!mario && !luigi) return 0;
    for (unsigned e = 0; e < ENTITIES; ++e) {
        const uint16_t base = (uint16_t)(0x300 + 0x20 * e);
        const unsigned active = cyc_mod_peek(base);
        if (!active) continue;
        const unsigned mode_draw = cyc_mod_peek(base + 5);
        const unsigned offset = cyc_mod_peek(base + 10);
        if (mode_draw >= 8 || (offset & 3)) return 0;
        const unsigned first = offset / 4, count = counts[mode_draw], group = e + 1;
        if (first + count > 64) return 0;
        out->active[group] = 1;
        out->x[group] = cyc_mod_peek(base + 9);
        out->y[group] = cyc_mod_peek(base + 8);
        out->signature[group] = (active << 24) | ((unsigned)cyc_mod_peek(base + 15) << 16) |
            (mode_draw << 8) | (e < 2 ? cyc_mod_peek(base + 22) : 0);
        for (unsigned j = first; j < first + count; ++j) {
            if (out->group[j]) return 0;
            out->group[j] = (uint8_t)group;
        }
    }
    out->valid = 1;
    return 1;
}

void arcade_video_init(void) {
    memset(&previous, 0, sizeof(previous));
    memset(&prepared, 0, sizeof(prepared));
    memset(&from, 0, sizeof(from));
    memset(&to, 0, sizeof(to));
    memset(&stats, 0, sizeof(stats));
    pair_has_motion = false;
    part = 0; parts = current_scale = 1;
#ifdef __ANDROID__
    interpolation = false;
#else
    interpolation = true;
#endif
#ifdef ARCADE_STAGE_EFFECTS
    cyc_render_capture_background(interpolation || outlines_enabled || shadows_enabled);
#else
    cyc_render_capture_background(interpolation);
#endif
    cyc_render_set_sprite_owners(observe_sprite_owner,NULL);
#ifdef ARCADE_STAGE_EFFECTS
    background_frame = 0;
    backdrop_masks_frame = 0;
    shadow_backdrop_valid = false;
    memset(tile_holes_ready, 0, sizeof(tile_holes_ready));
    memset(solid_tile_columns, 0, sizeof(solid_tile_columns));
    if (!game_background[0]) arcade_video_set_background_color(CYC_DEFAULT_GAME_BACKGROUND_RGB);
#endif
}

void arcade_video_set_interpolation(bool enabled) {
    if (interpolation == enabled) return;
    interpolation = enabled;
    previous.valid = 0;
    from.eligible = to.eligible = 0;
#ifdef ARCADE_STAGE_EFFECTS
    if (!outlines_enabled && !shadows_enabled)
#endif
        cyc_render_capture_background(enabled);
}

void arcade_video_frame(void) {
    ++stats.frames;
#ifdef ARCADE_STAGE_EFFECTS
    background_frame = cyc_render_generation();
#endif
    capture_player_preview(0); capture_player_preview(1);
    if (!interpolation) return;
    from.eligible = to.eligible = 0;
    from.color_enabled = to.color_enabled = 0;
    pair_has_motion = false;
    prepare_sprites(&prepared);
    const uint8_t *physical = cyc_render_oam();
    int coherent = previous.valid && prepared.valid && previous.scene == prepared.scene;
    for (unsigned i = 0; coherent && i < 256; ++i) {
        const unsigned mask = (i & 3) == 2 ? 0xE3 : 0xFF;
        if ((previous.oam[i] & mask) != physical[i]) coherent = 0;
    }
    for (unsigned g = 1; coherent && g <= ENTITIES; ++g)
        if (previous.active[g] != prepared.active[g] ||
            previous.signature[g] != prepared.signature[g]) coherent = 0;
    if (coherent && cyc_render_background(from.background)) {
        memcpy(from.native, cyc_frame_argb(), sizeof(from.native));
        memcpy(from.bg_opaque, cyc_frame_bg_opaque(), sizeof(from.bg_opaque));
        for (unsigned i = 0; i < 8192; ++i) from.chr[i] = cyc_render_chr((uint16_t)i);
        for (int i = 0; i < 32; ++i) from.palette[i] = cyc_render_color(i);
        for (int y = 0; y < 240; ++y) {
            from.mask[y] = cyc_render_line_mask(y);
            from.sprite_table[y] = cyc_render_line_sprite_table(y);
            from.sprite16[y] = (uint8_t)cyc_render_line_sprite16(y);
        }
        memcpy(to.oam, prepared.oam, sizeof(to.oam));
        memcpy(to.group, prepared.group, sizeof(to.group));
        memcpy(to.group_active, prepared.active, sizeof(to.group_active));
        memcpy(to.group_x, prepared.x, sizeof(to.group_x));
        memcpy(to.group_y, prepared.y, sizeof(to.group_y));
        to.scene = prepared.scene; to.eligible = 1;
        memcpy(from.oam, physical, sizeof(from.oam));
        memcpy(from.group, previous.group, sizeof(from.group));
        memcpy(from.group_active, previous.active, sizeof(from.group_active));
        memcpy(from.group_x, previous.x, sizeof(from.group_x));
        memcpy(from.group_y, previous.y, sizeof(from.group_y));
        from.scene = previous.scene; from.eligible = 1; from.native_valid = 0;
#ifdef ARCADE_STAGE_EFFECTS
        from.backdrop = NULL;
        from.shadow_backdrop = NULL;
#endif
        /* Verify the reconstruction against the PPU before replacing sprites.
         * Unknown raster effects always fall back to the untouched native frame. */
        int w, h;
        const uint32_t *check = arcade_smooth_render_pair(&from, &to, 0, 1, &w, &h);
        const bool exact = check && !memcmp(check, from.native, sizeof(from.native));
        if (check && !exact) ++stats.reconstruction_mismatch;
        from.native_valid = 1;
        if (exact) {
            ++stats.pairs;
            for (unsigned slot = 0; slot < 64; ++slot) {
                const unsigned group = from.group[slot];
                if (group && from.oam[slot * 4] < ARCADE_SMOOTH_HEIGHT - 1 &&
                    (from.group_x[group] != to.group_x[group] ||
                     from.group_y[group] != to.group_y[group])) {
                    pair_has_motion = true;
                    break;
                }
            }
        } else from.eligible = to.eligible = 0;
    }
    previous = prepared;
}

void arcade_video_phase(void *ctx, unsigned numerator, unsigned denominator) {
    (void)ctx; part = numerator; parts = denominator;
}
unsigned arcade_video_scale(void *ctx) { (void)ctx; return current_scale; }

/* Use the winning PPU sprite pixels to preserve colors during native
 * presentation, including animation changes and rejected frame pairs. */
static const uint32_t *present_native(int *width, int *height) {
#ifdef ARCADE_STAGE_EFFECTS
    if (!from.color_enabled && !from.backdrop && !from.shadow_backdrop) return NULL;
#else
    if (!from.color_enabled) return NULL;
#endif
    const uint32_t *native = cyc_frame_argb();
    const uint8_t *sprites = cyc_render_sprite_pixels();
    const uint32_t *picture = NULL;
    if (from.color_enabled && arcade_recolor_native(colored_native, native,
            sprites, from.color_enabled, from.player_colors))
        picture = colored_native;
#ifdef ARCADE_STAGE_EFFECTS
    const uint32_t *backdrop = from.shadow_backdrop ? from.shadow_backdrop : from.backdrop;
    if (backdrop && sprites) {
        const uint8_t *background = cyc_frame_bg_opaque();
        const uint32_t *foreground = picture ? picture : native;
        const uint32_t *hud_background = from.eligible ? from.background : NULL;
        bool attempted_capture = hud_background != NULL;
        for (int y = 0; y < ARCADE_SMOOTH_HEIGHT; ++y) {
            unsigned begin = (unsigned)y * ARCADE_SMOOTH_WIDTH;
            unsigned end = begin + ARCADE_SMOOTH_WIDTH;
            const uint8_t mask = cyc_render_line_mask(y);
            if (!(mask & 8)) {
                memcpy(composed_native + begin, foreground + begin,
                       ARCADE_SMOOTH_WIDTH * sizeof(*foreground));
                continue;
            }
            const unsigned outline_start = (mask & 0x10) ? begin + ((mask & 4) ? 0 : 8) : end;
            for (unsigned i = begin; i < end; ++i) {
                const uint8_t hud = backdrop_hud[i];
                if (from.backdrop && hud) {
                    if (!(hud & ARCADE_HUD_CONTENT)) {
                        composed_native[i] = 0xFF000000u;
                        continue;
                    }
                    if (sprites[i] && !attempted_capture) {
                        attempted_capture = true;
                        if (cyc_render_background(from.background))
                            hud_background = from.background;
                    }
                    composed_native[i] = sprites[i] && hud_background ? hud_background[i] : foreground[i];
                    continue;
                }
                if (from.backdrop && i >= outline_start && backdrop_sprite_outline[i] &&
                    (!background[i] || sprites[i] || backdrop_terrain[i]))
                    composed_native[i] = 0xFF000000u;
                else if (hud || background[i] || sprites[i] || backdrop_tiles[i] ||
                         backdrop_sprite_holes[i])
                    composed_native[i] = foreground[i];
                else if (from.shadow_core)
                    composed_native[i] = native_shadow_color(sprites, i - begin, (unsigned)y, backdrop[i]);
                else
                    composed_native[i] = backdrop[i];
            }
        }
        picture = composed_native;
    }
#endif
    if (!picture) return NULL;
    *width = 256;
    *height = 240;
    return picture;
}

const uint32_t *arcade_video_present(void *ctx, int *width, int *height) {
    (void)ctx; current_scale = 1;
    from.color_enabled = arcade_colors_current(from.player_colors);
#ifdef ARCADE_STAGE_EFFECTS
    const uint32_t *background = active_background();
    from.backdrop = outlines_enabled ? background : NULL;
    from.shadow_backdrop = NULL;
    from.shadow_core = from.shadow_edge = 0;
    if (background) {
        if (backdrop_masks_frame != background_frame) {
            capture_backdrop_tiles();
            uint8_t groups[64];
            for (unsigned slot = 0; slot < 64; ++slot)
                groups[slot] = (uint8_t)cyc_render_sprite_owner(slot);
            arcade_sprite_backdrop_masks(cyc_render_sprite_pixels(), groups, backdrop_hud,
                                         backdrop_sprite_holes, backdrop_sprite_outline);
            if (shadows_enabled && shadow_intensity) capture_terrain_shadows();
            backdrop_masks_frame = background_frame;
        }
        from.backdrop_tiles = backdrop_tiles;
        from.backdrop_terrain = backdrop_terrain;
        from.backdrop_hud = backdrop_hud;
        from.backdrop_sprite_holes = backdrop_sprite_holes;
        if (shadows_enabled) {
            from.shadow_backdrop = shadow_intensity ? shadow_backdrop : background;
            if (shadow_intensity) {
                from.shadow_core = shade(background[0], 137u);
                from.shadow_edge = shade(background[0], 192u);
            }
        }
    }
#endif
    if (!interpolation) return present_native(width, height);

    if (parts != 2 && parts != 3 && !(parts == 1 && from.color_enabled))
        return present_native(width, height);
    const unsigned alpha = pair_has_motion ? part : 0;
    const uint32_t *out = arcade_smooth_render_pair(&from, &to, alpha, parts, width, height);
    if (!out) {
        ++stats.native_fallback;
        return present_native(width, height);
    }
    current_scale = (unsigned)*width / ARCADE_SMOOTH_WIDTH;
    if (alpha) ++stats.rendered;
    return out;
}
void arcade_video_stats(ArcadeVideoStats *out) { if (out) *out = stats; }
