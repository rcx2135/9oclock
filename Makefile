BUILDDIR = build
WLDIR := $(BUILDDIR)/wl
ASSETSDIR := $(BUILDDIR)/assets
WLPROTOCOLDIR := $(shell pkg-config wayland-protocols --variable=pkgdatadir)

WLHEADERS := $(WLDIR)/xdg-shell.h $(WLDIR)/xdg-decoration-unstable-v1.h $(WLDIR)/single-pixel-buffer-v1.h $(WLDIR)/viewporter.h


SRC := main.c shm.c
ASSETS := $(ASSETSDIR)/eye.h $(ASSETSDIR)/white.h
WLSRC := $(WLHEADERS:.h=.c)
CFLAGS = -Wall -Wextra -g -I$(WLDIR) -I$(ASSETSDIR)
CFLAGS  += $(shell pkg-config --cflags wayland-client)
LDFLAGS += $(shell pkg-config wayland-client --libs) -lm

OBJS := $(SRC:%.c=$(BUILDDIR)/%.o) $(WLSRC:.c=.o)

TARGET := $(BUILDDIR)/9oclock


all: $(TARGET)

wayland-protocols:
	mkdir -p $(WLDIR)

	wayland-scanner client-header $(WLPROTOCOLDIR)/stable/xdg-shell/xdg-shell.xml $(WLDIR)/xdg-shell.h
	wayland-scanner private-code  $(WLPROTOCOLDIR)/stable/xdg-shell/xdg-shell.xml $(WLDIR)/xdg-shell.c

	wayland-scanner client-header $(WLPROTOCOLDIR)/unstable/xdg-decoration/xdg-decoration-unstable-v1.xml $(WLDIR)/xdg-decoration-unstable-v1.h
	wayland-scanner private-code  $(WLPROTOCOLDIR)/unstable/xdg-decoration/xdg-decoration-unstable-v1.xml $(WLDIR)/xdg-decoration-unstable-v1.c

	wayland-scanner client-header $(WLPROTOCOLDIR)/staging/single-pixel-buffer/single-pixel-buffer-v1.xml $(WLDIR)/single-pixel-buffer-v1.h
	wayland-scanner private-code  $(WLPROTOCOLDIR)/staging/single-pixel-buffer/single-pixel-buffer-v1.xml $(WLDIR)/single-pixel-buffer-v1.c

	wayland-scanner client-header $(WLPROTOCOLDIR)/stable/viewporter/viewporter.xml $(WLDIR)/viewporter.h
	wayland-scanner private-code  $(WLPROTOCOLDIR)/stable/viewporter/viewporter.xml $(WLDIR)/viewporter.c


$(WLDIR)/%.o: $(WLDIR)/%.c
	$(CC) $(CFLAGS) -MMD -MF $(patsubst %.o, %.d, $@) -c $< -o $@

# $(BUILDDIR): make dir dependancies or something
# 	mkdir -p $@

$(ASSETSDIR):
	mkdir -p $(ASSETSDIR)

$(ASSETSDIR)/%.h: assets/%.png | $(ASSETSDIR)
	xxd -i $< > $@

$(SRC): wayland-protocols $(ASSETS)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS)  -o $(TARGET) $(OBJS)

$(BUILDDIR)/%.o: %.c
	mkdir -p $(BUILDDIR)
	$(CC) $(CFLAGS) -c $< -o $@



.DEFAULT_GOAL := all
