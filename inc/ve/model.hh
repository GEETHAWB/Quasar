#pragma once

#include <syntax/syntax.hh>
#include <vk_mem_alloc.h>
#include <vulkan/vulkan_raii.hpp>

namespace qsr::ve {
class Model {
public:
    struct Vertex {
        Vec3 pos{};
        Vec3 color{};

        static auto getBindingDesc() -> Vec<vk::VertexInputBindingDescription>;
        static auto getAttribDesc() -> Vec<vk::VertexInputAttributeDescription>;
    };

    Model(VmaAllocator allocator, const Vec<Vertex>& vertices);
    ~Model();

    Model(const Model&) = delete;
    Model& operator=(const Model&) = delete;

    auto bind(vk::CommandBuffer cmdbuf) -> void;
    auto draw(vk::CommandBuffer cmdbuf) -> void;

private:
    auto createVertexBuffers(const Vec<Vertex>& vertices) -> void;

    VmaAllocator allocator_;
    vk::Buffer vertex_buffer_;
    VmaAllocation allocation_;
    u32 vertex_count_;
};

Vec<Model::Vertex> makeCube();

} // namespace qsr::ve
