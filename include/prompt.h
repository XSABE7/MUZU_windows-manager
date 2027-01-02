#ifndef MUZU_PROMPT_H
#define MUZU_PROMPT_H

#include <X11/Xlib.h>
#include "obrender/theme.h"

typedef enum {
    PROMPT_WAIT = 0,
    PROMPT_KILL = 1
} PromptChoice;

typedef void (*PromptCallback)(Window target_win, PromptChoice choice, void *userdata);

typedef struct PromptDialog {
    int is_visible;
    int has_kbd_grab;
    Window target_win;
    PromptChoice selected;
    Window win;
    RrTheme *ob_theme;
    PromptCallback callback;
    void *userdata;
    int x;
    int y;
    int width;
    int height;
    int wait_x;
    int wait_y;
    int wait_w;
    int wait_h;
    int kill_x;
    int kill_y;
    int kill_w;
    int kill_h;
    int heading_h;
    int title_h;
    char title[256];
} PromptDialog;

void prompt_init(PromptDialog *p, RrTheme *ob_theme, PromptCallback cb, void *userdata);
void prompt_set_ob_theme(PromptDialog *p, RrTheme *ob_theme);
int prompt_show(Display *dpy, PromptDialog *p, Window target_win, const char *title,
                int screen_w, int screen_h);
void prompt_hide(Display *dpy, PromptDialog *p);
void prompt_render(Display *dpy, PromptDialog *p);
int prompt_handle_event(Display *dpy, PromptDialog *p, const XEvent *ev);
void prompt_select_step(Display *dpy, PromptDialog *p, int delta);
void prompt_activate_selected(Display *dpy, PromptDialog *p);

#endif /* MUZU_PROMPT_H */
