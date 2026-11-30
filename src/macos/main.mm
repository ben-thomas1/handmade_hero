#include "handmade.hpp"

#include "macos/cocoa.hpp"
#include "macos/coreaudio.hpp"

#include <sys/mman.h>


constexpr u32 WINDOW_WIDTH  = 1280;
constexpr u32 WINDOW_HEIGHT =  720;
constexpr u32 AUDIO_RATE    = 48'000;

constexpr size_t PBYTES = 2u << 20;
constexpr size_t TBYTES = 2u << 30;

static void allocate_memory(GameMemory *mem) {
    mem->transient  = mmap(nullptr, TBYTES, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
    mem->persistent = mmap(nullptr, PBYTES, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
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

        while (!state->quit) {
            window.process_events(&input);
            parse_actions(&actions, &input);
            if (actions.quit) break;
            update(state, &actions);
            render(&window.backbuffer, state);
            window.present();

            sound.frame_count = audio.frames_to_write();
            output_sound(&sound, state);
            audio.write(&sound);
        }
        audio.shutdown();
        window.shutdown();
#ifndef NDEBUG
        munmap(mem.persistent, mem.pbytes);
        munmap(mem.transient,  mem.tbytes);
#endif
    }
    return 0;
}
