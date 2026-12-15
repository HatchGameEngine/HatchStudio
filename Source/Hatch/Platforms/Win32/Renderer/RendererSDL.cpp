#include <SDL2/SDL.h>

// Hatch Required includes
#include PLATFORM_SETTINGS
#include <Hatch/Primitives.h>
#include <Hatch/Types.h>

// Hatch Runtime includes
#include <Hatch/Diagnostics.h>
#include <Hatch/Game.h>
#include <Hatch/Graphics.h>
#include <Hatch/Renderer.h>

#define MOVIE_VIEWPORT (MAX_VIEWPORTS - 1)

namespace Renderer {
    SDL_Window* Window = NULL;
    Uint32 WindowPixelFormat;

    SDL_Renderer* Renderer = NULL;

    SDL_Texture* VideoTexture = NULL;
    SDL_Texture* ViewTextures[MAX_VIEWPORTS] = { NULL };

    int ConversionBPP;
    Uint32 ConversionRMask, ConversionGMask, ConversionBMask, ConversionAMask;

    bool Init() {
        Window = NULL;
        Renderer = NULL;
        VideoTexture = NULL;

        if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER | SDL_INIT_HAPTIC) < 0) {
            Diagnostics::SetError("SDL_Init failed with error: %s", SDL_GetError());
            return false;
        }

        Window = SDL_CreateWindow(NULL, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, FRAMEBUFFER_WIDTH * 2, FRAMEBUFFER_HEIGHT * 2, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
        if (!Window) {
            Diagnostics::SetError("SDL_CreateWindow failed with error: %s", SDL_GetError());
            return false;
        }

        Game::UpdateWindowTitle();

        WindowPixelFormat = SDL_GetWindowPixelFormat(Window);
        if (!SDL_PixelFormatEnumToMasks(WindowPixelFormat, &ConversionBPP, &ConversionRMask, &ConversionGMask, &ConversionBMask, &ConversionAMask)) {
            Diagnostics::SetError("SDL_PixelFormatEnumToMasks failed with error: %s", SDL_GetError());
            return false;
        }

        Renderer = SDL_CreateRenderer(Window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
        if (!Renderer) {
            Diagnostics::SetError("SDL_CreateRenderer failed with error: %s", SDL_GetError());
            return false;
        }

        Graphics::ViewOutputs[MOVIE_VIEWPORT].IsMovie = true;

        ViewOutput* viewOutput = &Graphics::ViewOutputs[0];
        for (size_t i = 0; i < MAX_VIEWPORTS; i++) {
            if (viewOutput->IsMovie) {
                SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "linear");

                ViewTextures[i] = SDL_CreateTexture(Renderer, SDL_PIXELFORMAT_YV12, SDL_TEXTUREACCESS_STREAMING, 1024, 1024);
                if (!ViewTextures[i]) {
                    Diagnostics::SetError("SDL_CreateTexture failed with error: %s", SDL_GetError());
                    return false;
                }
            }
            else {
                SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest");

                ViewTextures[i] = SDL_CreateTexture(Renderer, WindowPixelFormat, SDL_TEXTUREACCESS_STREAMING, FRAMEBUFFER_WIDTH, FRAMEBUFFER_HEIGHT);
                if (!ViewTextures[i]) {
                    Diagnostics::SetError("SDL_CreateTexture failed with error: %s", SDL_GetError());
                    return false;
                }
            }
            viewOutput++;
        }

        SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "linear");

        VideoTexture = SDL_CreateTexture(Renderer, SDL_PIXELFORMAT_YV12, SDL_TEXTUREACCESS_STREAMING, 1024, 1024);
        if (!VideoTexture) {
            Diagnostics::SetError("SDL_CreateTexture failed with error: %s", SDL_GetError());
            return false;
        }

        SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest");

        SDL_GetRendererOutputSize(Renderer, &RendererW, &RendererH);
        return true;
    }
    void Clear() {
        SDL_SetRenderDrawColor(Renderer, 0, 0, 0, 0xFF);
        SDL_RenderClear(Renderer);

        UpdateViewOutputs();
    }
    void TransferFrameBuffers() {
        int tw, th;
        SDL_Rect src;
        SDL_Rect dst;
        int frameBufferTexturePitch;
        Uint32* frameBufferTexturePixels;

        SDL_GetRendererOutputSize(Renderer, &RendererW, &RendererH);

        if (Game::State.EngineState == ENGINESTATE_VIDEO) {
            src = { 0, 0, 1024, 512 };
            dst = { 0, 0, RendererW, RendererH };
            SDL_SetRenderDrawColor(Renderer, 0, 0, 0, 0xFF);
            SDL_RenderFillRect(Renderer, NULL);

            SDL_RenderCopy(Renderer, VideoTexture, &src, NULL);
            return;
        }

        size_t o = 0;
        ViewOutput* viewOutput = &Graphics::ViewOutputs[0];
        if (viewOutput->Active) {
            View* view = &Graphics::Views[viewOutput->ViewIndex];

            // Transfer graphics framebuffers to non-movie textures
            if (!viewOutput->IsMovie) {
                // Update texture if it's a different size
                if (!SDL_QueryTexture(ViewTextures[o], NULL, NULL, &tw, &th)) {
                    if (tw != view->Width || th != view->Height) {
                        // Re-create texture
                        SDL_DestroyTexture(ViewTextures[o]);

                        ViewTextures[o] = SDL_CreateTexture(Renderer, WindowPixelFormat, SDL_TEXTUREACCESS_STREAMING, view->Width, view->Height);
                        if (!ViewTextures[o]) {
                            Diagnostics::SetError("SDL_CreateTexture failed with error: %s", SDL_GetError());
                            return;
                        }
                    }
                }

                // Update texture pixels
                if (!SDL_LockTexture(ViewTextures[o], NULL, (void**)&frameBufferTexturePixels, &frameBufferTexturePitch)) {
                    Uint8 colorBuffer[4];
                    int rowP = 0, rowC = 0;
                    for (int row = view->Height; row; row--) {
                        Uint32* cRow = &frameBufferTexturePixels[rowC];
                        Pixel* pRow = &view->Pixels[rowP];

                        for (int x = view->Width; x; x--) {
                            *cRow = ConversionAMask;

                            colorBuffer[0] = colorBuffer[1] = colorBuffer[2] = colorBuffer[3] = (pRow->R << 3);
                            *cRow |= (*(Uint32*)colorBuffer) & ConversionRMask;
                            colorBuffer[0] = colorBuffer[1] = colorBuffer[2] = colorBuffer[3] = (pRow->G << 3);
                            *cRow |= (*(Uint32*)colorBuffer) & ConversionGMask;
                            colorBuffer[0] = colorBuffer[1] = colorBuffer[2] = colorBuffer[3] = (pRow->B << 3);
                            *cRow |= (*(Uint32*)colorBuffer) & ConversionBMask;

                            cRow++;
                            pRow++;
                        }

                        rowP += view->Pitch;
                        rowC += frameBufferTexturePitch / sizeof(Uint32);
                    }
                    SDL_UnlockTexture(ViewTextures[o]);
                }
            }

            // Render to screen
            src = { 0, 0, view->Width, view->Height };
            dst = { viewOutput->X, viewOutput->Y, viewOutput->Width, viewOutput->Height };
            SDL_RenderCopy(Renderer, ViewTextures[o], &src, &dst);
        }
    }
    void Present() {
        SDL_RenderPresent(Renderer);
    }
    void Dispose() {
        for (size_t i = 0; i < MAX_VIEWPORTS; i++) {
            if (ViewTextures[i])
                SDL_DestroyTexture(ViewTextures[i]);
            ViewTextures[i] = NULL;
        }
        if (VideoTexture)
            SDL_DestroyTexture(VideoTexture);
        VideoTexture = NULL;

        SDL_DestroyRenderer(Renderer);
        SDL_DestroyWindow(Window);
        Renderer = NULL;
        Window = NULL;
        SDL_Quit();
    }

    void UpdateTexture420(int width, int height, Uint8* pixelY, Uint8* pixelU, Uint8* pixelV, int strideY, int strideU, int strideV) {
        SDL_Rect src = { 0, 0, width, height };
        SDL_UpdateYUVTexture(VideoTexture, &src, pixelY, strideY, pixelU, strideU, pixelV, strideV);
    }
    void UpdateTexture422(int width, int height, Uint8* pixelY, Uint8* pixelU, Uint8* pixelV, int strideY, int strideU, int strideV) {
        SDL_Rect src = { 0, 0, width, height };
        SDL_UpdateYUVTexture(VideoTexture, &src, pixelY, strideY, pixelU, strideU, pixelV, strideV);
    }
    void UpdateTexture444(int width, int height, Uint8* pixelY, Uint8* pixelU, Uint8* pixelV, int strideY, int strideU, int strideV) {
        SDL_Rect src = { 0, 0, width, height };
        SDL_UpdateYUVTexture(VideoTexture, &src, pixelY, strideY, pixelU, strideU, pixelV, strideV);
    }
}
