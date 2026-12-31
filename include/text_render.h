#ifndef MUZU_TEXT_RENDER_H
#define MUZU_TEXT_RENDER_H

#include <cairo/cairo.h>

#define TEXT_ALIGN_LEFT   0
#define TEXT_ALIGN_CENTER 1

int text_render_uses_pango(void);

/* Draw single-line UTF-8 text with font fallback & ellipsize when Pango is enabled.
 * If v_center_height > 0, vertically centers text within [y, y + v_center_height].
 * Otherwise treats y as top-baseline position. */
void text_render_draw(cairo_t *cr, const char *font_family, double size_px, int bold,
                      double x, double y, double max_width, int h_align,
                      double v_center_height, const char *text);

#endif /* MUZU_TEXT_RENDER_H */
