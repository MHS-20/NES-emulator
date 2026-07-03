#include "Bus.hpp"
#include <SDL2/SDL.h>
#include <iostream>
#include <vector>

static Bus nes;
static std::shared_ptr<Cartridge> cart;

static SDL_Window* window = nullptr;
static SDL_Renderer* renderer = nullptr;
static SDL_Texture* texture = nullptr;
static SDL_AudioDeviceID audioDevice = 0;

void audioCallback(void* userdata, Uint8* stream, int len)
{
    float* buffer = (float*)stream;
    int samples = len / sizeof(float);

    for (int i = 0; i < samples; i++)
    {
        while (!nes.clock()) {}
        buffer[i] = static_cast<float>(nes.dAudioSample);
    }
}

int main(int argc, char* argv[])
{
    if (argc < 2)
    {
        std::cerr << "Usage: " << argv[0] << " <rom_file>" << std::endl;
        return 1;
    }

    cart = std::make_shared<Cartridge>(argv[1]);
    if (!cart->ImageValid())
    {
        std::cerr << "Failed to load ROM: " << argv[1] << std::endl;
        return 1;
    }

    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO);

    window = SDL_CreateWindow("NES Emulator",
                              SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                              512, 480, SDL_WINDOW_SHOWN);
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    texture = SDL_CreateTexture(renderer,
                                SDL_PIXELFORMAT_ARGB8888,
                                SDL_TEXTUREACCESS_STREAMING,
                                256, 240);

    nes.insertCartridge(cart);
    nes.reset();

    nes.SetSampleFrequency(44100);

    SDL_AudioSpec want, have;
    SDL_zero(want);
    want.freq = 44100;
    want.format = AUDIO_F32;
    want.channels = 1;
    want.samples = 512;
    want.callback = audioCallback;

    audioDevice = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
    SDL_PauseAudioDevice(audioDevice, 0);

    bool running = true;
    SDL_Event event;

    while (running)
    {
        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_QUIT)
            {
                running = false;
            }
            if (event.type == SDL_KEYDOWN)
            {
                switch (event.key.keysym.sym)
                {
                case SDLK_ESCAPE: running = false; break;
                case SDLK_r: nes.reset(); break;
                default: break;
                }
            }
        }

        const Uint8* keystate = SDL_GetKeyboardState(nullptr);
        nes.controller[0] = 0x00;
        nes.controller[0] |= keystate[SDL_SCANCODE_X] ? 0x80 : 0x00;
        nes.controller[0] |= keystate[SDL_SCANCODE_Z] ? 0x40 : 0x00;
        nes.controller[0] |= keystate[SDL_SCANCODE_A] ? 0x20 : 0x00;
        nes.controller[0] |= keystate[SDL_SCANCODE_S] ? 0x10 : 0x00;
        nes.controller[0] |= keystate[SDL_SCANCODE_UP] ? 0x08 : 0x00;
        nes.controller[0] |= keystate[SDL_SCANCODE_DOWN] ? 0x04 : 0x00;
        nes.controller[0] |= keystate[SDL_SCANCODE_LEFT] ? 0x02 : 0x00;
        nes.controller[0] |= keystate[SDL_SCANCODE_RIGHT] ? 0x01 : 0x00;

        if (nes.ppu.frame_complete)
        {
            nes.ppu.frame_complete = false;

            std::vector<uint32_t>& screen = nes.ppu.GetScreen();
            SDL_UpdateTexture(texture, nullptr, screen.data(), 256 * sizeof(uint32_t));
            SDL_RenderClear(renderer);
            SDL_RenderCopy(renderer, texture, nullptr, nullptr);
            SDL_RenderPresent(renderer);
        }
    }

    SDL_PauseAudioDevice(audioDevice, 1);
    SDL_CloseAudioDevice(audioDevice);
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
