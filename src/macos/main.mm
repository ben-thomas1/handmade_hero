#include "handmade.hpp"

#include "macos/cocoa.hpp"
#include "macos/coreaudio.hpp"

#include <cstdio>
#include <cstdlib>
#include <sys/mman.h>


constexpr u32 WINDOW_WIDTH  = 1280;
constexpr u32 WINDOW_HEIGHT =  720;
constexpr u32 AUDIO_RATE    = 48'000;

constexpr size_t PBYTES = 2u << 20;
constexpr size_t TBYTES = 2u << 30;

static void allocate_memory(GameMemory *mem) {
    mem->transient  = mmap(nullptr, TBYTES, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
    if (mem->transient == MAP_FAILED) {
        perror("Failed to allocate transient memory");
        exit(1);
    }
    mem->persistent = mmap(nullptr, PBYTES, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
    if (mem->persistent == MAP_FAILED) {
        perror("Failed to allocate persistent memory");
        exit(1);
    }
    mem->tbytes = TBYTES;
    mem->pbytes = PBYTES;
}

i32
main()
{
    @autoreleasepool {
        Window window = {};
        window.init(WINDOW_WIDTH, WINDOW_HEIGHT);

        Audio audio = {};
        audio.init(AUDIO_RATE);

        SoundBuffer sound = {};
        i16 samples[2 * AUDIO_RATE];
        sound.samples = samples;
        sound.sample_rate = AUDIO_RATE;

        GameMemory mem;
        allocate_memory(&mem);
        State *state = game_init(mem);

        Input input = {};
        Actions actions = {};

        FrameTime previous = frame_time();
        while (!state->quit) {
            window.process_events(&input);
            parse_actions(&actions, &input);
            if (actions.quit) break;
            update(state, &actions);
            render(&window.backbuffer, state);
            window.present();
            print_frame_time(&previous);

            sound.frame_count = audio.frames_to_write();
            output_sound(&sound, state);
            audio.write(&sound);
        }
        audio.shutdown();
        window.shutdown();
    }
    return 0;
}
