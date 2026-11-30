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
    wl_display *display;
    wl_registry *registry;
    wl_compositor *compositor;
    wl_shm *shm;
    xdg_wm_base *shell;
    wl_surface *surface;
    xdg_surface *shell_surface;
    xdg_toplevel *toplevel;
    Seat *seats;
    wl_buffer *buffer;
    u32 mapped_size;
    bool configured;
    wl_callback *frame_callback;
    Backbuffer backbuffer;
    Input input;
    // Surface coordinates of the pointer, as of its last motion over the window.
    f64 pointer_x;
    f64 pointer_y;

    void init(u32 width, u32 height);
    void process_events(Input *out);
    void present();
    void shutdown();
};
