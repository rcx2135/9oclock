#include "single-pixel-buffer-v1.h"

#include "viewporter.h"
#include "wayland-client-core.h"
#include "wayland-client-protocol.h"
#include "xdg-decoration-unstable-v1.h"
#include "xdg-shell.h"
#include <fcntl.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include <wayland-client.h>

#include "eye.h"
#include "shm.h"
#include "white.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

const int EYE_OFFSET = 5;

const int WHITE_WIDTH = 72;
const int WHITE_HEIGHT = 120;

const int EYE_WIDTH = 41;
const int EYE_HEIGHT = 45;

typedef struct {

  struct wl_surface *white_surface;
  struct wl_subsurface *white_sub;
  struct wp_viewport *white_viewport;

  struct wl_surface *eye_surface;
  struct wl_subsurface *eye_sub;
  struct wp_viewport *eye_viewport;

  int white_width, white_height;
  int eye_width, eye_height;
} eye_t;

typedef struct {
  struct wl_display *display;
  struct wl_registry *registry;
  struct wl_compositor *compositor;
  struct wl_subcompositor *subcompositor;

  struct xdg_wm_base *wm_base;
  struct wl_shm *shm;
  struct zxdg_decoration_manager_v1 *decoration_manager;
  struct wp_single_pixel_buffer_manager_v1 *buffer_manager;
  struct wp_viewporter *viewporter;

  struct wl_surface *surface;
  struct xdg_surface *xdg_surface;
  struct xdg_toplevel *xdg_toplevel;
  struct wp_viewport *viewport;
  struct wl_buffer *buffer;
  struct zxdg_toplevel_decoration_v1 *decoration;

  struct wl_seat *seat;
  struct wl_pointer *pointer;

  struct wl_buffer *white_buffer;
  struct wl_buffer *eye_buffer;

  eye_t eyes[2];

  double pointer_x;
  double pointer_y;

  int width;
  int height;
  bool close_flag;
} n_ctx_t;

static void wm_base_ping(void *data, struct xdg_wm_base *xdg_wm_base,
                         uint32_t serial) {
  xdg_wm_base_pong(xdg_wm_base, serial);
}

static struct xdg_wm_base_listener wm_base_listener = {.ping = wm_base_ping};

static void pointer_motion_handler(void *data, struct wl_pointer *pointer,
                                   uint32_t time, wl_fixed_t x, wl_fixed_t y) {
  n_ctx_t *ctx = data;

  ctx->pointer_x = wl_fixed_to_double(x);
  ctx->pointer_y = wl_fixed_to_double(y);
}

static void pointer_enter_handler(void *data, struct wl_pointer *wl_pointer,
                                  uint32_t serial, struct wl_surface *surface,
                                  wl_fixed_t surface_x, wl_fixed_t surface_y) {}

static void pointer_leave_handler(void *data, struct wl_pointer *wl_pointer,
                                  uint32_t serial, struct wl_surface *surface) {
}

static void pointer_frame_handler(void *data, struct wl_pointer *wl_pointer) {}

static void pointer_button_handler(void *data, struct wl_pointer *wl_pointer,
                                   uint32_t serial, uint32_t time,
                                   uint32_t button, uint32_t state) {}

static void pointer_axis_handler(void *data, struct wl_pointer *wl_pointer,
                                 uint32_t time, uint32_t axis,
                                 wl_fixed_t value) {}

static void pointer_axis_source_handler(void *data,
                                        struct wl_pointer *wl_pointer,
                                        uint32_t axis_source) {}

static void pointer_axis_stop_handler(void *data, struct wl_pointer *wl_pointer,
                                      uint32_t time, uint32_t axis) {}

static void pointer_axis_discrete_handler(void *data,
                                          struct wl_pointer *wl_pointer,
                                          uint32_t axis, int32_t discrete) {}

static void pointer_axis_value120_handler(void *data,
                                          struct wl_pointer *wl_pointer,
                                          uint32_t axis, int32_t value120) {}

static void
pointer_axis_relative_direction_handler(void *data,
                                        struct wl_pointer *wl_pointer,
                                        uint32_t axis, uint32_t direction) {}

static struct wl_pointer_listener pointer_listener = {
    .motion = pointer_motion_handler,
    .leave = pointer_leave_handler,
    .enter = pointer_enter_handler,
    .frame = pointer_frame_handler,
    .button = pointer_button_handler,

    .axis = pointer_axis_handler,
    .axis_source = pointer_axis_source_handler,
    .axis_stop = pointer_axis_stop_handler,
    .axis_discrete = pointer_axis_discrete_handler,
    .axis_value120 = pointer_axis_value120_handler,
    .axis_relative_direction = pointer_axis_relative_direction_handler,

};

static void seat_capabilities_handler(void *data, struct wl_seat *wl_seat,
                                      uint32_t capabilities) {
  n_ctx_t *ctx = data;

  if (!ctx->pointer && capabilities & WL_SEAT_CAPABILITY_POINTER) {
    ctx->pointer = wl_seat_get_pointer(ctx->seat);
    wl_pointer_add_listener(ctx->pointer, &pointer_listener, ctx);
  }
}

void seat_name_handler(void *data, struct wl_seat *wl_seat, const char *name) {}

static struct wl_seat_listener seat_listener = {
    .capabilities = seat_capabilities_handler, .name = seat_name_handler};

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

  } else if (strcmp(interface, zxdg_decoration_manager_v1_interface.name) == 0)
    ctx->decoration_manager = wl_registry_bind(
        wl_registry, name, &zxdg_decoration_manager_v1_interface, version);

  else if (strcmp(interface, wp_viewporter_interface.name) == 0)
    ctx->viewporter =
        wl_registry_bind(wl_registry, name, &wp_viewporter_interface, version);

  else if (strcmp(interface, wl_shm_interface.name) == 0)
    ctx->shm = wl_registry_bind(wl_registry, name, &wl_shm_interface, version);

  else if (strcmp(interface,
                  wp_single_pixel_buffer_manager_v1_interface.name) == 0)
    ctx->buffer_manager =
        wl_registry_bind(wl_registry, name,
                         &wp_single_pixel_buffer_manager_v1_interface, version);

  else if (strcmp(interface, wl_subcompositor_interface.name) == 0)
    ctx->subcompositor = wl_registry_bind(wl_registry, name,
                                          &wl_subcompositor_interface, version);

  else if (strcmp(interface, wl_seat_interface.name) == 0) {
    ctx->seat =
        wl_registry_bind(wl_registry, name, &wl_seat_interface, version);
    wl_seat_add_listener(ctx->seat, &seat_listener, ctx);
  }
}

static struct wl_registry_listener wl_registry_listener = {
    .global = registry_global_handler};

static void toplevel_close(void *data, struct xdg_toplevel *xdg_toplevel) {
  n_ctx_t *ctx = data;
  ctx->close_flag = true;
}

static void toplevel_configure(void *data, struct xdg_toplevel *xdg_toplevel,
                               int32_t width, int32_t height,
                               struct wl_array *states) {
  n_ctx_t *ctx = data;
  if (width)
    ctx->width = width;
  if (height)
    ctx->height = height;

  xdg_surface_set_window_geometry(ctx->xdg_surface, 0, 0, ctx->width,
                                  ctx->height); // maybe only when resized.
}

static void toplevel_configure_bounds(void *data,
                                      struct xdg_toplevel *xdg_toplevel,
                                      int32_t width, int32_t height) {}

static void toplevel_wm_capabilities(void *data,
                                     struct xdg_toplevel *xdg_toplevel,
                                     struct wl_array *capabilities) {}

static struct xdg_toplevel_listener toplevel_listener = {
    .close = toplevel_close,
    .configure = toplevel_configure,
    .configure_bounds = toplevel_configure_bounds,
    .wm_capabilities = toplevel_wm_capabilities,
};

void eye_resize(eye_t *eye, int window_width, int window_height, int n) {

  eye->white_width = (window_width - EYE_OFFSET) / 2;

  eye->white_height = window_height;

  eye->eye_width = EYE_WIDTH * window_width / (WHITE_WIDTH * 2);
  eye->eye_height = EYE_HEIGHT * window_height / WHITE_HEIGHT;

  wp_viewport_set_destination(eye->white_viewport, eye->white_width,
                              eye->white_height);

  wp_viewport_set_destination(eye->eye_viewport, eye->eye_width,
                              eye->eye_height);

  wl_subsurface_set_position(eye->white_sub,
                             n * (eye->white_width + EYE_OFFSET), 0);

  wl_surface_commit(eye->eye_surface);
}

void eye_update(eye_t *eye, int window_width, int window_height,
                double pointer_x, double pointer_y) {

  float x = pointer_x - window_width / 2.0f;
  float y = pointer_y - window_height / 2.0f;

  float nx = x / ((eye->white_width - eye->eye_width) / 2.0f);
  float ny = y / ((eye->white_height - eye->eye_height) / 2.0f);

  float len = sqrtf(nx * nx + ny * ny);

  if (len > 1.0f) {
    x /= len;
    y /= len;
  }

  wl_subsurface_set_position(
      eye->eye_sub, (eye->white_width - eye->eye_width) / 2 + (int)x,
      (eye->white_height - eye->eye_height) / 2 + (int)y);

  wl_surface_commit(eye->white_surface);
}

eye_t eye_create(n_ctx_t *ctx, struct wl_buffer *white_buffer,
                 struct wl_buffer *eye_buffer, int n) {
  eye_t eye;

  eye.white_surface = wl_compositor_create_surface(ctx->compositor);
  eye.white_sub = wl_subcompositor_get_subsurface(
      ctx->subcompositor, eye.white_surface, ctx->surface);
  eye.white_viewport =
      wp_viewporter_get_viewport(ctx->viewporter, eye.white_surface);

  eye.eye_surface = wl_compositor_create_surface(ctx->compositor);
  eye.eye_sub = wl_subcompositor_get_subsurface(
      ctx->subcompositor, eye.eye_surface, eye.white_surface);
  eye.eye_viewport =
      wp_viewporter_get_viewport(ctx->viewporter, eye.eye_surface);

  wl_surface_attach(eye.white_surface, white_buffer, 0, 0);
  wl_surface_attach(eye.eye_surface, eye_buffer, 0, 0);

  wl_subsurface_set_position(eye.white_sub, n * (WHITE_WIDTH + EYE_OFFSET), 0);
  wl_subsurface_set_position(eye.eye_sub, 0, (WHITE_HEIGHT - EYE_HEIGHT) / 2);

  wp_viewport_set_destination(eye.white_viewport, WHITE_WIDTH, WHITE_HEIGHT);
  wp_viewport_set_destination(eye.eye_viewport, EYE_WIDTH, EYE_HEIGHT);

  struct wl_region *empty_region = wl_compositor_create_region(ctx->compositor);

  wl_surface_set_input_region(eye.white_surface, empty_region);
  wl_surface_set_input_region(eye.eye_surface, empty_region);

  wl_region_destroy(empty_region);

  wl_surface_damage(eye.white_surface, 0, 0, WHITE_WIDTH, WHITE_HEIGHT);
  wl_surface_commit(eye.white_surface);

  wl_surface_damage(eye.eye_surface, 0, 0, EYE_WIDTH, EYE_HEIGHT);
  wl_surface_commit(eye.eye_surface);

  return eye;
}

void eye_destroy(eye_t *eye) {
  wp_viewport_destroy(eye->eye_viewport);
  wl_subsurface_destroy(eye->eye_sub);
  wl_surface_destroy(eye->eye_surface);

  wp_viewport_destroy(eye->white_viewport);
  wl_subsurface_destroy(eye->white_sub);
  wl_surface_destroy(eye->white_surface);
}

static void surface_configure(void *data, struct xdg_surface *xdg_surface,
                              uint32_t serial) {
  printf("configure\n");
  n_ctx_t *ctx = data;
  xdg_surface_ack_configure(xdg_surface, serial);

  for (int i = 0; i < 2; i++) {
    eye_resize(&ctx->eyes[i], ctx->width, ctx->height, i);
  }
  wl_surface_attach(ctx->surface, ctx->buffer, 0, 0);
  // wl_surface_damage_buffer(ctx->surface, 0, 0, ctx->width, ctx->height);
  wl_surface_damage(ctx->surface, 0, 0, ctx->width, ctx->height);
  wp_viewport_set_destination(ctx->viewport, ctx->width, ctx->height);
  wl_surface_commit(ctx->surface);
}

static struct xdg_surface_listener surface_listener = {
    .configure = surface_configure,
};

struct wl_buffer *wl_buffer_from_image(struct wl_shm *shm,
                                       const unsigned char *data, int size) {
  int image_width, image_height, image_n;
  unsigned char *image_data = stbi_load_from_memory(
      data, size, &image_width, &image_height, &image_n, STBI_rgb_alpha);

  const int stride = image_width * 4;
  const int shm_pool_size = image_height * stride;
  int offset = 0;

  int fd = create_shm_file(shm_pool_size);
  uint8_t *pool_data =
      mmap(NULL, shm_pool_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);

  struct wl_shm_pool *pool = wl_shm_create_pool(shm, fd, shm_pool_size);

  struct wl_buffer *buffer = wl_shm_pool_create_buffer(
      pool, offset, image_width, image_height, stride, WL_SHM_FORMAT_ARGB8888);

  uint32_t *pixels = (uint32_t *)&pool_data[offset];
  for (size_t i = 0; i < (size_t)image_width * image_height; i++) {
    uint32_t r = image_data[i * 4 + 0];
    uint32_t g = image_data[i * 4 + 1];
    uint32_t b = image_data[i * 4 + 2];
    uint32_t a = image_data[i * 4 + 3];

    r = (r * a + 127) / 255;
    g = (g * a + 127) / 255;
    b = (b * a + 127) / 255;

    pixels[i] = (a << 24) | (r << 16) | (g << 8) | b;
  }

  stbi_image_free(image_data);
  wl_shm_pool_destroy(pool);
  munmap(pool_data, shm_pool_size);
  close(fd);

  return buffer;
}

bool n_init(n_ctx_t *ctx) {
  ctx->display = wl_display_connect(NULL);

  if (ctx->display == NULL) {
    return false;
  }

  ctx->registry = wl_display_get_registry(ctx->display);

  wl_registry_add_listener(ctx->registry, &wl_registry_listener, ctx);
  wl_display_roundtrip(ctx->display);

  ctx->surface = wl_compositor_create_surface(ctx->compositor);
  ctx->buffer = wp_single_pixel_buffer_manager_v1_create_u32_rgba_buffer(
      ctx->buffer_manager, 0, 0, 0, 0);
  ctx->viewport = wp_viewporter_get_viewport(ctx->viewporter, ctx->surface);

  ctx->xdg_surface = xdg_wm_base_get_xdg_surface(ctx->wm_base, ctx->surface);
  xdg_surface_add_listener(ctx->xdg_surface, &surface_listener, ctx);

  ctx->xdg_toplevel = xdg_surface_get_toplevel(ctx->xdg_surface);
  xdg_toplevel_add_listener(ctx->xdg_toplevel, &toplevel_listener, ctx);

  xdg_toplevel_set_title(ctx->xdg_toplevel, "9oclock");
  xdg_toplevel_set_app_id(ctx->xdg_toplevel, "9oclock");

  ctx->decoration = zxdg_decoration_manager_v1_get_toplevel_decoration(
      ctx->decoration_manager, ctx->xdg_toplevel);
  zxdg_toplevel_decoration_v1_set_mode(
      ctx->decoration, ZXDG_TOPLEVEL_DECORATION_V1_MODE_CLIENT_SIDE); // idk

  ctx->white_buffer =
      wl_buffer_from_image(ctx->shm, assets_white_png, assets_white_png_len);

  ctx->eye_buffer =
      wl_buffer_from_image(ctx->shm, assets_eye_png, assets_eye_png_len);

  for (int i = 0; i < 2; i++) {
    ctx->eyes[i] = eye_create(ctx, ctx->white_buffer, ctx->eye_buffer, i);
  }

  wl_surface_commit(ctx->surface);

  if (!ctx->compositor || !ctx->subcompositor || !ctx->wm_base || !ctx->shm ||
        !ctx->buffer_manager || !ctx->viewporter || !ctx->seat ||
        !ctx->decoration_manager) {
      return false;
    }

  return true;
}

void n_run(n_ctx_t *ctx) {
  while (!ctx->close_flag && wl_display_dispatch(ctx->display) != -1) {
    // maybe add a dirty flag for this?
    for (int i = 0; i < 2; i++) {
      eye_update(&ctx->eyes[i], ctx->width, ctx->height, ctx->pointer_x,
                 ctx->pointer_y);
    }
    wl_surface_commit(ctx->surface);
  }
}

void n_destroy(n_ctx_t *ctx) {
  for (int i = 0; i < 2; i++) {
    eye_destroy(&ctx->eyes[i]);
  }

  wl_buffer_destroy(ctx->white_buffer);
  wl_buffer_destroy(ctx->eye_buffer);

  zxdg_toplevel_decoration_v1_destroy(ctx->decoration);
  xdg_toplevel_destroy(ctx->xdg_toplevel);
  xdg_surface_destroy(ctx->xdg_surface);
  wp_viewport_destroy(ctx->viewport);
  wl_surface_destroy(ctx->surface);
  wl_buffer_destroy(ctx->buffer);

  if (ctx->pointer)
    wl_pointer_release(ctx->pointer);

  wl_seat_release(ctx->seat);
  zxdg_decoration_manager_v1_destroy(ctx->decoration_manager);
  wp_single_pixel_buffer_manager_v1_destroy(ctx->buffer_manager);
  wp_viewporter_destroy(ctx->viewporter);
  wl_subcompositor_destroy(ctx->subcompositor);
  xdg_wm_base_destroy(ctx->wm_base);
  wl_shm_release(ctx->shm);
  wl_compositor_destroy(ctx->compositor);
  wl_registry_destroy(ctx->registry);

  wl_display_disconnect(ctx->display);
}

int main() {
  n_ctx_t ctx = {
      .width = WHITE_WIDTH * 2 + EYE_OFFSET,
      .height = WHITE_HEIGHT,
  };

  if (!n_init(&ctx)) {
    return 1;
  }

  n_run(&ctx);
  n_destroy(&ctx);

  return 0;
}
