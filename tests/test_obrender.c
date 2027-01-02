#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <X11/Xlib.h>
#include <glib.h>
#include <cairo/cairo.h>
#include <unistd.h>

#include "obrender/render.h"
#include "obrender/theme.h"
#include "obrender/image.h"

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

    // 4. Custom Openbox theme with SVG (close.svg) and PNG (max.png) button icons
    char tmp_base[] = "/tmp/muzu_ob_img_XXXXXX";
    assert(mkdtemp(tmp_base) != NULL);
    char *ob3 = g_build_filename(tmp_base, "openbox-3", NULL);
    assert(g_mkdir_with_parents(ob3, 0700) == 0);

    char *themerc_path = g_build_filename(ob3, "themerc", NULL);
    assert(g_file_set_contents(
        themerc_path,
        "border.width: 1\n"
        "padding.width: 2\n"
        "window.active.title.bg: solid flat\n"
        "window.active.title.bg.color: #303030\n"
        "window.active.button.unpressed.bg: solid flat\n"
        "window.active.button.unpressed.bg.color: #202020\n"
        "window.inactive.title.bg: solid flat\n"
        "window.inactive.title.bg.color: #404040\n"
        "window.inactive.button.unpressed.bg: solid flat\n"
        "window.inactive.button.unpressed.bg.color: #303030\n",
        -1, NULL) == TRUE);

    char *svg_path = g_build_filename(ob3, "close.svg", NULL);
    assert(g_file_set_contents(
        svg_path,
        "<svg xmlns='http://www.w3.org/2000/svg' width='16' height='16'>"
        "<rect x='2' y='2' width='12' height='12' fill='#ff3333'/>"
        "</svg>",
        -1, NULL) == TRUE);

    char *png_path = g_build_filename(ob3, "max.png", NULL);
    cairo_surface_t *psurf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 16, 16);
    cairo_t *pcr = cairo_create(psurf);
    cairo_set_source_rgba(pcr, 0.2, 0.9, 0.3, 1.0);
    cairo_rectangle(pcr, 2, 2, 12, 12);
    cairo_fill(pcr);
    cairo_destroy(pcr);
    assert(cairo_surface_write_to_png(psurf, png_path) == CAIRO_STATUS_SUCCESS);
    cairo_surface_destroy(psurf);

    RrTheme *img_t = RrThemeNew(inst, tmp_base, FALSE,
                                active_font, inactive_font,
                                active_font, inactive_font,
                                active_font, inactive_font);
    assert(img_t != NULL);
    assert(img_t->btn_close->unpressed_image != NULL);
    assert(img_t->btn_max->unpressed_image != NULL);
    assert(img_t->btn_close->a_focused_unpressed->texture[0].type == RR_TEXTURE_IMAGE);
    assert(img_t->btn_max->a_focused_unpressed->texture[0].type == RR_TEXTURE_IMAGE);

    // Render SVG close button and PNG max button and verify pixels are drawn
    Pixmap pc = RrPaintPixmap(img_t->btn_close->a_focused_unpressed, 16, 16);
    assert(pc == None); // first paint returns oldp=None
    assert(img_t->btn_close->a_focused_unpressed->pixmap != None);
    RrPixel32 c_center = img_t->btn_close->a_focused_unpressed->surface.pixel_data[8 * 16 + 8];
    assert(((c_center >> RrDefaultRedOffset) & 0xFFU) > 200);

    Pixmap pm = RrPaintPixmap(img_t->btn_max->a_focused_unpressed, 16, 16);
    assert(pm == None);
    assert(img_t->btn_max->a_focused_unpressed->pixmap != None);
    RrPixel32 m_center = img_t->btn_max->a_focused_unpressed->surface.pixel_data[8 * 16 + 8];
    assert(((m_center >> RrDefaultGreenOffset) & 0xFFU) > 200);

    RrThemeFree(img_t);
    unlink(png_path);
    unlink(svg_path);
    unlink(themerc_path);
    rmdir(ob3);
    rmdir(tmp_base);
    g_free(png_path);
    g_free(svg_path);
    g_free(themerc_path);
    g_free(ob3);

    RrFontClose(active_font);
    RrFontClose(inactive_font);
    RrInstanceFree(inst);
    XCloseDisplay(dpy);

    printf("test_obrender passed!\n");
    return 0;
}
