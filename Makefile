# this for MUZU made in 2026-10-19 by peachyx86SABE7, Fix and verify by Gemini 4 Hydorgen, Gemini 4 Helium and peachyX86SABE7
# MODIFINE AND PR ARE OPEN WITH APPOVE BY peachyX86SABE7 ONLY

PREFIX ?= /usr/local
BINDIR ?= $(PREFIX)/bin
DATADIR ?= /usr/share
XSESSIONSDIR ?= $(DATADIR)/xsessions

CC ?= gcc
MUZUWM_VERSION := $(shell tr -d '\r\n"'\''\\$$' < VERSION)
CFLAGS ?= -Wall -Wextra -Wformat -Wformat-security -pedantic -std=c11 -O2 -fstack-protector-strong -fstack-clash-protection -D_FORTIFY_SOURCE=2
$(if $(shell pkg-config --exists glib-2.0 gdk-pixbuf-2.0 pangoxft xft && echo 1),,$(error glib-2.0, gdk-pixbuf-2.0, pangoxft, and xft are required))
CFLAGS += -Iinclude -Isrc -DMUZUWM_VERSION='"$(MUZUWM_VERSION)"' -DMUZUWM_THEMES_DIR='"$(PREFIX)/share/muzuwm/themes"' -DENABLE_NLS=1 -DMUZUWM_LOCALE_DIR='"$(DATADIR)/locale"' $(shell pkg-config --cflags x11 xrandr xext glib-2.0 pangoxft xft)
OBRENDER_CFLAGS = -Wall -std=gnu11 -O2 -Wno-pedantic -Wno-unused-parameter -Wno-sign-compare -Wno-cast-function-type -Wno-deprecated-declarations -fstack-protector-strong -D_FORTIFY_SOURCE=2 -Iinclude -Isrc -Isrc/obrender -DDEFAULT_THEME='"Clearlooks-3.4"' -DMUZUWM_THEMES_DIR='"$(PREFIX)/share/muzuwm/themes"' $(shell pkg-config --cflags x11 glib-2.0 gdk-pixbuf-2.0 pangoxft xft)
LDFLAGS ?= -Wl,-z,relro,-z,now,-z,noexecstack
LIBS = $(shell pkg-config --libs x11 xrandr xext glib-2.0 gdk-pixbuf-2.0 pangoxft xft)

define opt_pkg
USE_$(1) ?= auto
ifeq ($$(USE_$(1)),1)
    CFLAGS += -DHAVE_$(1)=1 $$(shell pkg-config --cflags $(2))
    LIBS += $$(shell pkg-config --libs $(2))
else ifeq ($$(USE_$(1)),auto)
    ifeq ($$(shell pkg-config --exists $(2) && echo 1 || echo 0),1)
        CFLAGS += -DHAVE_$(1)=1 $$(shell pkg-config --cflags $(2))
        LIBS += $$(shell pkg-config --libs $(2))
    endif
endif
endef

$(eval $(call opt_pkg,XINERAMA,xinerama))
$(eval $(call opt_pkg,SM,sm ice))
$(eval $(call opt_pkg,XI2,xi))

OBRENDER_SRCS = \
	src/obrender/color.c src/obrender/gradient.c src/obrender/render.c src/obrender/font.c \
	src/obrender/mask.c src/obrender/image.c src/obrender/button.c src/obrender/instance.c src/obrender/theme.c
OBRENDER_OBJS = $(OBRENDER_SRCS:.c=.o)

PO_LANGS := $(shell grep -v '^[[:space:]]*\(#\|$$\)' po/LINGUAS 2>/dev/null)
MO_FILES := $(foreach lang,$(PO_LANGS),po/$(lang)/LC_MESSAGES/muzuwm.mo)

SETTINGS_SRCS = src/settings/muzuwm_settings.c src/config/config_rules.c src/config/config_gen.c src/core/i18n.c
SETTINGS_OBJS = $(SETTINGS_SRCS:.c=.o)

SRCS = \
	src/core/wm.c src/core/atoms.c src/core/wm_sync.c src/core/startup_notify.c src/core/ping.c src/core/wm_selection.c src/core/colormap.c src/core/session.c src/core/xi2.c src/core/ipc.c src/core/i18n.c src/core/main.c \
	src/eventcore/events.c src/eventcore/events_keys.c src/eventcore/events_pointer.c src/eventcore/events_property.c src/eventcore/events_ewmh.c \
	src/actions/actions.c src/actions/actions_layout.c src/actions/actions_stack.c src/actions/actions_client.c \
	src/client/client_props.c src/client/ewmh.c src/client/frame.c src/client/framerender.c src/client/moveresize.c \
	src/layout/bsp.c src/layout/monitors.c src/layout/workspace.c src/layout/struts.c \
	src/ui/theme.c src/ui/menu.c src/ui/alttab.c src/ui/prompt.c src/ui/snap_preview.c \
	src/config/config_rules.c src/config/config_gen.c src/config/anim_config.c
OBJS = $(SRCS:.c=.o) $(OBRENDER_OBJS)

all: muzuwm muzuwm-settings po

tests: test_atoms test_struts test_snap_preview test_layout test_client_props test_ewmh test_monitors test_workspace test_config_rules test_config_gen test_anim_config test_theme test_menu test_alttab test_prompt test_bsp test_wm_sync test_moveresize test_startup_notify test_ping test_wm_selection test_colormap test_session test_xi2 test_ipc test_i18n test_obrender test_frame test_framerender

src/obrender/%.o: src/obrender/%.c
	$(CC) $(OBRENDER_CFLAGS) -MMD -MP -c $< -o $@

%.o: %.c
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

test_obrender: tests/test_obrender.c $(OBRENDER_OBJS)
	$(CC) $(CFLAGS) $(shell pkg-config --cflags gdk-pixbuf-2.0) $(LDFLAGS) $^ -o $@ $(LIBS)

test_frame: tests/test_frame.c src/client/frame.c src/core/wm.c $(OBRENDER_OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

test_framerender: tests/test_framerender.c src/client/framerender.c src/client/frame.c src/core/wm.c $(OBRENDER_OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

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

src/config/config_templates.h: config/muzuwm.conf config/shortcuts.conf
	@python3 -c 'import sys; items=[("TEMPLATE_SETTINGS","config/muzuwm.conf"),("TEMPLATE_SHORTCUTS","config/shortcuts.conf")]; open(sys.argv[1],"w").write("".join("static const char "+n+"[] = {\n    "+",".join(f"0x{b:02x}" for b in open(p,"rb").read()+b"\x00")+"\n};\n" for n,p in items))' $@

src/config/config_gen.o: src/config/config_templates.h

test_config_rules: tests/test_config_rules.c src/config/config_rules.c src/config/config_gen.c src/config/config_templates.h
	$(CC) $(CFLAGS) $(LDFLAGS) $(filter-out %.h,$^) -o $@ $(LIBS)

test_config_gen: tests/test_config_gen.c src/config/config_gen.c src/config/config_templates.h
	$(CC) $(CFLAGS) $(LDFLAGS) $(filter-out %.h,$^) -o $@ $(LIBS)

test_anim_config: tests/test_anim_config.c src/config/anim_config.c src/config/config_rules.c src/config/config_gen.c src/config/config_templates.h
	$(CC) $(CFLAGS) $(LDFLAGS) $(filter-out %.h,$^) -o $@ $(LIBS)

test_theme: tests/test_theme.c src/ui/theme.c
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

test_menu: tests/test_menu.c src/ui/menu.c src/ui/theme.c $(OBRENDER_OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

test_alttab: tests/test_alttab.c src/ui/alttab.c src/ui/theme.c $(OBRENDER_OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

test_prompt: tests/test_prompt.c src/ui/prompt.c src/core/ping.c src/client/client_props.c src/core/i18n.c $(OBRENDER_OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

test_bsp: tests/test_bsp.c src/layout/bsp.c
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

test_wm_sync: tests/test_wm_sync.c src/core/wm_sync.c
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

test_moveresize: tests/test_moveresize.c include/moveresize.h
	$(CC) $(CFLAGS) $(LDFLAGS) tests/test_moveresize.c -o $@ $(LIBS)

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

test_ipc: tests/test_ipc.c src/core/ipc.c src/config/config_rules.c src/config/config_gen.c src/config/config_templates.h
	$(CC) $(CFLAGS) $(LDFLAGS) $(filter-out %.h,$^) -o $@ $(LIBS)

test_i18n: tests/test_i18n.c src/core/i18n.c po
	$(CC) $(CFLAGS) $(LDFLAGS) tests/test_i18n.c src/core/i18n.c -o $@ $(LIBS)

po: $(MO_FILES)

po/%/LC_MESSAGES/muzuwm.mo: po/%.po
	@mkdir -p $(dir $@)
	msgfmt -o $@ $<

pot:
	xgettext --from-code=UTF-8 --keyword=_ --keyword=N_ -f po/POTFILES.in -o po/muzuwm.pot

update-po: pot
	@for lang in $(PO_LANGS); do \
		if [ -f "po/$$lang.po" ]; then \
			msgmerge -U "po/$$lang.po" po/muzuwm.pot; \
		fi; \
	done

-include $(OBJS:.o=.d) $(SETTINGS_OBJS:.o=.d)

src/core/main.o src/core/ipc.o: VERSION

muzuwm: $(OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

muzuwm-settings: $(SETTINGS_OBJS) $(OBRENDER_OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

asan: CFLAGS += -fsanitize=address,undefined -fno-omit-frame-pointer -g -O1
asan: LDFLAGS += -fsanitize=address,undefined
asan: LIBS += -fsanitize=address,undefined
asan: clean all

clean:
	rm -f src/*.o src/*.d src/*/*.o src/*/*.d src/config/config_templates.h test_atoms test_struts test_snap_preview test_layout test_client_props test_ewmh test_monitors test_workspace test_config_rules test_config_gen test_anim_config test_theme test_menu test_alttab test_prompt test_bsp test_wm_sync test_moveresize test_startup_notify test_ping test_wm_selection test_colormap test_session test_xi2 test_ipc test_i18n test_obrender test_frame test_framerender muzuwm muzuwm-settings $(MO_FILES)
	@for lang in $(PO_LANGS); do \
		rm -rf -- "po/$$lang"; \
	done

install: muzuwm muzuwm-settings po
	install -d "$(DESTDIR)$(BINDIR)"
	install -m 755 muzuwm "$(DESTDIR)$(BINDIR)/muzuwm"
	rm -f -- "$(DESTDIR)$(BINDIR)/mzml"
	install -m 755 bin/muzu-session "$(DESTDIR)$(BINDIR)/muzu-session"
	install -m 755 bin/muzu "$(DESTDIR)$(BINDIR)/muzu"
	ln -sf muzu "$(DESTDIR)$(BINDIR)/muzu-s"
	install -m 755 muzuwm-settings "$(DESTDIR)$(BINDIR)/muzuwm-settings"
	rm -f -- "$(DESTDIR)$(BINDIR)/muzuwm-updater"
	install -d "$(DESTDIR)$(XSESSIONSDIR)"
	install -m 644 desktop/muzuwm.desktop "$(DESTDIR)$(XSESSIONSDIR)/muzuwm.desktop"
	rm -f -- "$(DESTDIR)$(PREFIX)/share/xdg-desktop-portal/muzuwm-portals.conf"
	install -d "$(DESTDIR)/etc/muzuwm"
	install -m 644 VERSION "$(DESTDIR)/etc/muzuwm/VERSION"
	install -m 644 config/muzuwm.conf "$(DESTDIR)/etc/muzuwm/muzuwm.conf"
	install -m 644 config/shortcuts.conf "$(DESTDIR)/etc/muzuwm/shortcuts.conf"
	install -m 644 config/picom.conf "$(DESTDIR)/etc/muzuwm/picom.conf"
	install -d "$(DESTDIR)$(PREFIX)/share/muzuwm/themes"
	cp -r themes/* "$(DESTDIR)$(PREFIX)/share/muzuwm/themes/"
	@for lang in $(PO_LANGS); do \
		if [ -f "po/$$lang/LC_MESSAGES/muzuwm.mo" ]; then \
			install -d "$(DESTDIR)$(DATADIR)/locale/$$lang/LC_MESSAGES"; \
			install -m 644 "po/$$lang/LC_MESSAGES/muzuwm.mo" "$(DESTDIR)$(DATADIR)/locale/$$lang/LC_MESSAGES/muzuwm.mo"; \
		fi; \
	done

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
	rm -rf -- "$(DESTDIR)$(PREFIX)/share/muzuwm/themes"
	rm -rf -- "$(DESTDIR)/etc/muzuwm"
	@for lang in $(PO_LANGS); do \
		rm -f -- "$(DESTDIR)$(DATADIR)/locale/$$lang/LC_MESSAGES/muzuwm.mo"; \
	done

.PHONY: all tests clean asan install uninstall po pot update-po
# dont forget this file and fix it if you add something new ok?