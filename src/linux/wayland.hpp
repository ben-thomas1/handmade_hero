#pragma once

#include "handmade.hpp"

struct wl_display;
struct wl_registry;
struct wl_compositor;
struct wl_shm;
struct wl_surface;
struct wl_buffer;
struct wl_callback;
struct xdg_wm_base;
struct xdg_surface;
struct xdg_toplevel;
struct Seat;


struct Window {
    static constexpr u32 BUFFER_COUNT = 2;
    wl_display *display;
    wl_registry *registry;
    wl_compositor *compositor;
    wl_shm *shm;
    xdg_wm_base *shell;
    wl_surface *surface;
    xdg_surface *shell_surface;
    xdg_toplevel *toplevel;
    Seat *seats;
    wl_buffer *buffers[BUFFER_COUNT];
    bool buffer_busy[BUFFER_COUNT];
    u32 draw_index;
    Backbuffer backbuffer;
    u32 *mapped_pixels;
    u32 buffer_bytes;
    bool configured;
    wl_callback *frame_callback;
    Input input;
    // Surface coordinates of the pointer, as of its last motion over the window.
    f64 pointer_x;
    f64 pointer_y;

    void init(u32 width, u32 height);
    // Draw into the returned buffer and call present() before requesting the next frame.
    Backbuffer *get_draw_buffer(Input *out);
    void present();
    void shutdown();
};
