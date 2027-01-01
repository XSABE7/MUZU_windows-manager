#ifndef MUZU_XI2_H
#define MUZU_XI2_H

#include <X11/Xlib.h>

typedef struct {
    int enabled;
    int opcode;
    int ev_base;
    int err_base;
    int major;
    int minor;
    int device_count;
    int pointer_count;
    int keyboard_count;
} Xi2State;

int xi2_version_supported(int major, int minor);
int xi2_init(Display *dpy, Window root, Xi2State *out);
void xi2_refresh_devices(Display *dpy, Xi2State *state);
int xi2_handle_event(Display *dpy, Xi2State *state, XEvent *ev);

#endif /* MUZU_XI2_H */
