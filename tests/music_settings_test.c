#include "cyc_settings.h"
#include "cyc_arcade_filter.h"
#include "arcade_frame.h"
#include "arcade_language.h"
#include "SDL_scancode.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x); return 1; } } while(0)
int main(void) {
    CycSettings s, loaded;
    cyc_settings_default(&s);
    CHECK(s.music_enabled == 0 && s.music_volume == 35);
    CHECK(s.frame_mode == 0 && s.frame_rgb == 0xFFB02Bu);
    CHECK(s.arcade_language == ARCADE_LANGUAGE_SPANISH);
    CHECK(s.visual_filter == 0 && s.grid_intensity == 35);
    CHECK(s.game_outlines == 0 && s.game_shadows == 0);
    CHECK(s.shadow_intensity == 60);
    CHECK(s.game_background_rgb == 0x191919u);
    CHECK(s.scanline_intensity == 35 && s.crt_intensity == 35);
    s.music_enabled = 1; s.music_volume = 64;
    s.show_fps = 1; s.fps_target = 120;
    s.arcade_language = ARCADE_LANGUAGE_ENGLISH;
    s.frame_mode = 1; s.frame_rgb = 0x123ABCu;
    s.visual_filter = ARCADE_FILTER_CRT; s.grid_intensity = 76;
    s.scanline_intensity = 20; s.crt_intensity = 55;
    s.game_outlines = 1;
    s.game_shadows = 1;
    s.shadow_intensity = 75;
    s.game_background_rgb = 0x264867u;
    CHECK(cyc_settings_save(&s, "music-settings-test.ini", NULL));
    cyc_settings_default(&loaded);
    CHECK(cyc_settings_load(&loaded, "music-settings-test.ini", stderr, NULL));
    CHECK(loaded.music_enabled == 1 && loaded.music_volume == 64);
    CHECK(loaded.show_fps == 1 && loaded.fps_target == 120);
    CHECK(loaded.arcade_language == ARCADE_LANGUAGE_ENGLISH);
    CHECK(loaded.frame_mode == 1 && loaded.frame_rgb == 0x123ABCu);
    CHECK(loaded.visual_filter == ARCADE_FILTER_CRT && loaded.grid_intensity == 76);
    CHECK(loaded.scanline_intensity == 20 && loaded.crt_intensity == 55);
    CHECK(loaded.game_outlines == 1 && loaded.game_shadows == 1);
    CHECK(loaded.shadow_intensity == 75);
    CHECK(loaded.game_background_rgb == 0x264867u);
    FILE *f = fopen("music-settings-test.ini", "wb"); CHECK(f);
    fputs("[Audio]\nMusicEnabled = 0\nMusicVolume = 999\n", f); fclose(f);
    CHECK(cyc_settings_load(&loaded, "music-settings-test.ini", stderr, NULL));
    CHECK(loaded.music_enabled == 0 && loaded.music_volume == 100);
    CHECK(loaded.frame_mode == 1 && loaded.frame_rgb == 0x123ABCu);
    CHECK(loaded.visual_filter == ARCADE_FILTER_CRT && loaded.grid_intensity == 76);
    CHECK(loaded.game_outlines == 1 && loaded.game_shadows == 1);
    CHECK(loaded.game_background_rgb == 0x264867u);
    f = fopen("music-settings-test.ini", "wb"); CHECK(f);
    fputs("[Display]\nFrameMode = 5\nFrameColor = #12345Z\n"
          "VisualFilter = 4294967296\nGridIntensity = 101\n"
          "ScanlineIntensity = -1\nCrtIntensity = 101\nGameOutlines = 2\n"
          "GameShadows = -1\n"
          "ShadowIntensity = 101\n"
          "GameBackgroundColor = #12ZZ56\n[Launcher]\nLanguage = unknown\n", f); fclose(f);
    CHECK(cyc_settings_load(&loaded, "music-settings-test.ini", NULL, NULL));
    CHECK(loaded.frame_mode == 1 && loaded.frame_rgb == 0x123ABCu);
    CHECK(loaded.visual_filter == ARCADE_FILTER_CRT && loaded.grid_intensity == 76);
    CHECK(loaded.scanline_intensity == 20 && loaded.crt_intensity == 55);
    CHECK(loaded.game_outlines == 1 && loaded.game_shadows == 1);
    CHECK(loaded.shadow_intensity == 75);
    CHECK(loaded.game_background_rgb == 0x264867u);
    CHECK(loaded.arcade_language == ARCADE_LANGUAGE_ENGLISH);
    f = fopen("music-settings-test.ini", "wb"); CHECK(f);
    fputs("[Display]\nFrameMode = 0\nFrameColor = #000000\n"
          "VisualFilter = 1\nGridIntensity = 0\n", f); fclose(f);
    cyc_settings_default(&loaded);
    CHECK(cyc_settings_load(&loaded, "music-settings-test.ini", stderr, NULL));
    CHECK(loaded.frame_mode == 0 && loaded.frame_rgb == 0);
    CHECK(loaded.arcade_language == ARCADE_LANGUAGE_SPANISH);
    CHECK(loaded.visual_filter == ARCADE_FILTER_GRID && loaded.grid_intensity == 0);
    CHECK(loaded.scanline_intensity == 35 && loaded.crt_intensity == 35);
    CHECK(loaded.game_outlines == 0 && loaded.game_shadows == 0);
    CHECK(loaded.shadow_intensity == 60);
    CHECK(loaded.game_background_rgb == 0x191919u);
    const char *const frame_names[] = {"NO", "CLÁSICO", "GABINETE", "PIXELADO", "METÁLICO"};
    for (int style = ARCADE_FRAME_OFF; style < ARCADE_FRAME_MODE_COUNT; ++style)
        CHECK(!strcmp(arcade_frame_name(style), frame_names[style]));
    CHECK(!strcmp(arcade_frame_name(-1), "NO"));
    CHECK(!strcmp(arcade_frame_name(ARCADE_FRAME_MODE_COUNT), "NO"));
    for (int style = ARCADE_FRAME_CABINET; style < ARCADE_FRAME_MODE_COUNT; ++style) {
        s.frame_mode = style;
        CHECK(cyc_settings_save(&s, "music-settings-test.ini", NULL));
        cyc_settings_default(&loaded);
        CHECK(cyc_settings_load(&loaded, "music-settings-test.ini", stderr, NULL));
        CHECK(loaded.frame_mode == style && loaded.frame_rgb == 0x123ABCu);
        const ArcadeFrame classic = arcade_frame_layout(1920, 1080);
        const ArcadeFrame cabinet = arcade_frame_layout_style(1920, 1080, ARCADE_FRAME_CABINET);
        const ArcadeFrame frame = arcade_frame_layout_style(1920, 1080, style);
        CHECK(frame.outer.w == classic.outer.w && frame.outer.h == classic.outer.h);
        CHECK(frame.border == cabinet.border && frame.border > classic.border);
        CHECK(frame.inner.w == frame.outer.w - 2 * frame.border &&
              frame.inner.h == frame.outer.h - 2 * frame.border);
        const ArcadeFrame wide = arcade_frame_layout_aspect_style(960, 720, 16, 9, style);
        CHECK(wide.outer.w == 960 && wide.outer.h == 540 && wide.outer.y == 90);
        CHECK(wide.inner.x == wide.border && wide.inner.y == 90 + wide.border);
        ArcadeFrameArt art;
        arcade_frame_art(&art, frame, style, 0x363636u);
        CHECK(art.count > 0 && art.count <= ARCADE_FRAME_ART_QUADS);
        for (unsigned i = 0; i < art.count; ++i)
            for (int j = 0; j < 4; ++j) {
                const ArcadeFramePoint p = art.quads[i].points[j];
                CHECK(p.x >= frame.outer.x && p.x <= frame.outer.x + frame.outer.w);
                CHECK(p.y >= frame.outer.y && p.y <= frame.outer.y + frame.outer.h);
                CHECK(p.x <= frame.inner.x || p.x >= frame.inner.x + frame.inner.w ||
                      p.y <= frame.inner.y || p.y >= frame.inner.y + frame.inner.h);
            }
    }
    CHECK(!arcade_filter_intensity_name(ARCADE_FILTER_NONE) && !arcade_filter_intensity_name(ARCADE_FILTER_SHARP));
    const uint32_t source[] = {1, 2, 3, 4};
    uint32_t expanded[20] = {0};
    const uint32_t expected[] = {1, 1, 2, 2, 0, 1, 1, 2, 2, 0, 3, 3, 4, 4, 0, 3, 3, 4, 4, 0};
    arcade_expand_2x(expanded, 5, source, 2, 2);
    CHECK(!memcmp(expanded, expected, sizeof(expanded)));
    CHECK(!arcade_sharp_fractional(1024, 960, 256, 240));
    CHECK(arcade_sharp_fractional(1000, 938, 256, 240));
    uint8_t keys[SDL_NUM_SCANCODES] = {0};
    keys[SDL_SCANCODE_F12] = 1;
    const CycInputFrame input = { .keys = keys, .key_count = SDL_NUM_SCANCODES };
    CycInputState controls;
    loaded.bind.button[0][0].key = SDL_SCANCODE_F12;
    cyc_input_eval(&loaded.bind, &input, &controls);
    CHECK(controls.shortcut[CYC_SC_SCREENSHOT] && (controls.buttons[0] & 0x80u));
    remove("music-settings-test.ini");
    puts("PASS audio, filter preferences, older Grid settings and sharp-scaling geometry.");
    return 0;
}
