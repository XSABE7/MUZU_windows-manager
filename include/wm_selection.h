#ifndef MUZU_WM_SELECTION_H
#define MUZU_WM_SELECTION_H

#include <stddef.h>
#include <X11/Xlib.h>

#define WM_REPLACE_TIMEOUT_MS 5000ULL

int wm_selection_format_atom_name(int screen, char *out, size_t out_size);
int wm_selection_should_replace(Window existing_owner, int replace_flag);
Time wm_selection_acquire_timestamp(Display *dpy, Window owner, Atom prop);
int wm_selection_acquire(Display *dpy, Window root, Window owner, Atom wm_sn_atom,
                         int replace_flag, unsigned long long timeout_ms);
int wm_selection_acquire_ex(Display *dpy, Window root, Window owner, Atom wm_sn_atom,
                            int replace_flag, unsigned long long timeout_ms, Time *out_ts);
void wm_selection_broadcast_manager(Display *dpy, Window root, Window owner,
                                    Atom wm_sn_atom, Time ts);

#endif /* MUZU_WM_SELECTION_H */
