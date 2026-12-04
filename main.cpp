#include <SDL3/SDL.h>
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_log.h>
#include <SDL3/SDL_oldnames.h>
#include <SDL3/SDL_video.h>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <vector>

class SDL_Exception final : public std::runtime_error {
      public:
        explicit SDL_Exception(const std::string &message)
            : std::runtime_error(message + '\n' + SDL_GetError()) {}
};

int main(void) {

        // Initialize SDL Library
        if (!SDL_Init(SDL_INIT_VIDEO))
                throw SDL_Exception("SDL_Init failed");

        // Create window
        SDL_Window *window{
            SDL_CreateWindow("particleskii", 800, 600,
                             SDL_WINDOW_HIDDEN | SDL_WINDOW_RESIZABLE)};

        if (!window)
                throw SDL_Exception("SDL_CreateWindow failed");

        // Create GPU context
        SDL_GPUDevice *device{SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV |
                                                      SDL_GPU_SHADERFORMAT_MSL |
                                                      SDL_GPU_SHADERFORMAT_DXIL,
                                                  true, NULL)};

        if (!device)
                throw SDL_Exception("SDL_CreateGPUDevice failed");

        // Claim window creating a swap chain
        if (!SDL_ClaimWindowForGPUDevice(device, window))
                throw SDL_Exception("SDL_ClaimWindowForGPUDevice failed");

        // Show window
        if (!SDL_ShowWindow(window))
                throw SDL_Exception("SDL_ShowWindow failed");

        // Initialize variable for game loop
        bool isRunning{true};
        SDL_Event event;
        size_t shaderSize;

        // Main loop
        void *shaderBytes =
            SDL_LoadFile("build/shaders/triangle.vert.spv", &shaderSize);
        if (!shaderBytes) {

                throw SDL_Exception("SDL_LoadFile failed");
        }
        SDL_Log("Vertex shader: %zu bytes", shaderSize);
        SDL_free(shaderBytes);

        while (isRunning) {
                while (SDL_PollEvent(&event)) {
                        switch (event.type) {
                        case SDL_EVENT_QUIT:
                                isRunning = false;
                        }
                }
                if (!isRunning)
                        break;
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
                        colorTarget.clear_color = {0.3f, 0.4f, 0.5f, 1.0f};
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
        // Cleam up before exit
        SDL_ReleaseWindowFromGPUDevice(device, window);
        SDL_DestroyGPUDevice(device);
        SDL_DestroyWindow(window);
        SDL_Quit();

        return EXIT_SUCCESS;
}
