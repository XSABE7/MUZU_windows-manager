# this for MUZU made in 2026-10-19 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
# MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

PREFIX ?= /usr/local
BINDIR ?= $(PREFIX)/bin
DATADIR ?= /usr/share
XSESSIONSDIR ?= $(DATADIR)/xsessions

CC ?= gcc
MUZUWM_VERSION := $(shell tr -d '\r\n"'\''\\$$' < VERSION)
CFLAGS ?= -Wall -Wextra -Wformat -Wformat-security -pedantic -std=c11 -O2 -fstack-protector-strong -fstack-clash-protection -D_FORTIFY_SOURCE=2
CFLAGS += -Iinclude -DMUZUWM_VERSION='"$(MUZUWM_VERSION)"' $(shell pkg-config --cflags cairo x11 xrandr xext)
LDFLAGS ?= -Wl,-z,relro,-z,now,-z,noexecstack
LIBS = $(shell pkg-config --libs cairo x11 xrandr xext)

USE_GTK3 ?= auto
GTK3_AVAILABLE := $(shell pkg-config --exists gtk+-3.0 && echo 1 || echo 0)
ifeq ($(USE_GTK3),1)
    CFLAGS += -DHAVE_GTK3=1 $(shell pkg-config --cflags gtk+-3.0)
    LIBS += $(shell pkg-config --libs gtk+-3.0)
else ifeq ($(USE_GTK3),auto)
    ifeq ($(GTK3_AVAILABLE),1)
        CFLAGS += -DHAVE_GTK3=1 $(shell pkg-config --cflags gtk+-3.0)
        LIBS += $(shell pkg-config --libs gtk+-3.0)
    endif
endif

USE_XINERAMA ?= auto
XINERAMA_AVAILABLE := $(shell pkg-config --exists xinerama && echo 1 || echo 0)
ifeq ($(USE_XINERAMA),1)
    CFLAGS += -DHAVE_XINERAMA=1 $(shell pkg-config --cflags xinerama)
    LIBS += $(shell pkg-config --libs xinerama)
else ifeq ($(USE_XINERAMA),auto)
    ifeq ($(XINERAMA_AVAILABLE),1)
        CFLAGS += -DHAVE_XINERAMA=1 $(shell pkg-config --cflags xinerama)
        LIBS += $(shell pkg-config --libs xinerama)
    endif
endif

USE_SM ?= auto
SM_AVAILABLE := $(shell pkg-config --exists sm ice && echo 1 || echo 0)
ifeq ($(USE_SM),1)
    CFLAGS += -DHAVE_SM=1 $(shell pkg-config --cflags sm ice)
    LIBS += $(shell pkg-config --libs sm ice)
else ifeq ($(USE_SM),auto)
    ifeq ($(SM_AVAILABLE),1)
        CFLAGS += -DHAVE_SM=1 $(shell pkg-config --cflags sm ice)
        LIBS += $(shell pkg-config --libs sm ice)
    endif
endif

USE_XI2 ?= auto
XI2_AVAILABLE := $(shell pkg-config --exists xi && echo 1 || echo 0)
ifeq ($(USE_XI2),1)
    CFLAGS += -DHAVE_XI2=1 $(shell pkg-config --cflags xi)
    LIBS += $(shell pkg-config --libs xi)
else ifeq ($(USE_XI2),auto)
    ifeq ($(XI2_AVAILABLE),1)
        CFLAGS += -DHAVE_XI2=1 $(shell pkg-config --cflags xi)
        LIBS += $(shell pkg-config --libs xi)
    endif
endif

USE_PANGO ?= auto
PANGO_AVAILABLE := $(shell pkg-config --exists pangocairo && echo 1 || echo 0)
ifeq ($(USE_PANGO),1)
    CFLAGS += -DHAVE_PANGO=1 $(shell pkg-config --cflags pangocairo)
    LIBS += $(shell pkg-config --libs pangocairo)
else ifeq ($(USE_PANGO),auto)
    ifeq ($(PANGO_AVAILABLE),1)
        CFLAGS += -DHAVE_PANGO=1 $(shell pkg-config --cflags pangocairo)
        LIBS += $(shell pkg-config --libs pangocairo)
    endif
endif

SRCS = \
	src/core/wm.c src/core/atoms.c src/core/wm_sync.c src/core/startup_notify.c src/core/ping.c src/core/wm_selection.c src/core/colormap.c src/core/session.c src/core/xi2.c src/core/ipc.c src/core/main.c \
	src/eventcore/events.c src/eventcore/events_keys.c src/eventcore/events_pointer.c src/eventcore/events_property.c src/eventcore/events_ewmh.c \
	src/actions/actions.c src/actions/actions_layout.c src/actions/actions_stack.c src/actions/actions_client.c \
	src/client/client_props.c src/client/ewmh.c src/client/frame.c src/client/moveresize.c src/client/shape.c \
	src/layout/bsp.c src/layout/monitors.c src/layout/workspace.c src/layout/struts.c \
	src/ui/theme.c src/ui/text_render.c src/ui/beb4u.c src/ui/menu.c src/ui/alttab.c src/ui/snap_preview.c \
	src/config/config_rules.c src/config/config_gen.c
OBJS = $(SRCS:.c=.o)

all: muzuwm

tests: test_atoms test_struts test_snap_preview test_layout test_client_props test_ewmh test_monitors test_workspace test_config_rules test_config_gen test_theme test_text_render test_beb4u test_menu test_alttab test_bsp test_wm_sync test_moveresize test_shape test_startup_notify test_ping test_wm_selection test_colormap test_session test_xi2 test_ipc

%.o: %.c
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

test_atoms: tests/test_atoms.c src/core/atoms.c
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

test_struts: tests/test_struts.c src/layout/struts.c
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

test_snap_preview: tests/test_snap_preview.c src/ui/snap_preview.c src/ui/theme.c
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

test_layout: tests/test_layout.c src/core/wm.c
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

test_client_props: tests/test_client_props.c src/client/client_props.c
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

test_ewmh: tests/test_ewmh.c src/client/ewmh.c src/core/wm.c
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

test_monitors: tests/test_monitors.c src/layout/monitors.c src/layout/struts.c
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

test_workspace: tests/test_workspace.c src/layout/workspace.c src/core/wm.c
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

test_config_rules: tests/test_config_rules.c src/config/config_rules.c src/config/config_gen.c
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

test_config_gen: tests/test_config_gen.c src/config/config_gen.c
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

test_theme: tests/test_theme.c src/ui/theme.c
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

test_text_render: tests/test_text_render.c src/ui/text_render.c
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

test_beb4u: tests/test_beb4u.c src/ui/beb4u.c src/ui/text_render.c src/ui/theme.c
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

test_menu: tests/test_menu.c src/ui/menu.c src/ui/text_render.c src/ui/theme.c
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

test_alttab: tests/test_alttab.c src/ui/alttab.c src/ui/text_render.c src/ui/theme.c
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

test_bsp: tests/test_bsp.c src/layout/bsp.c
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

test_wm_sync: tests/test_wm_sync.c src/core/wm_sync.c
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

test_moveresize: tests/test_moveresize.c include/moveresize.h
	$(CC) $(CFLAGS) $(LDFLAGS) tests/test_moveresize.c -o $@ $(LIBS)

test_shape: tests/test_shape.c src/client/shape.c src/core/wm.c
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

test_startup_notify: tests/test_startup_notify.c src/core/startup_notify.c
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

test_ping: tests/test_ping.c src/core/ping.c src/client/client_props.c
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

test_wm_selection: tests/test_wm_selection.c src/core/wm_selection.c
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

test_colormap: tests/test_colormap.c src/core/colormap.c
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

test_session: tests/test_session.c src/core/session.c
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

test_xi2: tests/test_xi2.c src/core/xi2.c
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

test_ipc: tests/test_ipc.c src/core/ipc.c src/config/config_rules.c src/config/config_gen.c
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

-include $(OBJS:.o=.d)

src/core/main.o src/core/ipc.o: VERSION

muzuwm: $(OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

asan: CFLAGS += -fsanitize=address,undefined -fno-omit-frame-pointer -g -O1
asan: LDFLAGS += -fsanitize=address,undefined
asan: LIBS += -fsanitize=address,undefined
asan: clean all

clean:
	rm -f src/*.o src/*.d src/*/*.o src/*/*.d test_atoms test_struts test_snap_preview test_layout test_client_props test_ewmh test_monitors test_workspace test_config_rules test_config_gen test_theme test_text_render test_beb4u test_menu test_alttab test_bsp test_wm_sync test_moveresize test_shape test_startup_notify test_ping test_wm_selection test_colormap test_session test_xi2 test_ipc muzuwm

install: muzuwm
	install -d "$(DESTDIR)$(BINDIR)"
	install -m 755 muzuwm "$(DESTDIR)$(BINDIR)/muzuwm"
	rm -f -- "$(DESTDIR)$(BINDIR)/mzml"
	install -m 755 bin/muzu-session "$(DESTDIR)$(BINDIR)/muzu-session"
	install -m 755 bin/muzu "$(DESTDIR)$(BINDIR)/muzu"
	ln -sf muzu "$(DESTDIR)$(BINDIR)/muzu-s"
	install -m 755 Python/muzuwm_settings.py "$(DESTDIR)$(BINDIR)/muzuwm-settings"
	rm -f -- "$(DESTDIR)$(BINDIR)/muzuwm-updater"
	install -d "$(DESTDIR)$(XSESSIONSDIR)"
	install -m 644 desktop/muzuwm.desktop "$(DESTDIR)$(XSESSIONSDIR)/muzuwm.desktop"
	install -d "$(DESTDIR)$(PREFIX)/share/xdg-desktop-portal"
	install -m 644 config/muzuwm-portals.conf "$(DESTDIR)$(PREFIX)/share/xdg-desktop-portal/muzuwm-portals.conf"
	install -d "$(DESTDIR)/etc/muzuwm"
	install -m 644 VERSION "$(DESTDIR)/etc/muzuwm/VERSION"
	install -m 644 config/muzuwm.conf "$(DESTDIR)/etc/muzuwm/muzuwm.conf"
	install -m 644 config/shortcuts.conf "$(DESTDIR)/etc/muzuwm/shortcuts.conf"
	install -m 644 config/b4u.conf "$(DESTDIR)/etc/muzuwm/b4u.conf"
	install -m 644 config/picom.conf "$(DESTDIR)/etc/muzuwm/picom.conf"

uninstall:
	rm -f -- "$(DESTDIR)$(BINDIR)/muzuwm"
	rm -f -- "$(DESTDIR)$(BINDIR)/mzml"
	rm -f -- "$(DESTDIR)$(BINDIR)/muzu-session"
	rm -f -- "$(DESTDIR)$(BINDIR)/muzu"
	rm -f -- "$(DESTDIR)$(BINDIR)/muzu-s"
	rm -f -- "$(DESTDIR)$(BINDIR)/muzuwm-settings"
	rm -f -- "$(DESTDIR)$(BINDIR)/muzuwm-updater"
	rm -f -- "$(DESTDIR)$(XSESSIONSDIR)/muzuwm.desktop"
	rm -f -- "$(DESTDIR)$(PREFIX)/share/xdg-desktop-portal/muzuwm-portals.conf"
	rm -rf -- "$(DESTDIR)/etc/muzuwm"

.PHONY: all tests clean asan install uninstall
# dont forget this file and fix it if you add something new ok?