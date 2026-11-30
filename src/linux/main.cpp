#include "handmade.hpp"

#include "linux/wayland.hpp"
#include "linux/pipewire.hpp"


constexpr u32 WINDOW_WIDTH  = 1280;
constexpr u32 WINDOW_HEIGHT =  720;
constexpr u32 AUDIO_RATE = 48'000;
constexpr u32 AUDIO_TONE_HZ = 440;


i32
main()
{
    Window window = {};
    window.init(WINDOW_WIDTH, WINDOW_HEIGHT);
    Backbuffer *buffer;

    Audio audio = {};
    audio.init(AUDIO_RATE);

    SoundBuffer sound = {};
    i16 samples[2 * AUDIO_RATE];
    sound.samples = samples;
    sound.sample_rate = AUDIO_RATE;

    State state = {};
    state.tone_hz = AUDIO_TONE_HZ;

    Input input = {};
    Actions actions = {};

    while (!state.quit) {
        buffer = window.get_draw_buffer(&input);
        parse_actions(&actions, &input);
        if (actions.quit) break;
        if (buffer != nullptr) {
            update(&state, &actions);
            render(buffer, &state);
            window.present();
        }

        sound.frame_count = audio.frames_to_write();
        output_sound(&sound, &state);
        audio.write(&sound);
    }
    audio.shutdown();
    #ifndef NDEBUG
    window.shutdown();
    #endif
    return 0;
}
