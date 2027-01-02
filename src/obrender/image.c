/* -*- indent-tabs-mode: nil; tab-width: 4; c-basic-offset: 4; -*-

   image.c for the Openbox window manager (MUZUwm gdk-pixbuf PNG/SVG backend)
   Copyright (c) 2003-2007   Dana Jansens

   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; either version 2 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   See the COPYING file for a copy of the GNU General Public License.
*/

#include "image.h"
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <string.h>

extern void ob_rgba_blit(RrPixel32 *dst, int dst_w, int dst_h,
                         const RrTextureRGBA *rgba, const RrRect *area);

RrImage *ob_image_new_from_file(const gchar *path, gint max_w, gint max_h)
{
    GError *err = NULL;
    GdkPixbuf *pb = NULL;

    if (!path || path[0] == '\0')
        return NULL;

    if (max_w > 0 && max_h > 0)
        pb = gdk_pixbuf_new_from_file_at_scale(path, max_w, max_h, TRUE, &err);
    else
        pb = gdk_pixbuf_new_from_file(path, &err);

    if (!pb) {
        if (err) g_error_free(err);
        return NULL;
    }

    gint w = gdk_pixbuf_get_width(pb);
    gint h = gdk_pixbuf_get_height(pb);
    gint n_ch = gdk_pixbuf_get_n_channels(pb);
    gint stride = gdk_pixbuf_get_rowstride(pb);
    const guchar *pixels = gdk_pixbuf_get_pixels(pb);

    if (w <= 0 || h <= 0 || (n_ch != 3 && n_ch != 4) || !pixels || stride < w * n_ch) {
        g_object_unref(pb);
        return NULL;
    }

    RrPixel32 *data = g_new(RrPixel32, (gsize)w * (gsize)h);
    for (gint y = 0; y < h; y++) {
        const guchar *row = pixels + (gsize)y * (gsize)stride;
        for (gint x = 0; x < w; x++) {
            const guchar *p = row + (gsize)x * (gsize)n_ch;
            RrPixel32 r = p[0];
            RrPixel32 g = p[1];
            RrPixel32 b = p[2];
            RrPixel32 a = (n_ch == 4) ? p[3] : 0xFFU;
            data[(gsize)y * (gsize)w + (gsize)x] =
                (a << RrDefaultAlphaOffset) |
                (r << RrDefaultRedOffset) |
                (g << RrDefaultGreenOffset) |
                (b << RrDefaultBlueOffset);
        }
    }
    g_object_unref(pb);

    RrImagePic *pic = g_new0(RrImagePic, 1);
    pic->width = w;
    pic->height = h;
    pic->data = data;

    RrImageSet *set = g_new0(RrImageSet, 1);
    set->original = g_new0(RrImagePic *, 1);
    set->original[0] = pic;
    set->n_original = 1;

    RrImage *img = g_new0(RrImage, 1);
    img->ref = 1;
    img->set = set;
    return img;
}

RrImage *ob_image_ref(RrImage *img)
{
    if (img) img->ref++;
    return img;
}

void ob_image_free(RrImage *img)
{
    if (!img) return;
    if (--img->ref > 0) return;

    if (img->destroy_func)
        img->destroy_func(img, img->destroy_data);

    if (img->set) {
        for (gint i = 0; i < img->set->n_original; i++) {
            if (img->set->original[i]) {
                g_free(img->set->original[i]->data);
                g_free(img->set->original[i]);
            }
        }
        g_free(img->set->original);
        for (gint i = 0; i < img->set->n_resized; i++) {
            if (img->set->resized[i]) {
                g_free(img->set->resized[i]->data);
                g_free(img->set->resized[i]);
            }
        }
        g_free(img->set->resized);
        g_free(img->set);
    }
    g_free(img);
}

void RrImageDrawRGBA(RrPixel32 *target, RrTextureRGBA *rgba,
                     gint target_w, gint target_h,
                     RrRect *area)
{
    ob_rgba_blit(target, target_w, target_h, rgba, area);
}

void RrImageDrawImage(RrPixel32 *target, RrTextureImage *img,
                      gint target_w, gint target_h,
                      RrRect *area)
{
    if (!target || !img || !img->image || !img->image->set ||
        img->image->set->n_original <= 0 || !area)
        return;

    RrImagePic *pic = img->image->set->original[0];
    if (!pic || !pic->data || pic->width <= 0 || pic->height <= 0)
        return;

    RrTextureRGBA rgba;
    memset(&rgba, 0, sizeof(rgba));
    rgba.width = pic->width;
    rgba.height = pic->height;
    rgba.alpha = (img->alpha > 0 && img->alpha <= 0xFF) ? img->alpha : 0xFF;
    rgba.data = pic->data;
    rgba.tx = img->tx;
    rgba.ty = img->ty;
    rgba.twidth = img->twidth;
    rgba.theight = img->theight;
    ob_rgba_blit(target, target_w, target_h, &rgba, area);
}
