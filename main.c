#include "single-pixel-buffer-v1.h"

#include "viewporter.h"
#include "wayland-client-core.h"
#include "wayland-client-protocol.h"
#include "xdg-decoration-unstable-v1.h"
#include "xdg-shell.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wayland-client.h>

typedef struct {
  struct wl_display *display;
  struct wl_registry *registry;
  struct wl_compositor *compositor;

  struct xdg_wm_base *wm_base;
  struct wp_single_pixel_buffer_manager_v1 *buffer_manager;
  struct zxdg_decoration_manager_v1 *decoration_manager;
  struct wp_viewporter *viewporter;

  struct wl_surface *surface;
  struct xdg_surface *xdg_surface;
  struct xdg_toplevel *xdg_toplevel;
  struct wp_viewport *viewport;
  struct wl_buffer *buffer;
  struct zxdg_toplevel_decoration_v1 *decoration;

  int width;
  int height;
} n_ctx_t;

static void wm_base_ping(void *data, struct xdg_wm_base *xdg_wm_base,
                         uint32_t serial) {
  xdg_wm_base_pong(xdg_wm_base, serial);
}

static struct xdg_wm_base_listener wm_base_listener = {.ping = wm_base_ping};

static void registry_global_handler(void *data, struct wl_registry *wl_registry,
                                    uint32_t name, const char *interface,
                                    uint32_t version) {
  n_ctx_t *ctx = data;
  if (strcmp(interface, wl_compositor_interface.name) == 0)
    ctx->compositor =
        wl_registry_bind(wl_registry, name, &wl_compositor_interface, version);
  else if (strcmp(interface, xdg_wm_base_interface.name) == 0) {
    ctx->wm_base =
        wl_registry_bind(wl_registry, name, &xdg_wm_base_interface, version);
    xdg_wm_base_add_listener(ctx->wm_base, &wm_base_listener, data);
  }

  else if (strcmp(interface,
                  wp_single_pixel_buffer_manager_v1_interface.name) == 0)
    ctx->buffer_manager =
        wl_registry_bind(wl_registry, name,
                         &wp_single_pixel_buffer_manager_v1_interface, version);

  else if (strcmp(interface, zxdg_decoration_manager_v1_interface.name) == 0)
    ctx->decoration_manager = wl_registry_bind(
        wl_registry, name, &zxdg_decoration_manager_v1_interface, version);

  else if (strcmp(interface, wp_viewporter_interface.name) == 0)
    ctx->viewporter =
        wl_registry_bind(wl_registry, name, &wp_viewporter_interface, version);

  printf("Composer: %p, wm_base: %p, buffer manager: %p, deco manager: %p, "
         "viewporter: %p\n",
         ctx->compositor, ctx->wm_base, ctx->buffer_manager,
         ctx->decoration_manager, ctx->viewporter);
}

static void toplevel_close(void *data, struct xdg_toplevel *xdg_toplevel) {}

static void toplevel_configure(void *data, struct xdg_toplevel *xdg_toplevel,
                               int32_t width, int32_t height,
                               struct wl_array *states) {
  n_ctx_t *ctx = data;
  if (width)
    ctx->width = width;
  if (height)
    ctx->height = height;
}

static void toplevel_configure_bounds(void *data,
                                      struct xdg_toplevel *xdg_toplevel,
                                      int32_t width, int32_t height) {}

static void toplevel_wm_capabilities(void *data,
                                     struct xdg_toplevel *xdg_toplevel,
                                     struct wl_array *capabilities) {}

static void surface_configure(void *data, struct xdg_surface *xdg_surface,
                              uint32_t serial) {
  n_ctx_t *ctx = data;
  xdg_surface_ack_configure(xdg_surface, serial);
  wl_surface_attach(ctx->surface, ctx->buffer, 0, 0);
  wl_surface_damage_buffer(ctx->surface, 0, 0, ctx->width, ctx->height);
  wl_surface_commit(ctx->surface);
}

static struct wl_registry_listener wl_registry_listener = {
    .global = registry_global_handler};

static struct xdg_toplevel_listener toplevel_listener = {
    .close = toplevel_close,
    .configure = toplevel_configure,
    .configure_bounds = toplevel_configure_bounds,
    .wm_capabilities = toplevel_wm_capabilities,
};

static struct xdg_surface_listener surface_listener = {
    .configure = surface_configure,
};

int main() {
  n_ctx_t ctx = {
      .width = 200,
      .height = 200,
  };
  ctx.display = wl_display_connect(NULL);
  ctx.registry = wl_display_get_registry(ctx.display);

  wl_registry_add_listener(ctx.registry, &wl_registry_listener, &ctx);
  wl_display_roundtrip(ctx.display);

  ctx.surface = wl_compositor_create_surface(ctx.compositor);
  ctx.xdg_surface = xdg_wm_base_get_xdg_surface(ctx.wm_base, ctx.surface);
  xdg_surface_add_listener(ctx.xdg_surface, &surface_listener, &ctx);

  ctx.xdg_toplevel = xdg_surface_get_toplevel(ctx.xdg_surface);
  xdg_toplevel_add_listener(ctx.xdg_toplevel, &toplevel_listener, &ctx);

  xdg_toplevel_set_title(ctx.xdg_toplevel, "9oclock");

  ctx.buffer = wp_single_pixel_buffer_manager_v1_create_u32_rgba_buffer(
      ctx.buffer_manager, UINT32_MAX, 0, 0, UINT32_MAX);
  wl_surface_commit(ctx.surface);

  while (1) {
    wl_display_dispatch(ctx.display);
  }

  return 0;
}
