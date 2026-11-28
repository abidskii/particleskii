#include <SDL3/SDL.h>
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_log.h>
#include <SDL3/SDL_oldnames.h>
#include <SDL3/SDL_video.h>
#include <cstdlib>
#include <stdexcept>
#include <vector>

class SDL_Exception final : public std::runtime_error {
      public:
        explicit SDL_Exception(const std::string &message)
            : std::runtime_error(message + '\n' + SDL_GetError()) {}
};
int main(void) {

        if (!SDL_Init(SDL_INIT_VIDEO))
                throw SDL_Exception("SDL_Init failed");

        SDL_Window *window{
            SDL_CreateWindow("particleskii", 800, 600,
                             SDL_WINDOW_HIDDEN | SDL_WINDOW_RESIZABLE)};

        if (!window)
                throw SDL_Exception("SDL_CreateWindow failed");

        SDL_GPUDevice *device{SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV |
                                                      SDL_GPU_SHADERFORMAT_MSL |
                                                      SDL_GPU_SHADERFORMAT_DXIL,
                                                  true, NULL)};

        if (!device)
                throw SDL_Exception("SDL_CreateGPUDevice failed");

        if (!SDL_ClaimWindowForGPUDevice(device, window))
                throw SDL_Exception("SDL_ClaimWindowForGPUDevice failed");

        if (!SDL_ShowWindow(window))
                throw SDL_Exception("SDL_ShowWindow failed");

        bool isRunning{true};
        SDL_Event event;
        while (isRunning) {
                while (SDL_PollEvent(&event)) {
                        switch (event.type) {
                        case SDL_EVENT_QUIT:
                                isRunning = false;
                        }
                }
                SDL_GPUCommandBuffer *commandBuffer{
                    SDL_AcquireGPUCommandBuffer(device)};
                if (!commandBuffer)
                        throw SDL_Exception(
                            "SDL_AcquireGPUCommandBuffer failed");

                SDL_GPUTexture *swapchainTexture;
                if (!SDL_WaitAndAcquireGPUSwapchainTexture(
                        commandBuffer, window, &swapchainTexture, NULL, NULL)) {
                        throw SDL_Exception(
                            "WaitAndAcquireGPUSwapchainTexture failed:");
                }
                if (swapchainTexture) {

                        SDL_GPUColorTargetInfo colorTarget{};
                        colorTarget.texture = swapchainTexture;
                        colorTarget.store_op = SDL_GPU_STOREOP_STORE;
                        colorTarget.load_op = SDL_GPU_LOADOP_CLEAR;
                        colorTarget.clear_color =
                            (SDL_FColor){0.3f, 0.4f, 0.5f, 1.0f};
                        std::vector colorTargets{colorTarget};
                        SDL_GPURenderPass *renderPass(SDL_BeginGPURenderPass(
                            commandBuffer, colorTargets.data(),
                            colorTargets.size(), NULL));
                        SDL_EndGPURenderPass(renderPass);
                }
                if (!SDL_SubmitGPUCommandBuffer(commandBuffer))
                        throw SDL_Exception(
                            "SDL_SubmitGPUCommandBuffer failed");
        }

        return EXIT_SUCCESS;
}
