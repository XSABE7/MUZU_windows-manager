#include <string.h>
#include "text_render.h"

#ifdef HAVE_PANGO
#include <pango/pangocairo.h>
#endif

int text_render_uses_pango(void) {
#ifdef HAVE_PANGO
    return 1;
#else
    return 0;
#endif
}

void text_render_draw(cairo_t *cr, const char *font_family, double size_px, int bold,
                      double x, double y, double max_width, int h_align,
                      double v_center_height, const char *text) {
    if (!cr || !text || text[0] == '\0') return;
    const char *fam = (font_family && font_family[0] != '\0') ? font_family : "Sans";
    double sz = (size_px > 1.0 && size_px <= 128.0) ? size_px : 12.0;

#ifdef HAVE_PANGO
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
#else
    cairo_save(cr);
    if (max_width > 0.0) {
        cairo_rectangle(cr, x, (v_center_height > 0.0) ? y : (y - sz),
                        max_width, (v_center_height > 0.0) ? v_center_height : (sz * 2.0));
        cairo_clip(cr);
    }
    cairo_select_font_face(cr, fam, CAIRO_FONT_SLANT_NORMAL,
                           bold ? CAIRO_FONT_WEIGHT_BOLD : CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, sz);
    cairo_text_extents_t ext;
    cairo_text_extents(cr, text, &ext);
    double draw_x = x;
    if (h_align == TEXT_ALIGN_CENTER && max_width > 0.0 && ext.width < max_width) {
        draw_x = x + (max_width - ext.width) * 0.5 - ext.x_bearing;
    }
    double draw_y = (v_center_height > 0.0)
                        ? (y + (v_center_height + ext.height) * 0.5 - 1.0)
                        : (y + sz);
    cairo_move_to(cr, draw_x, draw_y);
    cairo_show_text(cr, text);
    cairo_restore(cr);
#endif
}
