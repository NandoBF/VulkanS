#include "core/VulkanUtils.h"
#include <fstream>
#include <limits>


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


BoundingBox vkUtils::CreateWorldAABB(const BoundingBox localBounds, const glm::mat4& model){
    glm::vec3 localCenter = (localBounds.min + localBounds.max) * 0.5f; // NOTE: This should be cached
    glm::vec3 localExtent = (localBounds.max - localBounds.min) * 0.5f;

    // transform center to world space
    glm::vec3 worldCenter = glm::vec3(model * glm::vec4(localCenter, 1.0f));

    //transform extent

    glm::vec3 worldExtent;
    worldExtent.x = 
        std::abs(model[0][0]) * localExtent.x +
        std::abs(model[1][0]) * localExtent.y +
        std::abs(model[2][0]) * localExtent.z;

    worldExtent.y = 
        std::abs(model[0][1]) * localExtent.x +
        std::abs(model[1][1]) * localExtent.y +
        std::abs(model[2][1]) * localExtent.z;

    worldExtent.z = 
        std::abs(model[0][2]) * localExtent.x +
        std::abs(model[1][2]) * localExtent.y +
        std::abs(model[2][2]) * localExtent.z;


    return { worldCenter - worldExtent, worldCenter + worldExtent };
}


// ONly use this with world aabb
bool vkUtils::IsAABBInFrustum(const Frustum& frustum, const BoundingBox& box){
    glm::vec3 center = (box.min + box.max) * 0.5f;
    glm::vec3 extent = (box.max - box.min) * 0.5f;

    const Plane* planes[6] = {
        &frustum.left, &frustum.right,
        &frustum.top, &frustum.bottom,
        &frustum.near, &frustum.far
    };

    for(const auto& plane : planes){

        // calculate radius
        float r =   extent.x * std::abs(plane->normal.x) +
                    extent.y * std::abs(plane->normal.y) +
                    extent.z * std::abs(plane->normal.z);

        float dist = glm::dot(plane->normal, center) + plane->distance;

        // check intersection
        // if the center is behind the plane by more than radius then it is outside.
        if(dist < -r){
            return false;
        }

    }
    return true;
}


bool vkUtils::IntersectRayAABB(const Ray& ray, const BoundingBox& box, float& outT){
    float tmin = 0.0f;
    float tmax = std::numeric_limits<float>::max();

    // Check X
    float t1 = (box.min.x - ray.origin.x) * ray.invDirection.x;
    float t2 = (box.max.x - ray.origin.x) * ray.invDirection.x;

    tmin = std::max(tmin, std::min(t1, t2));
    tmax = std::min(tmax, std::max(t1, t2));

    // Check Y
    t1 = (box.min.y - ray.origin.y) * ray.invDirection.y;
    t2 = (box.max.y - ray.origin.y) * ray.invDirection.y;

    tmin = std::max(tmin, std::min(t1, t2));
    tmax = std::min(tmax, std::max(t1, t2));

    // Check Z
    t1 = (box.min.z - ray.origin.z) * ray.invDirection.z;
    t2 = (box.max.z - ray.origin.z) * ray.invDirection.z;

    tmin = std::max(tmin, std::min(t1, t2));
    tmax = std::min(tmax, std::max(t1, t2));

    outT = tmin; // dist to intersection point

    return tmax >= tmin; // if tmax >= tmin the ray hit the aabb
}
