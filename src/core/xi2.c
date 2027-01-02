#include <string.h>
#include "xi2.h"

#ifdef HAVE_XI2
#include <X11/extensions/XInput2.h>
#endif

int xi2_version_supported(int major, int minor) {
    if (major < 2 || minor < 0) return 0;
    return 1;
}

#ifdef HAVE_XI2
void xi2_refresh_devices(Display *dpy, Xi2State *state) {
    if (!dpy || !state || !state->enabled) return;
    int ndevices = 0;
    XIDeviceInfo *info = XIQueryDevice(dpy, XIAllDevices, &ndevices);
    if (!info) return;
    int total = 0;
    int pointers = 0;
    int keyboards = 0;
    if (ndevices > 0 && ndevices <= 4096) {
        total = ndevices;
        for (int i = 0; i < ndevices; i++) {
            if (info[i].use == XIMasterPointer || info[i].use == XISlavePointer) {
                pointers++;
            } else if (info[i].use == XIMasterKeyboard || info[i].use == XISlaveKeyboard) {
                keyboards++;
            }
        }
    }
    XIFreeDeviceInfo(info);
    state->device_count = total;
    state->pointer_count = pointers;
    state->keyboard_count = keyboards;
}

int xi2_init(Display *dpy, Window root, Xi2State *out) {
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!dpy || root == None) return 0;

    int opcode = 0, ev_base = 0, err_base = 0;
    if (!XQueryExtension(dpy, "XInputExtension", &opcode, &ev_base, &err_base)) {
        return 0;
    }

    int major = 2;
    int minor = 2;
    Status st = XIQueryVersion(dpy, &major, &minor);
    if (st != Success || !xi2_version_supported(major, minor)) {
        major = 2;
        minor = 0;
        st = XIQueryVersion(dpy, &major, &minor);
        if (st != Success || !xi2_version_supported(major, minor)) {
            return 0;
        }
    }

    unsigned char mask_bytes[XIMaskLen(XI_HierarchyChanged)];
    memset(mask_bytes, 0, sizeof(mask_bytes));
    XISetMask(mask_bytes, XI_HierarchyChanged);

    XIEventMask evmask;
    evmask.deviceid = XIAllDevices;
    evmask.mask_len = (int)sizeof(mask_bytes);
    evmask.mask = mask_bytes;
    XISelectEvents(dpy, root, &evmask, 1);

    out->enabled = 1;
    out->opcode = opcode;
    out->ev_base = ev_base;
    out->err_base = err_base;
    out->major = major;
    out->minor = minor;
    xi2_refresh_devices(dpy, out);
    return 1;
}

int xi2_handle_event(Display *dpy, Xi2State *state, XEvent *ev) {
    if (!dpy || !state || !state->enabled || !ev) return 0;
    if (ev->type != GenericEvent || ev->xcookie.extension != state->opcode) {
        return 0;
    }
    if (!XGetEventData(dpy, &ev->xcookie)) {
        return 0;
    }
    int handled = 0;
    if (ev->xcookie.evtype == XI_HierarchyChanged) {
        xi2_refresh_devices(dpy, state);
        handled = 1;
    }
    XFreeEventData(dpy, &ev->xcookie);
    return handled;
}
#else
void xi2_refresh_devices(Display *dpy, Xi2State *state) {
    (void)dpy;
    (void)state;
}

int xi2_init(Display *dpy, Window root, Xi2State *out) {
    (void)dpy;
    (void)root;
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    return 0;
}

int xi2_handle_event(Display *dpy, Xi2State *state, XEvent *ev) {
    (void)dpy;
    (void)state;
    (void)ev;
    return 0;
}
#endif
