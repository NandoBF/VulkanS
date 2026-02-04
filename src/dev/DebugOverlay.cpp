#include "dev/DebugOverlay.h"
#include "VulkanContext.h"
#include <iostream>
//
// DebugOverlay::DebugOverlay(VulkanContext* context, GLFWwindow* window, vk::Format swapChainFormat) 
//     : vkContext(context) {
//
//     // 1. Create Descriptor Pool
//     // ImGui needs a generous pool size for internal structures and font textures.
//     // The sizes below are copied from the official ImGui example.
//     VkDescriptorPoolSize pool_sizes[] =
//     {
//         { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1000 },
//         { VK_DESCRIPTOR_TYPE_SAMPLER, 1000 },
//         { VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1000 },
//         { VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1000 },
//         { VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER, 1000 },
//         { VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER, 1000 },
//         { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1000 },
//         { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1000 },
//         { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 1000 },
//         { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, 1000 },
//         { VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, 1000 }
//     };
//
//     vk::DescriptorPoolCreateInfo poolInfo(
//         vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet, 
//         1000, 
//         (uint32_t)std::size(pool_sizes), 
//         reinterpret_cast<vk::DescriptorPoolSize*>(pool_sizes)
//     );
//
//     imguiPool = vk::raii::DescriptorPool(context->device, poolInfo);
//
//     // 2. Initialize ImGui Context
//     IMGUI_CHECKVERSION();
//     ImGui::CreateContext();
//     ImGuiIO& io = ImGui::GetIO(); (void)io;
//     io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard; // Enable Keyboard Controls
//     io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;     // Enable Docking
//
//     ImGui::StyleColorsDark();
//
//     // 3. Init GLFW Backend
//     // 'true' installs the GLFW callbacks (mouse/keyboard) automatically.
//     ImGui_ImplGlfw_InitForVulkan(window, true);
//
//     // 4. Init Vulkan Backend
//     ImGui_ImplVulkan_InitInfo initInfo = {};
//
//     // We must cast C++ RAII wrappers to C handles using the dereference operator (*)
//     initInfo.Instance = *context->instance;
//     initInfo.PhysicalDevice = *context->physicalDevice;
//     initInfo.Device = *context->device;
//     initInfo.QueueFamily = context->graphicsIndex;
//     initInfo.Queue = *context->graphicsQueue;
//     initInfo.DescriptorPool = *imguiPool;
//     initInfo.MinImageCount = 3; 
//     initInfo.ImageCount = 3;
//     //initInfo.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
//
//     // --- DYNAMIC RENDERING SETUP ---
//     // This is the crucial part that differs from the example file.
//     // We tell ImGui we are NOT using a RenderPass, but writing directly to a specific format.
//     initInfo.UseDynamicRendering = true;
//     //initInfo.ColorAttachmentFormat = (VkFormat)swapChainFormat; 
//
//     // Initialize
//     ImGui_ImplVulkan_Init(&initInfo);
//
//     // 5. Upload Fonts (Essential step)
//     UploadFonts();
// }
//
// DebugOverlay::~DebugOverlay() {
//     // Cleanup in reverse order
//     ImGui_ImplVulkan_Shutdown();
//     ImGui_ImplGlfw_Shutdown();
//     ImGui::DestroyContext();
//     // imguiPool is RAII, so it cleans itself up here automatically
// }
//
// void DebugOverlay::UploadFonts() {
//     // 1. Create a temporary command buffer
//     vk::CommandBufferAllocateInfo allocInfo(*vkContext->commandPool, vk::CommandBufferLevel::ePrimary, 1);
//     vk::raii::CommandBuffers cmdBuffers(vkContext->device, allocInfo);
//     vk::raii::CommandBuffer& cmd = cmdBuffers.front();
//
//     // 2. Begin recording
//     cmd.begin({ vk::CommandBufferUsageFlagBits::eOneTimeSubmit });
//
//     cmd.end();
//
//     vk::SubmitInfo submitInfo;
//     submitInfo.setCommandBufferCount(1).setPCommandBuffers(&*cmd);
//
//     vkContext->graphicsQueue.submit(submitInfo, nullptr);
//     vkContext->graphicsQueue.waitIdle(); 
//
// }
//
// void DebugOverlay::DrawFPSCounter(float deltaTime, size_t vertCount) {
//     // 1. Calculate smooth FPS
//     frameTimeSum += deltaTime;
//     frameCount++;
//     if (frameTimeSum >= 0.2f) { // Update stats every 200ms
//         currentFPS = (float)frameCount / frameTimeSum;
//         frameCount = 0;
//         frameTimeSum = 0.0f;
//     }
//
//     // 2. Draw Window
//     if (ImGui::Begin("Engine Stats")) {
//         ImGui::Text("Performance");
//         ImGui::Separator();
//         ImGui::Text("FPS: %.1f", currentFPS);
//         ImGui::Text("Frame Time: %.3f ms", deltaTime * 1000.0f);
//
//         ImGui::Spacing();
//         ImGui::Text("Scene");
//         ImGui::Separator();
//         ImGui::Text("Vertices: %zu", vertCount);
//
//         if (ImGui::Button("Reset Camera")) {
//             std::cout << "Reset Button Clicked!" << std::endl;
//         }
//     }
//     ImGui::End();
// }
//
// void DebugOverlay::Render(vk::CommandBuffer cmd) {
//     // Finalize the draw data
//     ImGui::Render();
//
//     // Record the draw commands into the provided command buffer.
//     // NOTE: This uses the raw VkCommandBuffer handle because ImGui is a C library.
//     ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), cmd);
// }
//
//
// void DebugOverlay::NewFrame() {
//     ImGui_ImplVulkan_NewFrame();
//     ImGui_ImplGlfw_NewFrame();
//     ImGui::NewFrame();
// }
