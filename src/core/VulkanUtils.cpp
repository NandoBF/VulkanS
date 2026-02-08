#include "core/VulkanUtils.h"
#include <fstream>


bool vkUtils::readFile(const std::string& filename, std::vector<char>& output){
    std::ifstream file(filename, std::ios::ate | std::ios::binary);

    if(!file.is_open()) {
        throw std::runtime_error("Failed to open file! " + filename);
        return false;
    }

    size_t fileSize = (size_t)file.tellg();
    output.resize(fileSize);
    file.seekg(0 , std::ios::beg);
    file.read(output.data(), static_cast<std::streamsize>(output.size()));


    file.close();
    return true;
}

