#include <assert.h>
#include <stdio.h>
#include <cairo/cairo.h>
#include "text_render.h"

int main(void) {
    /* Verify pure NULL guards */
    text_render_draw(NULL, "Sans", 12.0, 0, 0.0, 0.0, 100.0, 0, 24.0, "Hello");
    text_render_draw(NULL, NULL, 0.0, 1, 0.0, 0.0, 0.0, 1, 0.0, NULL);

    /* Render English, Thai (combining marks), and empty string onto an image surface */
    cairo_surface_t *surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 240, 40);
    assert(surf != NULL);
    cairo_t *cr = cairo_create(surf);
    assert(cr != NULL);

    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 1.0);
    text_render_draw(cr, "Sans", 12.0, 0, 8.0, 0.0, 200.0, 0, 28.0, "กิ่งก้าน ภาษาไทย");
    cairo_surface_flush(surf);
    const unsigned int *px = (const unsigned int *)cairo_image_surface_get_data(surf);
    int stride_px = cairo_image_surface_get_stride(surf) / 4;
    int non_blank = 0;
    for (int y = 0; y < 40; y++) {
        for (int x = 0; x < 240; x++) {
            if (px[y * stride_px + x] != 0) non_blank++;
        }
    }
    assert(non_blank > 0);

    text_render_draw(cr, "Sans", 12.0, 0, 8.0, 0.0, 200.0, 0, 28.0, "สวัสดี น้ำ ผู้ใช้งาน Thai + English");
    text_render_draw(cr, "Sans", 13.0, 1, 8.0, 0.0, 80.0, 1, 28.0, "Very long title that must ellipsize cleanly");
    text_render_draw(cr, "Sans", 12.0, 0, 8.0, 0.0, 100.0, 0, 28.0, "");
    text_render_draw(cr, "Sans", 12.0, 0, 8.0, 0.0, 100.0, 0, 28.0, NULL);

    assert(text_render_uses_pango() == 1);

    cairo_destroy(cr);
    cairo_surface_destroy(surf);
    printf("test_text_render passed! (pango=%d)\n", text_render_uses_pango());
    return 0;
}
