#include "ve/model.hh"

#include "syntax/except.hh"
#include "vulkan/vulkan.hpp"

#include <syntax/syntax.hh>
#include <vk_mem_alloc.h>

namespace qsr::ve {

auto Model::createVertexBuffers(const Vec<Vertex>& vertices) -> void {
    if (vertices.size() < 3) {
        throw InvalidArgument("Model needs at least 3 vertices");
    }

    const vk::DeviceSize size = sizeof(Vertex) * vertices.size();
    const VkBufferCreateInfo buffer_info =
        vk::BufferCreateInfo{{}, size, vk::BufferUsageFlagBits::eVertexBuffer};

    VmaAllocationCreateInfo alloc_info{};
    alloc_info.usage = VMA_MEMORY_USAGE_AUTO;
    alloc_info.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT;

    VkBuffer buffer{};
    if (vmaCreateBuffer(allocator_, &buffer_info, &alloc_info, &buffer, &allocation_, nullptr) !=
        VK_SUCCESS) {
        throw RuntimeError("Failed to create vertex buffer");
    }

    // Does all the hard stuff
    if (vmaCopyMemoryToAllocation(allocator_, vertices.data(), allocation_, 0, size) !=
        VK_SUCCESS) {
        throw RuntimeError("Failed to upload vertices");
    }
    vertex_buffer_ = std::move(buffer);
}

Model::Model(VmaAllocator allocator, const Vec<Vertex>& vertices)
    : allocator_(allocator), vertex_count_(static_cast<u32>(vertices.size())) {
    createVertexBuffers(vertices);
}

Model::~Model() {
    vmaDestroyBuffer(allocator_, static_cast<VkBuffer>(vertex_buffer_), allocation_);
}

auto Model::Vertex::getBindingDesc() -> Vec<vk::VertexInputBindingDescription> {
    // Set the binding, stride, and input rate of these input binding descriptions
    return {{0, sizeof(Vertex), vk::VertexInputRate::eVertex}};
}

auto Model::Vertex::getAttribDesc() -> Vec<vk::VertexInputAttributeDescription> {
    // Set the binding, location, format, and offset of these attrib descriptions
    return {
        {0, 0, vk::Format::eR32G32B32Sfloat, offsetof(Vertex, pos)},
        {1, 0, vk::Format::eR32G32B32Sfloat, offsetof(Vertex, color)}};
}

auto Model::bind(vk::CommandBuffer cmdbuf) -> void {
    const vk::DeviceSize offset = 0;
    cmdbuf.bindVertexBuffers(0, vertex_buffer_, offset);
}

auto Model::draw(vk::CommandBuffer cmdbuf) -> void {
    cmdbuf.draw(vertex_count_, 1, 0, 0);
}

Vec<Model::Vertex> makeCube() {
    struct Face {
        Vec3 n, u, v, color;
    }; // u x v = n

    const Face faces[] = {
        {{1, 0, 0}, {0, 0, -1}, {0, 1, 0}, {1, 0, 0}},
        {{-1, 0, 0}, {0, 0, 1}, {0, 1, 0}, {0, 1, 0}},
        {{0, 1, 0}, {1, 0, 0}, {0, 0, -1}, {0, 0, 1}},
        {{0, -1, 0}, {1, 0, 0}, {0, 0, 1}, {1, 1, 0}},
        {{0, 0, 1}, {1, 0, 0}, {0, 1, 0}, {1, 0, 1}},
        {{0, 0, -1}, {-1, 0, 0}, {0, 1, 0}, {0, 1, 1}},
    };

    Vec<Model::Vertex> vertices;
    for (const auto& f : faces) {
        const auto corner = [&](float a, float b) {
            return Model::Vertex{0.5f * (f.n + a * f.u + b * f.v), f.color};
        };
        for (const auto& vert :
             {corner(-1, -1), corner(1, -1), corner(1, 1), corner(1, 1), corner(-1, 1),
              corner(-1, -1)}) {
            vertices.push_back(vert);
        }
    }

    return vertices;
}

} // namespace qsr::ve
