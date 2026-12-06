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

        // Create Vertex Shader
        void *shaderBytes =
            SDL_LoadFile("build/shaders/triangle.vert.spv", &shaderSize);
        if (!shaderBytes) {

                throw SDL_Exception("SDL_LoadFile failed");
        }
        SDL_Log("Vertex shader: %zu bytes", shaderSize);
        SDL_GPUShaderCreateInfo shaderInfo{};
        shaderInfo.code = static_cast<const Uint8 *>(shaderBytes);
        shaderInfo.code_size = shaderSize;
        shaderInfo.format = SDL_GPU_SHADERFORMAT_SPIRV;
        shaderInfo.stage = SDL_GPU_SHADERSTAGE_VERTEX;
        shaderInfo.entrypoint = "main";

        SDL_GPUShader *vertexShader = SDL_CreateGPUShader(device, &shaderInfo);
        SDL_free(shaderBytes);
        if (!vertexShader) {

                throw SDL_Exception("SDL_CreateGPUShader failed");
        }

        // Create Fragment Shader
        shaderBytes =
            SDL_LoadFile("build/shaders/triangle.frag.spv", &shaderSize);
        if (!shaderBytes) {

                throw SDL_Exception("SDL_LoadFile failed");
        }
        SDL_Log("Fragment shader: %zu bytes", shaderSize);
        shaderInfo.code = static_cast<const Uint8 *>(shaderBytes);
        shaderInfo.code_size = shaderSize;
        shaderInfo.format = SDL_GPU_SHADERFORMAT_SPIRV;
        shaderInfo.stage = SDL_GPU_SHADERSTAGE_FRAGMENT;
        shaderInfo.entrypoint = "main";

        SDL_GPUShader *fragmentShader =
            SDL_CreateGPUShader(device, &shaderInfo);
        SDL_free(shaderBytes);
        if (!fragmentShader) {

                throw SDL_Exception("SDL_CreateGPUShader failed");
        }

        // Graphics pipeline
        SDL_GPUColorTargetDescription colorTargetDescription{};
        colorTargetDescription.format =
            SDL_GetGPUSwapchainTextureFormat(device, window);

        SDL_GPUGraphicsPipelineCreateInfo pipelineCreateInfo{};
        pipelineCreateInfo.vertex_shader = vertexShader;
        pipelineCreateInfo.fragment_shader = fragmentShader;
        pipelineCreateInfo.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
        pipelineCreateInfo.target_info.color_target_descriptions =
            &colorTargetDescription;
        pipelineCreateInfo.target_info.num_color_targets = 1;
        SDL_GPUGraphicsPipeline *graphicsPipline =
            SDL_CreateGPUGraphicsPipeline(device, &pipelineCreateInfo);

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
                        SDL_BindGPUGraphicsPipeline(renderPass,
                                                    graphicsPipline);
                        SDL_DrawGPUPrimitives(renderPass, 3, 1, 0, 0);
                        SDL_EndGPURenderPass(renderPass);
                }
                if (!SDL_SubmitGPUCommandBuffer(commandBuffer))
                        throw SDL_Exception(
                            "SDL_SubmitGPUCommandBuffer failed");
        }
        // Clean up before exit
        SDL_ReleaseGPUGraphicsPipeline(device, graphicsPipline);
        SDL_ReleaseGPUShader(device, vertexShader);
        SDL_ReleaseGPUShader(device, fragmentShader);
        SDL_ReleaseWindowFromGPUDevice(device, window);
        SDL_DestroyGPUDevice(device);
        SDL_DestroyWindow(window);
        SDL_Quit();

        return EXIT_SUCCESS;
}
