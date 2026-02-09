#pragma once
#include <vulkan/vulkan_raii.hpp>

namespace vkUtils{

    bool readFile(const std::string& filename, std::vector<char>& output);

}
