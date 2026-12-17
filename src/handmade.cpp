#include "handmade.hpp"

#include <cmath>
#include <numbers>
#include <cstring>
#include <cinttypes>
#include <cstdio>
#include <ctime>


FrameTime frame_time() {
    timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    u64 ns = (u64)now.tv_sec * 1'000'000'000 + (u64)now.tv_nsec;
    // RDTSC on x86 and CNTVCT_EL0 on ARM64. Both count through waits.
    return {ns, __builtin_readcyclecounter()};
}

void print_frame_time(FrameTime *previous) {
    FrameTime now = frame_time();
    f64 ms        = (f64)(now.ns - previous->ns) / 1'000'000.0;
    u64 ticks     = now.ticks - previous->ticks;
    *previous     = now;

    std::printf("%.3f ms/frame | %.1f FPS | %" PRIu64 " ticks/frame\n", ms, 1000.0 / ms, ticks);
}


State *game_init(GameMemory mem) {
    State *state = (State *)mem.persistent;
    state->tone_hz = AUDIO_TONE_HZ;
    return state;
}

void
parse_actions(Actions *actions, Input *input)
{
    std::memset(actions, 0, sizeof(Actions));
    if (input->keys[HH_KEY_W].held || input->keys[HH_KEY_UP].held)    actions->move_up = true;
    if (input->keys[HH_KEY_S].held || input->keys[HH_KEY_DOWN].held)  actions->move_down = true;
    if (input->keys[HH_KEY_A].held || input->keys[HH_KEY_LEFT].held)  actions->move_left = true;
    if (input->keys[HH_KEY_D].held || input->keys[HH_KEY_RIGHT].held) actions->move_right = true;
    if (input->keys[HH_KEY_Q].held || input->quit)                    actions->quit = true;
    if (input->keys[HH_KEY_MOUSE_LEFT].pressed)                       actions->toggle_red_render = true;
    if (input->keys[HH_KEY_MOUSE_MIDDLE].pressed)                     actions->toggle_green_render = true;
    if (input->keys[HH_KEY_MOUSE_RIGHT].pressed)                      actions->toggle_blue_render = true;
}


void
update(State *state, Actions *actions)
{
    if (actions->quit) state->quit = true;

    i32 dx = (i32)actions->move_left - (i32)actions->move_right;
    i32 dy = (i32)actions->move_up - (i32)actions->move_down;

    if (actions->toggle_red_render)   state->hide_red   = !state->hide_red;
    if (actions->toggle_green_render) state->hide_green = !state->hide_green;
    if (actions->toggle_blue_render)  state->hide_blue  = !state->hide_blue;

    state->x_offset += (u32)(4 * dx);
    state->y_offset += (u32)(4 * dy);
    state->tone_hz = 256.0f + 128.0f * (f32)dy;
}

void
render(Backbuffer *buf, State *state)
{
    u32 *row = buf->pixels;
    for (u32 y = 0; y < buf->height; y++) {
        u32 *pixel = row;
        for (u32 x = 0; x < buf->width; x++) {
            u8 red   = !state->hide_red   ? (u8)(x + y + state->x_offset + state->y_offset) : 0;
            u8 green = !state->hide_green ? (u8)(y + state->y_offset) : 0;
            u8 blue  = !state->hide_blue  ? (u8)(x + state->x_offset) : 0;
            u8 alpha = 0;
            *pixel++ = ((u32)alpha << 24) | ((u32)red << 16) | ((u32)green << 8) | blue;
        }
        row += buf->row_stride_bytes / buf->pixel_stride_bytes;
    }
}

void
output_sound(SoundBuffer *sound, State *state)
{
    f32 tau  = 2.0f * std::numbers::pi_v<f32>;
    f32 step = tau * state->tone_hz / (f32)sound->sample_rate;
    i16 *out = sound->samples;
    for (u32 i = 0; i < sound->frame_count; i++) {
        i16 value = (i16)(3000.0f * std::sin(state->sine_phase));
        *out++ = value;
        *out++ = value;
        state->sine_phase += step;
        if (state->sine_phase >= tau) state->sine_phase -= tau;
    }
}
