#include "wayland-client-core.h"
#include "wayland-client-protocol.h"
#include "xdg-shell.h"
#include <stdio.h>
#include <string.h>
#include <wayland-client.h>

typedef struct {
  struct wl_display *display;
  struct wl_registry *registry;
  struct wl_compositor *compositor;
} n_ctx_t;

void global(void *data, struct wl_registry *wl_registry, uint32_t name,
            const char *interface, uint32_t version) {
  n_ctx_t *ctx = (n_ctx_t *)data;
  if (strcmp(interface, wl_compositor_interface.name) == 0) { //"wl_compositor"
    ctx->compositor =
        wl_registry_bind(wl_registry, name, &wl_compositor_interface, version);
  }
}

static struct wl_registry_listener listener = {.global = global};

int main() {
  n_ctx_t ctx = {};
  ctx.display = wl_display_connect(NULL);
  ctx.registry = wl_display_get_registry(ctx.display);

  wl_registry_add_listener(ctx.registry, &listener, &ctx);
  wl_display_roundtrip(ctx.display);
  return 0;
}
