#include <SDL2/SDL.h>

// Hatch Required includes
#include PLATFORM_SETTINGS
#include <Hatch/Primitives.h>
#include <Hatch/Types.h>

// Hatch Runtime includes
#include <Hatch/GameLogic/GameLib.h>
#include <Hatch/ImageFormats/GIF.h>
#include <Hatch/IO/FileStream.h>

#include <Hatch/Audio.h>
#include <Hatch/Classes.h>
#include <Hatch/Clock.h>
#include <Hatch/Diagnostics.h>
#include <Hatch/Game.h>
#include <Hatch/GameLinker.h>
#include <Hatch/Graphics.h>
#include <Hatch/Input.h>
#include <Hatch/Math.h>
#include <Hatch/Memory.h>
#include <Hatch/Renderer.h>
#include <Hatch/Resources.h>
#include <Hatch/Scene.h>
#include <Hatch/Services.h>
#include <Hatch/Settings.h>
#include <Hatch/Threading.h>
#include <Hatch/Video.h>

namespace Renderer {
    extern SDL_Window* Window;
}
namespace Resources {
    const char* ResourceFolderPrefix = RESOURCE_PREFIX;

    bool PlatformInit() {
        return true;
    }
    void PlatformDispose() {

    }
}
namespace GameLinker {
    void Load() {
        LinkData linkData;
        linkData.HatchFuncs = &HatchFuncs;
        linkData.ServiceFuncs = &ServiceFuncs;
        linkData.CurrentEntityPtr = &Scene::CurrentEntity;
        linkData.GameStatePtr = &Game::State;

#ifdef USE_DYNAMIC_GAMELOGIC_LINK
        const char* fileNames[] = { "Binaries/Game.dll", "Game.dll" };
        for (size_t i = 0; i < sizeof(fileNames) / sizeof(fileNames[0]) && !GameLogicSharedObject; i++)
            GameLogicSharedObject = SDL_LoadObject(fileNames[i]);

        if (!GameLogicSharedObject) {
            Diagnostics::SetError("Could not find Game.dll! (%s)", SDL_GetError());
            return;
        }

        void (*linkGameLogic)(LinkData*) = (void (*)(LinkData*))SDL_LoadFunction(GameLogicSharedObject, "LinkGameLogic");
        if (linkGameLogic)
            linkGameLogic(&linkData);
        else
            Diagnostics::SetError("Could not find \"%s\" in Game.dll! (%s)", "LinkGameLogic", SDL_GetError());
#else
        GameLib::LinkGameLogic(&linkData);
#endif
    }
}
namespace Input {
    SDL_GameController* Controllers[8] = { NULL };
    SDL_Haptic*         ControllerHaptics[8] = { NULL };

    // TODO: Make this a less naive, runtime-reconnectable implementation
    bool Init() {
        for (int i = 0; i < SDL_NumJoysticks() && i < 8; i++) {
            if (!SDL_IsGameController(i))
                continue;

            Controllers[i] = SDL_GameControllerOpen(i);

            if (!Controllers[i])
                Diagnostics::SetError("Input::Controllers[%d] failed: %s", i, SDL_GetError());

            if (Controllers[i])
                ControllerHaptics[i] = SDL_HapticOpenFromJoystick(SDL_GameControllerGetJoystick(Controllers[i]));

            if (ControllerHaptics[i] && SDL_HapticRumbleInit(ControllerHaptics[i])) {
                SDL_HapticClose(ControllerHaptics[i]);
                ControllerHaptics[i] = NULL;
            }
        }
        return true;
    }
    void Dispose() {
        for (int i = 0; i < 8; i++) {
            SDL_GameController* controller = Controllers[i];
            if (!controller) continue;

            if (ControllerHaptics[i])
                SDL_HapticClose(ControllerHaptics[i]);
            ControllerHaptics[i] = NULL;

            SDL_GameControllerClose(controller);
            Controllers[i] = NULL;
        }
    }
    void Poll() {
        enum INPUT_FLAGS {
            INPUT_UP = 0x1,
            INPUT_DOWN = 0x2,
            INPUT_LEFT = 0x4,
            INPUT_RIGHT = 0x8,
            INPUT_A = 0x10,
            INPUT_B = 0x20,
            INPUT_C = 0x40,
            INPUT_X = 0x80,
            INPUT_Y = 0x100,
            INPUT_Z = 0x200,
            INPUT_START = 0x400,
            INPUT_SELECT = 0x800,
        };
        InputState* inputOutputs[] = {
            &PadInputs[0].Up,
            &PadInputs[0].Down,
            &PadInputs[0].Left,
            &PadInputs[0].Right,
            &PadInputs[0].A,
            &PadInputs[0].B,
            &PadInputs[0].C,
            &PadInputs[0].X,
            &PadInputs[0].Y,
            &PadInputs[0].Z,
            &PadInputs[0].Start,
            &PadInputs[0].Select,
        };
        Uint32 inputBitfield = 0;

        // Controller controls
        SDL_GameController* controller = Controllers[0];
        if (controller && SDL_GameControllerGetAttached(controller)) {
            struct inputButtonPair {
                Uint32 bitflag;
                SDL_GameControllerButton button;
            }
            inputButtonPairs[] = {
                { INPUT_UP, SDL_CONTROLLER_BUTTON_DPAD_UP },
                { INPUT_DOWN, SDL_CONTROLLER_BUTTON_DPAD_DOWN },
                { INPUT_LEFT, SDL_CONTROLLER_BUTTON_DPAD_LEFT },
                { INPUT_RIGHT, SDL_CONTROLLER_BUTTON_DPAD_RIGHT },
                { INPUT_A, SDL_CONTROLLER_BUTTON_A },
                { INPUT_B, SDL_CONTROLLER_BUTTON_B },
                { INPUT_C, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER },
                { INPUT_X, SDL_CONTROLLER_BUTTON_X },
                { INPUT_Y, SDL_CONTROLLER_BUTTON_Y },
                { INPUT_Z, SDL_CONTROLLER_BUTTON_LEFTSHOULDER },
                { INPUT_START, SDL_CONTROLLER_BUTTON_START },
                { INPUT_SELECT, SDL_CONTROLLER_BUTTON_BACK },
            };
            for (size_t i = 0; i < sizeof(inputButtonPairs) / sizeof(inputButtonPairs[0]); i++) {
                if (SDL_GameControllerGetButton(controller, inputButtonPairs[i].button))
                    inputBitfield |= inputButtonPairs[i].bitflag;
            }

            const Sint16 deadzone = 0x4000;
            Sint16 axisX = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTX);
            Sint16 axisY = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTY);
            if (axisX < -deadzone) inputBitfield |= INPUT_LEFT;
            if (axisX >  deadzone) inputBitfield |= INPUT_RIGHT;
            if (axisY < -deadzone) inputBitfield |= INPUT_UP;
            if (axisY >  deadzone) inputBitfield |= INPUT_DOWN;
        }

        // Keyboard controls
        const Uint8* state = SDL_GetKeyboardState(NULL);
        struct inputKeyPair {
            Uint32 bitflag;
            SDL_Scancode scancode;
        }
        inputKeyPairs[] = {
            { INPUT_UP, SDL_SCANCODE_UP },
            { INPUT_DOWN, SDL_SCANCODE_DOWN },
            { INPUT_LEFT, SDL_SCANCODE_LEFT },
            { INPUT_RIGHT, SDL_SCANCODE_RIGHT },
            { INPUT_A, SDL_SCANCODE_Z },
            { INPUT_B, SDL_SCANCODE_X },
            { INPUT_C, SDL_SCANCODE_C },
            { INPUT_X, SDL_SCANCODE_A },
            { INPUT_Y, SDL_SCANCODE_S },
            { INPUT_Z, SDL_SCANCODE_D },
            { INPUT_START, SDL_SCANCODE_RETURN },
            { INPUT_SELECT, SDL_SCANCODE_TAB },
        };
        for (size_t i = 0; i < sizeof(inputKeyPairs) / sizeof(inputKeyPairs[0]); i++) {
            if (state[inputKeyPairs[i].scancode])
                inputBitfield |= inputKeyPairs[i].bitflag;
        }

        // Finalize inputs
        for (size_t i = 0; i < sizeof(inputOutputs) / sizeof(inputOutputs[0]); i++) {
            int down = (inputBitfield >> i) & 1;
            inputOutputs[i]->Pressed  = down && !inputOutputs[i]->Down;
            inputOutputs[i]->Released = !down && inputOutputs[i]->Down;
            inputOutputs[i]->Down     = down;
        }
    }
}
namespace Game {
    void SetWindowTitle(CString title) {
        if (Renderer::Window) {
            SDL_SetWindowTitle(Renderer::Window, title);
        }
    }
}
namespace Clock {
    struct PlatformCounter {
        Uint64 reference;
        Uint64 elapsed;
    };

    void CounterStart(Counter* counter) {
        ((PlatformCounter*)counter)->reference = SDL_GetPerformanceCounter();
    }
    void CounterFinish(Counter* counter) {
        ((PlatformCounter*)counter)->elapsed = SDL_GetPerformanceCounter() - ((PlatformCounter*)counter)->reference;
    }
    double CounterGetElapsed(Counter* counter) {
        return ((PlatformCounter*)counter)->elapsed * 1000.0 / SDL_GetPerformanceFrequency();
    }

    void Delay(double millis) {
        SDL_Delay((Uint32)millis);
    }
}
namespace Threading {
    Thread* CreateThread(ThreadFunction function, void* opaque) {
        return (Thread*)SDL_CreateThread(function, "SDL_Thread", opaque);
    }
    void    DetachThread(Thread* thread) {
        SDL_DetachThread((SDL_Thread*)thread);
    }
    int     WaitThread(Thread* thread) {
        int value = 0;
        SDL_WaitThread((SDL_Thread*)thread, &value);
        return value;
    }
}

bool Init() {
    if (!Memory::Init())
        return false;

    Settings::Init();
    if (!Resources::Init())
        return false;

    Services::Init();

    if (!Game::Init())
        return false;

    Graphics::Init();

    // Game Window
    if (!Renderer::Init())
        return false;

    if (!Input::Init())
        return false;

    if (!Audio::Init())
        return false;

    return true;
}
void Dispose() {
    Audio::Dispose();
    Input::Dispose();
    Services::Dispose();
    Renderer::Dispose();

    if (GameLinker::GameLogicSharedObject)
        SDL_UnloadObject(GameLinker::GameLogicSharedObject);
    GameLinker::GameLogicSharedObject = NULL;

    Resources::Dispose();
    Settings::Dispose();
    Memory::Dispose();
}
bool ReloadGame() {
    Dispose();
    return Init();
}

int main(int argc, char** args) {
    Game::Running = Init();

    // Main loop
    SDL_Event e;
    while (Game::Running) {
        // Poll events
        while (SDL_PollEvent(&e)) {
            switch (e.type) {
                case SDL_QUIT:
                    Game::Running = false;
                    break;
                case SDL_KEYDOWN:
                    switch (e.key.keysym.sym) {
                        // Reload game
                        case SDLK_F5:
                            if (!ReloadGame())
                                return 0;

                            break;
                        // Restart scene
                        case SDLK_F6:
                            Game::State.EngineState = ENGINESTATE_SCENELOAD;
                            Game::UpdateWindowTitle();
                            break;
                        // Toggle frame step
                        case SDLK_F9:
                            switch (Game::State.EngineState) {
                                case ENGINESTATE_FULLUPDATE_STEP:
                                    Game::State.EngineState = ENGINESTATE_FULLUPDATE; break;
                                case ENGINESTATE_UNPAUSED_STEP:
                                    Game::State.EngineState = ENGINESTATE_UNPAUSED; break;
                                case ENGINESTATE_PAUSED_STEP:
                                    Game::State.EngineState = ENGINESTATE_PAUSED; break;
                                case ENGINESTATE_FULLUPDATE:
                                    Game::State.EngineState = ENGINESTATE_FULLUPDATE_STEP; break;
                                case ENGINESTATE_UNPAUSED:
                                    Game::State.EngineState = ENGINESTATE_UNPAUSED_STEP; break;
                                case ENGINESTATE_PAUSED:
                                    Game::State.EngineState = ENGINESTATE_PAUSED_STEP; break;
                            }
                            Game::UpdateWindowTitle();
                            break;
                        // Step frame
                        case SDLK_F10:
                            switch (Game::State.EngineState) {
                                case ENGINESTATE_FULLUPDATE:
                                    Game::State.EngineState = ENGINESTATE_FULLUPDATE_STEP; break;
                                case ENGINESTATE_UNPAUSED:
                                    Game::State.EngineState = ENGINESTATE_UNPAUSED_STEP; break;
                                case ENGINESTATE_PAUSED:
                                    Game::State.EngineState = ENGINESTATE_PAUSED_STEP; break;
                            }
                            Game::StepForward = true;
                            Game::UpdateWindowTitle();
                            break;
                        // Record GIF
                        case SDLK_F12:
                            Game::GifManualRecordOn = true;
                            Game::UpdateWindowTitle();
                            break;
                        // Quit game (dev)
                        case SDLK_ESCAPE:
                            Game::Running = false;
                            break;
                    }
                    break;
            }
        }

        // Clear renderer
        Renderer::Clear();

        // Run game
        Game::Run();

        Renderer::TransferFrameBuffers();
        Renderer::Present();
    }

    Dispose();
    return 0;
}
