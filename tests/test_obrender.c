#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <X11/Xlib.h>
#include <glib.h>

#include "obrender/render.h"
#include "obrender/theme.h"

int ob_theme_find_file(const char *theme_name, char **out_dir, char **out_themerc);
void ob_rgba_blit(RrPixel32 *dst, int dst_w, int dst_h,
                  const RrTextureRGBA *rgba, const RrRect *area);

int main(void) {
    // 1. Theme file lookup
    char *dir = NULL;
    char *rc = NULL;
    assert(ob_theme_find_file("Clearlooks-3.4", &dir, &rc) == 1);
    assert(dir != NULL && rc != NULL);
    g_free(dir);
    g_free(rc);
    dir = NULL;
    rc = NULL;
    assert(ob_theme_find_file("nonexistent_theme_99999", &dir, &rc) == 0);
    assert(dir == NULL && rc == NULL);

    // 2. RGBA blit helper (opaque red 4x4 into 16x16 dark gray buffer)
    RrPixel32 dst[16 * 16];
    for (int i = 0; i < 16 * 16; i++) dst[i] = 0xFF202020U;
    RrPixel32 src[4 * 4];
    for (int i = 0; i < 4 * 4; i++) src[i] = 0xFFFF0000U;
    RrTextureRGBA rgba = {
        .width = 4, .height = 4, .alpha = 0xFF, .data = src,
        .tx = 2, .ty = 2, .twidth = 8, .theight = 8
    };
    RrRect area = { .x = 2, .y = 2, .width = 8, .height = 8 };
    ob_rgba_blit(dst, 16, 16, &rgba, &area);
    assert((dst[4 * 16 + 4] & 0x00FFFFFFU) == 0x00FF0000U);
    assert((dst[0] & 0x00FFFFFFU) == 0x00202020U);

    // 3. Live X11 + PangoXft + all 11 bundled Openbox themes
    Display *dpy = XOpenDisplay(NULL);
    assert(dpy != NULL);
    RrInstance *inst = RrInstanceNew(dpy, DefaultScreen(dpy));
    assert(inst != NULL);

    RrFont *active_font = RrFontOpen(inst, "Sans", 10, RR_FONTWEIGHT_BOLD, RR_FONTSLANT_NORMAL);
    RrFont *inactive_font = RrFontOpen(inst, "Sans", 10, RR_FONTWEIGHT_NORMAL, RR_FONTSLANT_NORMAL);
    assert(active_font != NULL && inactive_font != NULL);

    RrSize *sz = RrFontMeasureString(active_font, "ทดสอบ กิ่งก้าน ภาษาไทย", 0, 0, FALSE, 0);
    assert(sz != NULL && sz->width > 0 && sz->height > 0);
    g_slice_free(RrSize, sz);

    const char *themes[] = {
        "Artwiz-boxed", "Bear2", "Clearlooks", "Clearlooks-3.4",
        "Clearlooks-Olive", "Mikachu", "Natura", "Onyx",
        "Onyx-Citrus", "Orang", "Syscrash"
    };
    for (size_t i = 0; i < sizeof(themes) / sizeof(themes[0]); i++) {
        RrTheme *t = RrThemeNew(inst, themes[i], FALSE,
                                active_font, inactive_font,
                                active_font, inactive_font,
                                active_font, inactive_font);
        assert(t != NULL);
        assert(t->title_height > 0);
        assert(t->fbwidth >= 0);
        RrThemeFree(t);
    }

    // Missing theme with allow_fallback=TRUE must fall back cleanly to Clearlooks-3.4
    RrTheme *fb = RrThemeNew(inst, "nonexistent_theme_99999", TRUE,
                             active_font, inactive_font,
                             active_font, inactive_font,
                             active_font, inactive_font);
    assert(fb != NULL && fb->title_height > 0);
    RrThemeFree(fb);

    RrFontClose(active_font);
    RrFontClose(inactive_font);
    RrInstanceFree(inst);
    XCloseDisplay(dpy);

    printf("test_obrender passed!\n");
    return 0;
}
