#include "dev/DebugOverlay.h"
#include "Components.h"
#include "GLFW/glfw3.h"
#include "VulkanContext.h"
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_vulkan.h"
#include "modules/RenderTypes.h"
#include <vulkan/vulkan.hpp>
#include <vulkan/vulkan_core.h>
#include <vulkan/vulkan_enums.hpp>
#include <vulkan/vulkan_raii.hpp>


// TODO: View all entities in scene
// TODO: Load and Save Scene from/to memory
// TODO: Add components to entity from UI



const ImVec4 COLOR_GREEN = {.0, 1., .0, 1.};
const ImVec4 COLOR_RED = {1., .0, .0, 1.};
const ImVec4 COLOR_BLUE = {.0, .0, .1, 1.};

DebugOverlay::DebugOverlay(VulkanContext* vkC, GLFWwindow* window, Swapchain* swapchain)
: vkContext(vkC), window(window), swapchain(swapchain){

    vk::DescriptorPoolSize debugOverPoolSize(vk::DescriptorType::eCombinedImageSampler, IMGUI_IMPL_VULKAN_MINIMUM_IMAGE_SAMPLER_POOL_SIZE);

    vk::DescriptorPoolCreateInfo poolInfo = {};
    poolInfo.flags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet;
    poolInfo.maxSets = IMGUI_IMPL_VULKAN_MINIMUM_IMAGE_SAMPLER_POOL_SIZE;
    poolInfo.poolSizeCount = 1;
    poolInfo.pPoolSizes = &debugOverPoolSize;
    imguiPool = vk::raii::DescriptorPool(vkContext->device, poolInfo);



    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO(); (void)io;
    
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

    int width, height, fbWidth, fbHeight;
    glfwGetWindowSize(window, &width, &height);
    glfwGetFramebufferSize(window, &fbWidth, &fbHeight);

    float scale = (float)fbWidth / (float)width;

    ImFontConfig fontConfig;
    fontConfig.SizePixels = 13.0f * scale;
    io.Fonts->AddFontDefault(&fontConfig);
    

    float main_scale = ImGui_ImplGlfw_GetContentScaleForMonitor(glfwGetPrimaryMonitor());
    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.ScaleAllSizes(scale);
    style.FontScaleDpi = main_scale;



    ImGui_ImplGlfw_InitForVulkan(window, true);
    ImGui_ImplVulkan_InitInfo init_info = {};
    init_info.ApiVersion = vk::ApiVersion14;
    init_info.Instance = *vkContext->instance;
    init_info.PhysicalDevice = *vkContext->physicalDevice;
    init_info.Device = *vkContext->device;
    //init_info.QueueFamily = vkContext->graphicsIndex;
    init_info.Queue = *vkContext->graphicsQueue;
    init_info.MinImageCount = swapchain->minImageCount;
    init_info.ImageCount = swapchain->swapChainImages.size();
    init_info.DescriptorPool = *imguiPool;
    init_info.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
    init_info.UseDynamicRendering = true;
    init_info.PipelineInfoMain.PipelineRenderingCreateInfo.sType = {VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
    init_info.PipelineInfoMain.PipelineRenderingCreateInfo.colorAttachmentCount = 1;
    init_info.PipelineInfoMain.PipelineRenderingCreateInfo.pColorAttachmentFormats = reinterpret_cast<const VkFormat*>(&swapchain->swapChainImageFormat);
    init_info.PipelineInfoMain.PipelineRenderingCreateInfo.depthAttachmentFormat = static_cast<VkFormat>(vk::Format::eD32Sfloat);


    ImGui_ImplVulkan_Init(&init_info);

    ImVec4 clear_color = ImVec4(0.45f, 0.55f, 0.60f, 1.00f);

    InitInspector();
}

void DebugOverlay::NewFrame(){

    ImGui_ImplVulkan_NewFrame();
    ImGui_ImplGlfw_NewFrame();

    // Wayland problems?
    ImGuiIO& io = ImGui::GetIO();
    float widthScale = (float)swapchain->swapChainExtent.width / io.DisplaySize.x;
    float heightScale = (float)swapchain->swapChainExtent.height / io.DisplaySize.y;
    io.DisplayFramebufferScale = ImVec2(widthScale, heightScale);

    ImGui::NewFrame();
}

void DebugOverlay::DrawSceneEntities(Scene* scene){
    if(scene == nullptr) return;

    ImGuiWindowFlags window_flags = 
        ImGuiWindowFlags_NoDecoration |
        ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoFocusOnAppearing | 
        ImGuiWindowFlags_NoNav;

    const float PAD = 10.0f;
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImVec2 work_pos = viewport->WorkPos;
    ImVec2 work_size = viewport->WorkSize;
    ImVec2 window_pos, window_pos_pivot;

    window_pos.x = 350 + PAD;
    window_pos.y = work_size.y / 2;
    window_pos_pivot.x = 1.0f;
    window_pos_pivot.y = 0.0f;

    ImGui::SetNextWindowPos(window_pos, ImGuiCond_Always, window_pos_pivot);
    ImGui::SetNextWindowSize(ImVec2(350, 0), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.35f); // Transparent background

    const std::vector<Entity*> sceneEntities = scene->GetEntities();

    if (ImGui::Begin("Scene Entities", nullptr, window_flags)) {
        int i = 0;
        for(auto& entity : sceneEntities){
            bool clicked = ImGui::Button(entity->getName().c_str());
            if(clicked) scene->SelectEntity(entity);
        }
        ImGui::Separator();

    }
    ImGui::End();

}

void DebugOverlay::DrawEntityEditor(Entity* entity){
    if(entity == nullptr) return;

    ImGuiWindowFlags window_flags = 
        ImGuiWindowFlags_NoDecoration |
        ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoFocusOnAppearing |
        ImGuiWindowFlags_NoNav;
    const float PAD = 10.0f;
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImVec2 work_pos = viewport->WorkPos;
    ImVec2 work_size = viewport->WorkSize;
    ImVec2 window_pos, window_pos_pivot;

    window_pos.x = 350 + PAD;
    window_pos.y = PAD;
    window_pos_pivot.x = 1.0f;
    window_pos_pivot.y = 0.0f;

    ImGui::SetNextWindowPos(window_pos, ImGuiCond_Always, window_pos_pivot);
    ImGui::SetNextWindowSize(ImVec2(350, 0), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.35f); // Transparent background
    //
    if (ImGui::Begin("EntityDisplay", nullptr, window_flags)) {

        ImGui::Text("Entity: ");
        ImGui::SameLine();
        ImGui::TextColored(COLOR_GREEN, "%s", entity->getName().c_str());
        

        ImGui::Separator();

        const auto& components = entity->GetAllComponents();
        for(const auto& [typeID, baseComponent] : entity->GetAllComponents()){
            inspector->DrawComponentUI(typeID, baseComponent);
        }

        // if (ImGui::IsMousePosValid()) {
        //      ImGui::Text("Mouse: (%.1f, %.1f)", ImGui::GetIO().MousePos.x, ImGui::GetIO().MousePos.y);
        // }
    }
    ImGui::End();

}

void DebugOverlay::DrawFPSCounter(RenderStats renderStats){
    frameTimeSum += renderStats.deltaTime;
    frameCount++;

    if(frameTimeSum >= 0.5f){
        frameTimeSum = 0.0f;
        frameCount = 0;
    }
    currentFPS = renderStats.fps;

    ImGuiWindowFlags window_flags = 
        ImGuiWindowFlags_NoDecoration |
        ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoFocusOnAppearing |
        ImGuiWindowFlags_NoNav;

    const float PAD = 10.0f;
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImVec2 work_pos = viewport->WorkPos;
    ImVec2 work_size = viewport->WorkSize;
    ImVec2 window_pos, window_pos_pivot;

    window_pos.x = work_pos.x + work_size.x - PAD;
    window_pos.y = work_pos.y + PAD;
    window_pos_pivot.x = 1.0f;
    window_pos_pivot.y = 0.0f;
    
    ImGui::SetNextWindowPos(window_pos, ImGuiCond_Always, window_pos_pivot);
    ImGui::SetNextWindowBgAlpha(0.35f); // Transparent background
    
    if (ImGui::Begin("Performance Overlay", nullptr, window_flags)) {
        
        ImVec4 fpsColor = (currentFPS >= 60.0f) ? ImVec4(0, 1, 0, 1) : // Green
                          (currentFPS >= 30.0f) ? ImVec4(1, 1, 0, 1) : // Yellow
                                                  ImVec4(1, 0, 0, 1);  // Red

        ImGui::Text("FPS: ");
        ImGui::SameLine();
        ImGui::TextColored(fpsColor, "%.1f", currentFPS);
        
        float avgFrameTimeMs = (currentFPS > 0.0f) ? (1000.0f / currentFPS) : 0.0f;
        ImGui::Text("Frame Time: %.3f ms", avgFrameTimeMs);

        ImGui::Separator();

        ImGui::Text("Vertices: %zu", renderStats.vertexCount);

        if (ImGui::IsMousePosValid()) {
             ImGui::Text("Mouse: (%.1f, %.1f)", ImGui::GetIO().MousePos.x, ImGui::GetIO().MousePos.y);
        }
    }
    ImGui::End();

}


void DebugOverlay::Render(vk::CommandBuffer cmd){


    ImGui::Render();
    ImDrawData* draw_data = ImGui::GetDrawData();
    const bool is_minimized = (draw_data->DisplaySize.x <= 0 || draw_data->DisplaySize.y <= 0);

    if(!is_minimized){
        vk::Viewport viewport{};
        viewport.x = 0; viewport.y = 0;
        
        viewport.width = static_cast<float>(swapchain->swapChainExtent.width);
        viewport.height = static_cast<float>(swapchain->swapChainExtent.height);
        viewport.minDepth = 0.0f;
        viewport.maxDepth = 1.0f;
        cmd.setViewport(0, 1, &viewport);

        vk::Rect2D scissor{};
        scissor.offset = vk::Offset2D(0,0);
        scissor.extent = swapchain->swapChainExtent;
        cmd.setScissor(0, 1, &scissor);


        ImGui_ImplVulkan_RenderDrawData(draw_data, cmd);
    }
}

void DebugOverlay::Cleanup(){
    ImGui_ImplVulkan_Shutdown();
    ImGui_ImplGlfw_Shutdown();

    ImGui::DestroyContext();
}






void DebugOverlay::InitInspector(){

    inspector->RegisterComponent<TransformComponent>("Transform", [](TransformComponent& transform){
        ImGui::DragFloat3("Position", &transform.position.x, 0.1f);

        // convert quaternion to euler
        glm::vec3 euler = glm::degrees(glm::eulerAngles(transform.rotation));
        if(ImGui::DragFloat3("Rotation", &euler.x, 0.1f)){
            transform.rotation = glm::quat(glm::radians(euler));
        }

        ImGui::DragFloat3("Scale", &transform.scale.x, 0.1f);
    });

    
    inspector->RegisterComponent<MeshComponent>("Mesh", [](MeshComponent& meshComp){
    });
}
