#include "linux/wayland.hpp"

#include "xdg-shell-client-protocol.h"

#include <wayland-client.h>

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <linux/input-event-codes.h>
#include <sys/mman.h>
#include <unistd.h>


struct Seat {
    Window *window;
    wl_seat *seat;
    wl_keyboard *keyboard;
    wl_pointer *pointer;
    Seat *next;
};

// Ups without a down are ignored.
static void
set_button(InputButton *button, bool down)
{
    if (down && !button->held) {
        button->pressed = true;
        button->held = true;
    } else if (!down && button->held) {
        button->released = true;
        button->held = false;
    }
}

static void
on_ping(void *, xdg_wm_base *shell, uint32_t serial)
{
    xdg_wm_base_pong(shell, serial);
}

static const xdg_wm_base_listener SHELL_LISTENER = { .ping = on_ping };

static void
on_surface_configure(void *data, xdg_surface *surface, uint32_t serial)
{
    xdg_surface_ack_configure(surface, serial);
    ((Window *)data)->configured = true;
}

static const xdg_surface_listener SURFACE_LISTENER = { .configure = on_surface_configure };

static void
on_toplevel_configure(void *, xdg_toplevel *, int32_t, int32_t, wl_array *)
{
}

static void
on_close(void *data, xdg_toplevel *)
{
    ((Window *)data)->input.quit = true;
}

static const xdg_toplevel_listener TOPLEVEL_LISTENER = {
    .configure = on_toplevel_configure,
    .close = on_close,
    .configure_bounds = nullptr,
    .wm_capabilities = nullptr,
};

static void
on_frame_done(void *data, wl_callback *callback, uint32_t)
{
    wl_callback_destroy(callback);
    ((Window *)data)->frame_callback = nullptr;
}

static const wl_callback_listener FRAME_LISTENER = { .done = on_frame_done };

static void
on_buffer_release(void *data, wl_buffer *)
{
    *(bool *)data = false;
}

static const wl_buffer_listener BUFFER_LISTENER = { .release = on_buffer_release };

static void
on_keymap(void *, wl_keyboard *, uint32_t, int32_t fd, uint32_t)
{
    // Evdev key codes don't need the layout's keymap.
    close(fd);
}

static void
on_enter(void *, wl_keyboard *, uint32_t, wl_surface *, wl_array *)
{
}

static void
on_leave(void *data, wl_keyboard *, uint32_t, wl_surface *)
{
    // Releases after losing focus never arrive.
    Input *input = &((Window *)data)->input;
    for (u32 i = 0; i < HH_KEY_COUNT; i++) set_button(&input->keys[i], false);
}

static void
on_key(void *data, wl_keyboard *, uint32_t, uint32_t, uint32_t code, uint32_t state)
{
    Key key;
    switch (code) {
        case KEY_W:        key = HH_KEY_W;        break;
        case KEY_S:        key = HH_KEY_S;        break;
        case KEY_A:        key = HH_KEY_A;        break;
        case KEY_D:        key = HH_KEY_D;        break;
        case KEY_UP:       key = HH_KEY_UP;       break;
        case KEY_DOWN:     key = HH_KEY_DOWN;     break;
        case KEY_LEFT:     key = HH_KEY_LEFT;     break;
        case KEY_RIGHT:    key = HH_KEY_RIGHT;    break;
        case KEY_Q:        key = HH_KEY_Q;        break;
        default: return;
    }
    set_button(&((Window *)data)->input.keys[key], state == WL_KEYBOARD_KEY_STATE_PRESSED);
}

static void
on_modifiers(void *, wl_keyboard *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t)
{
}

static const wl_keyboard_listener KEYBOARD_LISTENER = {
    .keymap = on_keymap,
    .enter = on_enter,
    .leave = on_leave,
    .key = on_key,
    .modifiers = on_modifiers,
    .repeat_info = nullptr,
};

static void
on_pointer_enter(void *data, wl_pointer *, uint32_t, wl_surface *, wl_fixed_t x, wl_fixed_t y)
{
    Window *window = (Window *)data;
    window->pointer_x = wl_fixed_to_double(x);
    window->pointer_y = wl_fixed_to_double(y);
}

static void
on_pointer_leave(void *, wl_pointer *, uint32_t, wl_surface *)
{
}

static void
on_pointer_motion(void *data, wl_pointer *, uint32_t, wl_fixed_t x, wl_fixed_t y)
{
    Window *window = (Window *)data;
    window->pointer_x = wl_fixed_to_double(x);
    window->pointer_y = wl_fixed_to_double(y);
}

static void
on_pointer_button(void *data, wl_pointer *, uint32_t, uint32_t, uint32_t button, uint32_t state)
{
    // Presses only arrive over the surface; the compositor sends the release even if the pointer has left.
    Key key;
    switch (button) {
        case BTN_LEFT:   key = HH_KEY_MOUSE_LEFT;   break;
        case BTN_RIGHT:  key = HH_KEY_MOUSE_RIGHT;  break;
        case BTN_MIDDLE: key = HH_KEY_MOUSE_MIDDLE; break;
        default: return;
    }
    set_button(&((Window *)data)->input.keys[key], state == WL_POINTER_BUTTON_STATE_PRESSED);
}

static void
on_pointer_axis(void *, wl_pointer *, uint32_t, uint32_t, wl_fixed_t)
{
}

static const wl_pointer_listener POINTER_LISTENER = {
    .enter = on_pointer_enter,
    .leave = on_pointer_leave,
    .motion = on_pointer_motion,
    .button = on_pointer_button,
    .axis = on_pointer_axis,
    .frame = nullptr,
    .axis_source = nullptr,
    .axis_stop = nullptr,
    .axis_discrete = nullptr,
    .axis_value120 = nullptr,
    .axis_relative_direction = nullptr,
    .warp = nullptr,
};

static void
on_seat_capabilities(void *data, wl_seat *seat, uint32_t capabilities)
{
    Seat *input = (Seat *)data;
    if ((capabilities & WL_SEAT_CAPABILITY_KEYBOARD) && input->keyboard == nullptr) {
        input->keyboard = wl_seat_get_keyboard(seat);
        wl_keyboard_add_listener(input->keyboard, &KEYBOARD_LISTENER, input->window);
    } else if (!(capabilities & WL_SEAT_CAPABILITY_KEYBOARD) && input->keyboard != nullptr) {
        wl_keyboard_destroy(input->keyboard);
        input->keyboard = nullptr;
    }
    if ((capabilities & WL_SEAT_CAPABILITY_POINTER) && input->pointer == nullptr) {
        input->pointer = wl_seat_get_pointer(seat);
        wl_pointer_add_listener(input->pointer, &POINTER_LISTENER, input->window);
    } else if (!(capabilities & WL_SEAT_CAPABILITY_POINTER) && input->pointer != nullptr) {
        wl_pointer_destroy(input->pointer);
        input->pointer = nullptr;
    }
}

static const wl_seat_listener SEAT_LISTENER = { .capabilities = on_seat_capabilities, .name = nullptr };

static void
on_global(void *data, wl_registry *registry, uint32_t name, const char *interface, uint32_t)
{
    Window *window = (Window *)data;
    if (std::strcmp(interface, "wl_compositor") == 0 && window->compositor == nullptr) {
        window->compositor = (wl_compositor *)wl_registry_bind(registry, name, &wl_compositor_interface, 1);
    } else if (std::strcmp(interface, "wl_shm") == 0 && window->shm == nullptr) {
        window->shm = (wl_shm *)wl_registry_bind(registry, name, &wl_shm_interface, 1);
    } else if (std::strcmp(interface, "xdg_wm_base") == 0 && window->shell == nullptr) {
        window->shell = (xdg_wm_base *)wl_registry_bind(registry, name, &xdg_wm_base_interface, 1);
        xdg_wm_base_add_listener(window->shell, &SHELL_LISTENER, window);
    } else if (std::strcmp(interface, "wl_seat") == 0) {
        Seat *input = (Seat *)std::calloc(1, sizeof(Seat));
        if (input == nullptr) {
            return;
        }
        input->window = window;
        input->seat = (wl_seat *)wl_registry_bind(registry, name, &wl_seat_interface, 1);
        input->next = window->seats;
        window->seats = input;
        wl_seat_add_listener(input->seat, &SEAT_LISTENER, input);
    }
}

static void
on_global_remove(void *, wl_registry *, uint32_t)
{
}

static const wl_registry_listener REGISTRY_LISTENER = { .global = on_global, .global_remove = on_global_remove };

void
Window::init(u32 width, u32 height)
{
    this->display = wl_display_connect(nullptr);
    this->registry = wl_display_get_registry(this->display);
    wl_registry_add_listener(this->registry, &REGISTRY_LISTENER, this);
    wl_display_roundtrip(this->display);

    this->surface = wl_compositor_create_surface(this->compositor);
    this->shell_surface = xdg_wm_base_get_xdg_surface(this->shell, this->surface);
    xdg_surface_add_listener(this->shell_surface, &SURFACE_LISTENER, this);
    this->toplevel = xdg_surface_get_toplevel(this->shell_surface);
    xdg_toplevel_add_listener(this->toplevel, &TOPLEVEL_LISTENER, this);
    xdg_toplevel_set_title(this->toplevel, "Handmade Hero");
    // The compositor configures the window in reply to the first commit; nothing can be drawn before that.
    wl_surface_commit(this->surface);
    while (!this->configured) {
        wl_display_dispatch(this->display);
    }

    this->backbuffer.width              = width;
    this->backbuffer.height             = height;
    this->backbuffer.pixel_stride_bytes = sizeof(u32);
    this->backbuffer.row_stride_bytes   = width * sizeof(u32);
    this->buffer_bytes = this->backbuffer.row_stride_bytes * height;
    u32 mapped_size = this->buffer_bytes * BUFFER_COUNT;
    // Each buffer occupies a separate region of the same SHM pool.
    int fd = memfd_create("handmade-hero-backbuffer", MFD_CLOEXEC);
    ftruncate(fd, mapped_size);
    this->mapped_pixels = (u32 *)mmap(nullptr, mapped_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    wl_shm_pool *pool = wl_shm_create_pool(this->shm, fd, (i32)mapped_size);
    for (u32 i = 0; i < BUFFER_COUNT; i++) {
        u32 offset = i * this->buffer_bytes;
        this->buffers[i] = wl_shm_pool_create_buffer(pool, (i32)offset, (i32)width, (i32)height,
                                                     (i32)this->backbuffer.row_stride_bytes, WL_SHM_FORMAT_XRGB8888);
        wl_buffer_add_listener(this->buffers[i], &BUFFER_LISTENER, &this->buffer_busy[i]);
    }
    wl_shm_pool_destroy(pool);
    close(fd);
}

static u32
drawable_index(const Window *window)
{
    if (window->frame_callback != nullptr) {
        return Window::BUFFER_COUNT;
    }
    for (u32 i = 0; i < Window::BUFFER_COUNT; i++) {
        if (!window->buffer_busy[i]) {
            return i;
        }
    }
    return Window::BUFFER_COUNT;
}

Backbuffer *
Window::get_draw_buffer(Input *out)
{
    timespec timeout = {};
    if (drawable_index(this) == BUFFER_COUNT) {
        // A hidden window may get no frame callbacks. Wake to refill the audio ring.
        timeout.tv_nsec = 32'000'000;
    }
    if (wl_display_dispatch_timeout(this->display, &timeout) < 0) {
        this->input.quit = true;
    }

    this->input.mouse_x = (i32)std::clamp(this->pointer_x, 0.0, (f64)(this->backbuffer.width - 1));
    this->input.mouse_y = (i32)std::clamp(this->pointer_y, 0.0, (f64)(this->backbuffer.height - 1));
    *out = this->input;
    this->draw_index = drawable_index(this);
    if (this->draw_index == BUFFER_COUNT) {
        return nullptr;
    }
    for (u32 i = 0; i < HH_KEY_COUNT; i++) {
        this->input.keys[i].pressed = false;
        this->input.keys[i].released = false;
    }
    this->backbuffer.pixels = this->mapped_pixels + this->draw_index * this->buffer_bytes / sizeof(u32);
    return &this->backbuffer;
}

void
Window::present()
{
    this->frame_callback = wl_surface_frame(this->surface);
    wl_callback_add_listener(this->frame_callback, &FRAME_LISTENER, this);
    wl_surface_attach(this->surface, this->buffers[this->draw_index], 0, 0);
    wl_surface_damage(this->surface, 0, 0, (i32)this->backbuffer.width, (i32)this->backbuffer.height);
    this->buffer_busy[this->draw_index] = true;
    wl_surface_commit(this->surface);
    wl_display_flush(this->display);
}

void
Window::shutdown()
{
    if (this->display == nullptr) {
        return;
    }
    if (this->frame_callback != nullptr) {
        wl_callback_destroy(this->frame_callback);
    }
    while (this->seats != nullptr) {
        Seat *input = this->seats;
        this->seats = input->next;
        if (input->keyboard != nullptr) {
            wl_keyboard_destroy(input->keyboard);
        }
        if (input->pointer != nullptr) {
            wl_pointer_destroy(input->pointer);
        }
        wl_seat_destroy(input->seat);
        std::free(input);
    }
    for (u32 i = 0; i < BUFFER_COUNT; i++) {
        wl_buffer_destroy(this->buffers[i]);
    }
    munmap(this->mapped_pixels, this->buffer_bytes * BUFFER_COUNT);
    xdg_toplevel_destroy(this->toplevel);
    xdg_surface_destroy(this->shell_surface);
    wl_surface_destroy(this->surface);
    xdg_wm_base_destroy(this->shell);
    wl_shm_destroy(this->shm);
    wl_compositor_destroy(this->compositor);
    wl_registry_destroy(this->registry);
    wl_display_disconnect(this->display);
    *this = {};
}
