#include <pango/pangocairo.h>
#include "text_render.h"

int text_render_uses_pango(void) {
    return 1;
}

void text_render_draw(cairo_t *cr, const char *font_family, double size_px, int bold,
                      double x, double y, double max_width, int h_align,
                      double v_center_height, const char *text) {
    if (!cr || !text || text[0] == '\0') return;
    const char *fam = (font_family && font_family[0] != '\0') ? font_family : "Sans";
    double sz = (size_px > 1.0 && size_px <= 128.0) ? size_px : 12.0;

    PangoLayout *layout = pango_cairo_create_layout(cr);
    if (!layout) return;

    PangoFontDescription *desc = pango_font_description_new();
    if (desc) {
        pango_font_description_set_family(desc, fam);
        pango_font_description_set_weight(desc, bold ? PANGO_WEIGHT_BOLD : PANGO_WEIGHT_NORMAL);
        pango_font_description_set_absolute_size(desc, sz * PANGO_SCALE);
        pango_layout_set_font_description(layout, desc);
        pango_font_description_free(desc);
    }

    pango_layout_set_single_paragraph_mode(layout, TRUE);
    pango_layout_set_text(layout, text, -1);

    if (max_width > 0.0) {
        pango_layout_set_width(layout, (int)(max_width * PANGO_SCALE));
        pango_layout_set_ellipsize(layout, PANGO_ELLIPSIZE_END);
    } else {
        pango_layout_set_width(layout, -1);
        pango_layout_set_ellipsize(layout, PANGO_ELLIPSIZE_NONE);
    }

    pango_layout_set_alignment(layout, (h_align == TEXT_ALIGN_CENTER)
                                           ? PANGO_ALIGN_CENTER
                                           : PANGO_ALIGN_LEFT);

    int lw = 0, lh = 0;
    pango_layout_get_pixel_size(layout, &lw, &lh);
    double draw_y = (v_center_height > 0.0) ? (y + (v_center_height - (double)lh) * 0.5) : y;

    cairo_move_to(cr, x, draw_y);
    pango_cairo_show_layout(cr, layout);
    g_object_unref(layout);
}
