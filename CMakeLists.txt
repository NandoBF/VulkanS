cmake_minimum_required(VERSION 3.25)

project(VulkanS VERSION 0.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(DEFINED ENV{VULKAN_SDK})
    list(APPEND CMAKE_PREFIX_PATH "$ENV{VULKAN_SDK}")
endif()

include(FetchContent)

# --- GLM ---
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm
    GIT_TAG        1.0.1
)
FetchContent_MakeAvailable(glm)

# --- TinyGLTF ---
FetchContent_Declare(
    tinygltf
    GIT_REPOSITORY https://github.com/syoyo/tinygltf
    GIT_TAG        v2.9.3 
)
FetchContent_MakeAvailable(tinygltf)

# --- TinyObjLoader ---
FetchContent_Declare(
    tinyobjloader
    GIT_REPOSITORY https://github.com/tinyobjloader/tinyobjloader
    GIT_TAG        release     
)
FetchContent_MakeAvailable(tinyobjloader)

FetchContent_Declare(
    stb
    GIT_REPOSITORY  https://github.com/nothings/stb.git
    GIT_TAG         master
)
FetchContent_MakeAvailable(stb)

# --- GLFW (Wayland) ---
set(GLFW_BUILD_WAYLAND ON CACHE BOOL "" FORCE)
set(GLFW_BUILD_X11 OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw
    GIT_TAG        3.4
)
FetchContent_MakeAvailable(glfw)


# imgui
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui
    GIT_TAG        docking
)

FetchContent_GetProperties(imgui)
if(NOT imgui_POPULATED)
    FetchContent_Populate(imgui)
endif()


add_library(imgui STATIC
    "${imgui_SOURCE_DIR}/imgui.cpp"
    "${imgui_SOURCE_DIR}/imgui_demo.cpp"
    "${imgui_SOURCE_DIR}/imgui_draw.cpp"
    "${imgui_SOURCE_DIR}/imgui_tables.cpp"
    "${imgui_SOURCE_DIR}/imgui_widgets.cpp"
    "${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp"
    "${imgui_SOURCE_DIR}/backends/imgui_impl_vulkan.cpp"
)

# Wayland fix?
target_compile_definitions(imgui PUBLIC 
    IMGUI_IMPL_GLFW_DISABLE_X11
    GLFW_EXPOSE_NATIVE_WAYLAND
)

target_include_directories(imgui PUBLIC
    "${imgui_SOURCE_DIR}"
    "${imgui_SOURCE_DIR}/backends"
)


target_link_libraries(imgui PUBLIC
    Vulkan::Vulkan
    glfw
)



FetchContent_Declare(
    slang_binary
    URL https://github.com/shader-slang/slang/releases/download/v2026.1/slang-2026.1-linux-x86_64.tar.gz
)
FetchContent_MakeAvailable(slang_binary)


add_library(Slang::slang SHARED IMPORTED GLOBAL)
set_target_properties(Slang::slang PROPERTIES
    INTERFACE_INCLUDE_DIRECTORIES "${slang_binary_SOURCE_DIR}/include"
    
    IMPORTED_LOCATION "${slang_binary_SOURCE_DIR}/lib/libslang.so"
)




# --- Find Packages ---
find_package(Vulkan REQUIRED)
find_package(Ktx REQUIRED) 



file(GLOB_RECURSE ENGINE_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
add_library(VulkanEngine STATIC ${ENGINE_SOURCES})

set(SLANGC_EXECUTABLE "${slang_binary_SOURCE_DIR}/bin/slangc")


# shader compilation 
function(add_slang_shader_target TARGET_NAME)
    cmake_parse_arguments(PARSED_ARGS "" "" "SOURCES" ${ARGN})
    
    list(GET PARSED_ARGS_SOURCES 0 SHADER_SOURCE)
    get_filename_component(SHADER_NAME ${SHADER_SOURCE} NAME_WE)
    
    set(SHADERS_OUT_DIR "${CMAKE_BINARY_DIR}/shaders")
    
    add_custom_command(
        OUTPUT ${SHADERS_OUT_DIR}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${SHADERS_OUT_DIR}
    )

    # 3. Use SHADER_NAME to create a unique output file
    set(SPV_OUTPUT "${SHADERS_OUT_DIR}/${SHADER_NAME}.spv")

    add_custom_command(
        OUTPUT ${SPV_OUTPUT}
        COMMAND ${SLANGC_EXECUTABLE} ${PARSED_ARGS_SOURCES}
                -target spirv 
                -profile spirv_1_4  
                -emit-spirv-directly
                -entry vertMain -stage vertex
                -entry fragMain -stage fragment
                -o ${SPV_OUTPUT}
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        DEPENDS ${SHADERS_OUT_DIR} ${PARSED_ARGS_SOURCES}
        COMMENT "Compiling Slang Shader: ${SHADER_NAME} -> ${SHADER_NAME}.spv"
        VERBATIM
    )

    add_custom_target(${TARGET_NAME} DEPENDS ${SPV_OUTPUT})
endfunction()




target_include_directories(VulkanEngine PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/include/core
    ${CMAKE_CURRENT_SOURCE_DIR}/include/dev
    ${CMAKE_CURRENT_SOURCE_DIR}/src/modules
    ${CMAKE_CURRENT_SOURCE_DIR}/src/dev
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    "${stb_SOURCE_DIR}"

)

target_link_libraries(VulkanEngine PUBLIC 
    Vulkan::Vulkan
    glfw
    glm::glm
    tinygltf
    tinyobjloader
    KTX::ktx
    Slang::slang
    imgui
)

add_executable(VulkanS 
    main.cpp
)
add_slang_shader_target(
    VulkanShaders
    SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/shaders/shader.slang"
)

add_slang_shader_target(
    DebugShaders
    SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/shaders/debug.slang"
)

add_dependencies(VulkanS VulkanShaders)
add_dependencies(VulkanS DebugShaders)

target_link_libraries(VulkanS PRIVATE VulkanEngine)

target_compile_features(VulkanS PRIVATE cxx_std_20)
add_custom_command(TARGET VulkanS POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${slang_binary_SOURCE_DIR}/lib/libslang.so"
    $<TARGET_FILE_DIR:VulkanS>
    COMMENT "Copying libslang.so to executable directory"
)

# Copy shaders/assets to build dir
# file(COPY ${CMAKE_SOURCE_DIR}/assets DESTINATION ${CMAKE_BINARY_DIR}/assets)
