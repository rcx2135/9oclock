#include "single-pixel-buffer-v1.h"
"
#include "viewporter.h"
#include "wayland-client-core.h"
#include "wayland-client-protocol.h"
#include "xdg-decoration-unstable-v1.h"
#include "xdg-shell.h"
#include <stdio.h>
#include <string.h>
#include <wayland-client.h>

    typedef struct {
  struct wl_display *display;
  struct wl_registry *registry;
  struct wl_compositor *compositor;

  struct xdg_wm_base *wm_base;
  struct wl_surface *surface;
  struct xdg_surface *xdg_surface;
  struct xdg_toplevel *xdg_toplevel;
  struct zxdg_toplevel_decoration_v1 *decoration;
  struct wp_single_pixel_buffer_manager_v1 *buffer_manager;
  struct wp_viewport *viewport;
  struct wl_buffer *buffer;
} n_ctx_t;

void registry_global_handler(void *data, struct wl_registry *wl_registry,
                             uint32_t name, const char *interface,
                             uint32_t version) {
  n_ctx_t *ctx = (n_ctx_t *)data;
  if (strcmp(interface, wl_compositor_interface.name) == 0) //"wl_compositor"
    ctx->compositor =
        wl_registry_bind(wl_registry, name, &wl_compositor_interface, version);
  else if (strcmp(interface, xdg_wm_base_interface.name) == 0)
    ctx->wm_base =
        wl_registry_bind(wl_registry, name, &xdg_wm_base_interface, version);
  else if (strcmp(interface, wl_surface_interface.name) == 0)
    ctx->surface =
        wl_registry_bind(wl_registry, name, &wl_surface_interface, version);
  else if (strcmp(interface, xdg_surface_interface.name) == 0)
    ctx->xdg_surface =
        wl_registry_bind(wl_registry, name, &xdg_surface_interface, version);
  else if (strcmp(interface, xdg_toplevel_interface.name) == 0)
    ctx->xdg_toplevel =
        wl_registry_bind(wl_registry, name, &xdg_toplevel_interface, version);
  else if (strcmp(interface, zxdg_toplevel_decoration_v1_interface.name) == 0)
    ctx->decoration = wl_registry_bind(
        wl_registry, name, &zxdg_toplevel_decoration_v1_interface, version);
  else if (strcmp(interface, wp_single_pixel_buffer_manager_v1_interface.name) == 0)
    ctx->buffer = wl_registry_bind(
        wl_registry, name, &wp_single_pixel_buffer_manager_v1_interface, version);
  else if (strcmp(interface, wp_viewport_interface.name) == 0)
    ctx->viewport =
        wl_registry_bind(wl_registry, name, &wp_viewport_interface, version);
  else if (strcmp(interface, wl_buffer_interface.name) == 0)
    ctx->buffer =
        wl_registry_bind(wl_registry, name, &wl_buffer_interface, version);
}

static struct wl_registry_listener listener = {.global =
                                                   registry_global_handler};

int main() {
  n_ctx_t ctx = {};
  ctx.display = wl_display_connect(NULL);
  ctx.registry = wl_display_get_registry(ctx.display);

  wl_registry_add_listener(ctx.registry, &listener, &ctx);
  wl_display_roundtrip(ctx.display);

  while (wl_display_dispatch(ctx.display) != -1) {
  }

  return 0;
}
