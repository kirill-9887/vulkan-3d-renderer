#include "application.hpp"

namespace application {

const std::string VERT_SHADER_FILENAME{ "../../shaders/shader.vert.spv" };
const std::string FRAG_SHADER_FILENAME{ "../../shaders/shader.frag.spv" };
const std::string SHADOW_VERT_SHADER_FILENAME{ "../../shaders/shadow.vert.spv" };

VkDescriptorSetLayout scene_descriptor_set_layout{};
VkDescriptorSetLayout model_descriptor_set_layout{};
VkDescriptorPool descriptor_pool{};

VkPipelineLayout pipeline_layout{};
VkPipeline vk_pipeline{};
VkPipeline shadow_pipeline{};

ShadowResources shadow{};
ShadowResources spot_shadow{};
VkSampler shadow_sampler{};
ShadowSettings shadow_settings{};

VkBuffer shadow_uniform_buffer{};
VmaAllocation shadow_uniform_buffer_allocation{};
ShadowUniform *shadow_uniform_buffer_memory{};
VkDescriptorSet shadow_descriptor_set{};

std::vector<VkBuffer> spot_shadow_uniform_buffers(max_spot_shadows);
std::vector<VmaAllocation> spot_shadow_uniform_allocations(max_spot_shadows);
std::vector<ShadowUniform *> spot_shadow_uniform_memories(max_spot_shadows);
std::vector<VkDescriptorSet> spot_shadow_descriptor_sets(max_spot_shadows);

std::vector<VulkanTexture> gpu_textures{};

VkBuffer vk_vertex_buffer{};
VmaAllocation vk_vertex_buffer_allocation{};

VkBuffer vk_index_buffer{};
VmaAllocation vk_index_buffer_allocation{};

VkBuffer scene_uniform_buffer{};
VmaAllocation scene_uniform_buffer_allocation{};
SceneUniform *scene_uniform_buffer_memory{};

VkBuffer model_uniforms_buffer{};
VmaAllocation model_uniforms_buffer_allocation{};
uint8_t *model_uniforms_buffer_memory{};
VkDeviceSize vk_buffer_model_uniforms_sizeof;
VkDescriptorSet vk_descriptor_set_model{};
VkDescriptorSet descriptor_sets[] = { vk_descriptor_set_model };

VkBuffer point_lights_buffer{};
VmaAllocation point_lights_buffer_allocation{};
PointLightData *point_lights_buffer_memory{};

VkBuffer spot_lights_buffer{};
VmaAllocation spot_lights_buffer_allocation{};
SpotLightData *spot_lights_buffer_memory{};

VkDescriptorSet scene_descriptor_set{};

VkBuffer vk_buffer_staging{};
VmaAllocation vk_buffer_staging_allocation{};
uint8_t *vk_buffer_staging_memory{};
VkDeviceSize vk_buffer_staging_offset{};

VkShaderModule loadShaderModule(const std::string &filename, VkDevice device) {
    std::ifstream file(filename, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        std::cerr << "Failed to open shader file: " << filename << "\n";
        return VK_NULL_HANDLE;
    }
    const size_t fileSize = static_cast<size_t>(file.tellg());
    std::vector<uint32_t> buffer(fileSize / sizeof(uint32_t));
    file.seekg(0);
    file.read(reinterpret_cast<char *>(buffer.data()), fileSize);
    file.close();
    VkShaderModuleCreateInfo create_info{
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .codeSize = fileSize,
        .pCode = buffer.data(),
    };
    VkShaderModule shaderModule;
    if (auto res = vkCreateShaderModule(device, &create_info, nullptr, &shaderModule);
        res != VK_SUCCESS)
    {
        std::cerr << "Failed to create Vulkan shader module from: " << filename << ", code: " << res
                  << ".\n";
        return VK_NULL_HANDLE;
    }
    return shaderModule;
}

bool initialize() {
    scene = example_scene::get_example();

    auto &ctx = graphics::internal::context;

    src_textures.push_back(Texture::white_texture());
    src_textures.push_back(Texture::black_texture());
    src_textures.push_back(Texture::load_image("../../assets/textures/paving.gif"));
    src_textures.push_back(Texture::load_image("../../assets/textures/fabric.jpg"));
    src_textures.push_back(Texture::load_image("../../assets/textures/bricks.bmp"));
    src_textures.push_back(Texture::load_image("../../assets/textures/bricks_gray.tif"));
    src_textures.push_back(Texture::load_image("../../assets/textures/marble.png"));
    src_textures.push_back(Texture::load_image("../../assets/textures/wood.jpg"));
    src_textures.push_back(Texture::load_image("../../assets/textures/lava.jpg"));
    src_textures.push_back(Texture::load_image("../../assets/textures/lava_emission.jpg"));

    const auto mesh_info = scene.get_vertexes_info();
    const auto &vertices_vector = mesh_info.vertices;
    const auto &indices_vector = mesh_info.indices;

    const Vertex *vertices = vertices_vector.data();
    const size_t vertices_size{ vertices_vector.size() * sizeof(vertices_vector[0]) };

    const uint32_t *indices = indices_vector.data();
    const size_t indices_size{ indices_vector.size() * sizeof(indices_vector[0]) };

    const VkBufferCreateInfo vertex_buffer_info{
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = vertices_size,
        .usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
    };
    const VmaAllocationCreateInfo vertex_buffer_alloc_info = {
        .usage = VMA_MEMORY_USAGE_AUTO,
    };
    if (auto res = vmaCreateBuffer(ctx.allocator, &vertex_buffer_info, &vertex_buffer_alloc_info,
                                   &vk_vertex_buffer, &vk_vertex_buffer_allocation, nullptr);
        res != VK_SUCCESS)
    {
        std::cerr << "Failed to create vertex buffer, code: " << res << ".\n";
        return false;
    }

    const VkBufferCreateInfo index_buffer_info{
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = indices_size,
        .usage = VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
    };
    const VmaAllocationCreateInfo index_buffer_alloc_info = {
        .usage = VMA_MEMORY_USAGE_AUTO,
    };
    if (auto res = vmaCreateBuffer(ctx.allocator, &index_buffer_info, &index_buffer_alloc_info,
                                   &vk_index_buffer, &vk_index_buffer_allocation, nullptr);
        res != VK_SUCCESS)
    {
        std::cerr << "Failed to create index buffer, code: " << res << ".\n";
        return false;
    }

    VkShaderModule vk_vertex_shader = loadShaderModule(VERT_SHADER_FILENAME, ctx.device);
    if (vk_vertex_shader == VK_NULL_HANDLE) {
        std::cerr << "Failed to load shader module " << VERT_SHADER_FILENAME << ".\n";
        return false;
    }
    VkShaderModule vk_frag_shader = loadShaderModule(FRAG_SHADER_FILENAME, ctx.device);
    if (vk_frag_shader == VK_NULL_HANDLE) {
        std::cerr << "Failed to load shader module " << FRAG_SHADER_FILENAME << ".\n";
        return false;
    }

    VkPipelineShaderStageCreateInfo stage_infos[] = {
        {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .stage = VK_SHADER_STAGE_VERTEX_BIT,
            .module = vk_vertex_shader,
            .pName = "main",
        },
        {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .stage = VK_SHADER_STAGE_FRAGMENT_BIT,
            .module = vk_frag_shader,
            .pName = "main",
        },
    };

    VkVertexInputBindingDescription vertex_bindings[] = {
        {
            .binding = 0,
            .stride = sizeof(Vertex),
            .inputRate = VK_VERTEX_INPUT_RATE_VERTEX,
        },
    };

    VkVertexInputAttributeDescription vertex_attributes[] = {
        {
            .location = 0,
            .binding = 0,
            .format = VK_FORMAT_R32G32B32_SFLOAT,
            .offset = offsetof(Vertex, pos),
        },
        {
            .location = 1,
            .binding = 0,
            .format = VK_FORMAT_R32G32B32_SFLOAT,
            .offset = offsetof(Vertex, color),
        },
        {
            .location = 2,
            .binding = 0,
            .format = VK_FORMAT_R32G32B32_SFLOAT,
            .offset = offsetof(Vertex, norm),
        },
        {
            .location = 3,
            .binding = 0,
            .format = VK_FORMAT_R32G32_SFLOAT,
            .offset = offsetof(Vertex, uv),
        },
    };

    VkPipelineVertexInputStateCreateInfo vertex_input_state_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
        .vertexBindingDescriptionCount = std::size(vertex_bindings),
        .pVertexBindingDescriptions = vertex_bindings,
        .vertexAttributeDescriptionCount = std::size(vertex_attributes),
        .pVertexAttributeDescriptions = vertex_attributes,
    };

    VkPipelineInputAssemblyStateCreateInfo assembly_state_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
        .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
    };

    VkPipelineViewportStateCreateInfo viewport_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
        .viewportCount = 1,
        .scissorCount = 1,
    };

    VkPipelineRasterizationStateCreateInfo raster_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
        .polygonMode = VK_POLYGON_MODE_FILL,
        .cullMode = VK_CULL_MODE_BACK_BIT,
        .frontFace = VK_FRONT_FACE_CLOCKWISE,
        .lineWidth = 1.0f,
    };

    VkPipelineMultisampleStateCreateInfo sample_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
        .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
    };

    VkPipelineDepthStencilStateCreateInfo depth_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
        .depthTestEnable = VK_TRUE,
        .depthWriteEnable = VK_TRUE,
        .depthCompareOp = VK_COMPARE_OP_LESS,
    };

    VkPipelineColorBlendAttachmentState attachment_info{
        .colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                          VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT,
    };
    VkPipelineColorBlendStateCreateInfo blend_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
        .attachmentCount = 1,
        .pAttachments = &attachment_info,
    };

    const VkDynamicState dynamic_states[] = {
        VK_DYNAMIC_STATE_VIEWPORT,
        VK_DYNAMIC_STATE_SCISSOR,
    };

    VkPipelineDynamicStateCreateInfo dynamic_state = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
        .dynamicStateCount = std::size(dynamic_states),
        .pDynamicStates = dynamic_states,
    };

    const VkDescriptorSetLayoutBinding scene_bindings[] = {
        {
            .binding = 0,
            .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
            .descriptorCount = 1,
            .stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
        },
        {
            .binding = 1,
            .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
            .descriptorCount = 1,
            .stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
        },
        {
            .binding = 2,
            .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
            .descriptorCount = 1,
            .stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
        },
        {
            .binding = 3,
            .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
            .descriptorCount = static_cast<uint32_t>(src_textures.size()),
            .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,
        },
        {
            .binding = 4,
            .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
            .descriptorCount = 1,
            .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,
        },
        {
            .binding = 5,
            .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
            .descriptorCount = 1,
            .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,
        },
    };
    VkDescriptorSetLayoutCreateInfo scene_layout_info{
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .bindingCount = std::size(scene_bindings),
        .pBindings = scene_bindings,
    };
    if (auto res = vkCreateDescriptorSetLayout(ctx.device, &scene_layout_info, nullptr,
                                               &scene_descriptor_set_layout);
        res != VK_SUCCESS)
    {
        std::cerr << "Failed to create scene descriptor set layout, code: " << res << ".\n";
        return false;
    };

    VkPhysicalDeviceProperties physical_device_props = {};
    vkGetPhysicalDeviceProperties(ctx.physical_device, &physical_device_props);

    const VkDeviceSize dynamic_buffer_alignment =
        physical_device_props.limits.minUniformBufferOffsetAlignment;

    vk_buffer_model_uniforms_sizeof =
        (sizeof(ModelUniform) + dynamic_buffer_alignment - 1) & ~(dynamic_buffer_alignment - 1);

    const VkDescriptorSetLayoutBinding model_bindings[] = {
        {
            .binding = 0,
            .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC,
            .descriptorCount = 1,
            .stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
        },
    };
    VkDescriptorSetLayoutCreateInfo model_layout_info{
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .bindingCount = std::size(model_bindings),
        .pBindings = model_bindings,
    };
    if (auto res = vkCreateDescriptorSetLayout(ctx.device, &model_layout_info, nullptr,
                                               &model_descriptor_set_layout);
        res != VK_SUCCESS)
    {
        std::cerr << "Failed to create model descriptor set layout, code: " << res << ".\n";
        return false;
    };

    const VkPushConstantRange pipeline_push_const_range = {
        .stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
        .offset = 0,
        .size = (sizeof(PipelineConsts) + sizeof(uint32_t) - 1) & ~(sizeof(uint32_t) - 1),
    };

    const VkDescriptorSetLayout descriptor_set_layouts[] = {
        scene_descriptor_set_layout,
        model_descriptor_set_layout,
    };

    const VkPipelineLayoutCreateInfo pipeline_layout_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount = std::size(descriptor_set_layouts),
        .pSetLayouts = descriptor_set_layouts,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges = &pipeline_push_const_range,
    };

    if (auto res =
            vkCreatePipelineLayout(ctx.device, &pipeline_layout_info, nullptr, &pipeline_layout);
        res != VK_SUCCESS)
    {
        std::cerr << "Failed to create pipeline layout, code: " << res << ".\n";
        return false;
    }

    const VkDescriptorPoolSize descriptor_pool_sizes[] = {
        {
            .type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
            .descriptorCount = 2 + max_spot_shadows,
        },
        {
            .type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC,
            .descriptorCount = 1,
        },
        {
            .type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
            .descriptorCount = 6,
        },
        {
            .type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
            .descriptorCount = static_cast<uint32_t>(src_textures.size() + 2),
        },
    };
    const VkDescriptorPoolCreateInfo descriptor_pool_info{
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
        .maxSets = 3 + max_spot_shadows,
        .poolSizeCount = static_cast<uint32_t>(std::size(descriptor_pool_sizes)),
        .pPoolSizes = descriptor_pool_sizes
    };
    if (auto res =
            vkCreateDescriptorPool(ctx.device, &descriptor_pool_info, nullptr, &descriptor_pool);
        res != VK_SUCCESS)
    {
        std::cerr << "Failed to create descriptor pool, code: " << res << ".\n";
        return false;
    };
    const VkBufferCreateInfo scene_uniform_buffer_info{
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = sizeof(SceneUniform),
        .usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
    };
    const VmaAllocationCreateInfo scene_uniform_buffer_alloc_info{
        .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT,
        .usage = VMA_MEMORY_USAGE_AUTO,
    };
    if (auto res = vmaCreateBuffer(ctx.allocator, &scene_uniform_buffer_info,
                                   &scene_uniform_buffer_alloc_info, &scene_uniform_buffer,
                                   &scene_uniform_buffer_allocation, nullptr);
        res != VK_SUCCESS)
    {
        std::cerr << "Failed to create scene uniform buffer, code: " << res << ".\n";
        return false;
    };
    if (auto res = vmaMapMemory(ctx.allocator, scene_uniform_buffer_allocation,
                                (void **)&scene_uniform_buffer_memory);
        res != VK_SUCCESS)
    {
        std::cerr << "Failed to map scene uniform buffer memory, code: " << res << ".\n";
        return false;
    }
    const VkBufferCreateInfo model_uniforms_buffer_info{
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = vk_buffer_model_uniforms_sizeof * scene.objects.size(),
        .usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
    };
    const VmaAllocationCreateInfo model_uniforms_buffer_alloc_info{
        .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT,
        .usage = VMA_MEMORY_USAGE_AUTO,
    };
    if (auto res = vmaCreateBuffer(ctx.allocator, &model_uniforms_buffer_info,
                                   &model_uniforms_buffer_alloc_info, &model_uniforms_buffer,
                                   &model_uniforms_buffer_allocation, nullptr);
        res != VK_SUCCESS)
    {
        std::cerr << "Failed to create model uniforms buffer, code: " << res << ".\n";
        return false;
    };
    if (auto res = vmaMapMemory(ctx.allocator, model_uniforms_buffer_allocation,
                                (void **)&model_uniforms_buffer_memory);
        res != VK_SUCCESS)
    {
        std::cerr << "Failed to map model uniforms buffer memory, code: " << res << ".\n";
        return false;
    }
    const VkBufferCreateInfo point_lights_buffer_info{
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = sizeof(PointLightData) * std::max(size_t(1), scene.point_lights.size()),
        .usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
    };
    const VmaAllocationCreateInfo point_lights_buffer_alloc_info{
        .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT,
        .usage = VMA_MEMORY_USAGE_AUTO,
    };
    if (auto res = vmaCreateBuffer(ctx.allocator, &point_lights_buffer_info,
                                   &point_lights_buffer_alloc_info, &point_lights_buffer,
                                   &point_lights_buffer_allocation, nullptr);
        res != VK_SUCCESS)
    {
        std::cerr << "Failed to create point lights storage buffer, code: " << res << ".\n";
        return false;
    };
    if (auto res = vmaMapMemory(ctx.allocator, point_lights_buffer_allocation,
                                (void **)&point_lights_buffer_memory);
        res != VK_SUCCESS)
    {
        std::cerr << "Failed to map point lights storage buffer memory, code: " << res << ".\n";
        return false;
    }
    const VkBufferCreateInfo spot_lights_buffer_info{
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = sizeof(SpotLightData) * std::max(size_t(1), scene.spot_lights.size()),
        .usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
    };
    const VmaAllocationCreateInfo spot_lights_buffer_alloc_info{
        .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT,
        .usage = VMA_MEMORY_USAGE_AUTO,
    };
    if (auto res =
            vmaCreateBuffer(ctx.allocator, &spot_lights_buffer_info, &spot_lights_buffer_alloc_info,
                            &spot_lights_buffer, &spot_lights_buffer_allocation, nullptr);
        res != VK_SUCCESS)
    {
        std::cerr << "Failed to create spot lights storage buffer, code: " << res << ".\n";
        return false;
    };
    if (auto res = vmaMapMemory(ctx.allocator, spot_lights_buffer_allocation,
                                (void **)&spot_lights_buffer_memory);
        res != VK_SUCCESS)
    {
        std::cerr << "Failed to map spot lights storage buffer memory, code: " << res << ".\n";
        return false;
    }

    const VkBufferCreateInfo shadow_uniform_buffer_info{
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = sizeof(ShadowUniform),
        .usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
    };
    const VmaAllocationCreateInfo shadow_uniform_buffer_alloc_info{
        .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT,
        .usage = VMA_MEMORY_USAGE_AUTO,
    };
    if (auto res = vmaCreateBuffer(ctx.allocator, &shadow_uniform_buffer_info,
                                   &shadow_uniform_buffer_alloc_info, &shadow_uniform_buffer,
                                   &shadow_uniform_buffer_allocation, nullptr);
        res != VK_SUCCESS)
    {
        std::cerr << "Failed to create shadow uniform buffer, code: " << res << ".\n";
        return false;
    }
    if (auto res = vmaMapMemory(ctx.allocator, shadow_uniform_buffer_allocation,
                                (void **)&shadow_uniform_buffer_memory);
        res != VK_SUCCESS)
    {
        std::cerr << "Failed to map shadow uniform buffer memory, code: " << res << ".\n";
        return false;
    }

    for (uint32_t i{}; i < max_spot_shadows; ++i) {
        if (auto res = vmaCreateBuffer(ctx.allocator, &shadow_uniform_buffer_info,
                            &shadow_uniform_buffer_alloc_info, &spot_shadow_uniform_buffers[i],
                            &spot_shadow_uniform_allocations[i], nullptr);
            res != VK_SUCCESS)
        {
            std::cerr << "Failed to create spot shadow uniform buffer, code: " << res << ".\n";
            return false;
        }
        if (auto res = vmaMapMemory(ctx.allocator, spot_shadow_uniform_allocations[i],
                         (void **)&spot_shadow_uniform_memories[i]);
            res != VK_SUCCESS)
        {
            std::cerr << "Failed to map spot shadow uniform buffer memory, code: " << res << ".\n";
            return false;
        }
    }

    const VkFormat shadow_depth_candidates[] = {
        VK_FORMAT_D32_SFLOAT,
        VK_FORMAT_D32_SFLOAT_S8_UINT,
        VK_FORMAT_D24_UNORM_S8_UINT,
    };
    shadow.depth_image_format = VK_FORMAT_UNDEFINED;
    for (const auto format : shadow_depth_candidates) {
        VkFormatProperties properties{};
        vkGetPhysicalDeviceFormatProperties(ctx.physical_device, format, &properties);
        if (properties.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT) {
            shadow.depth_image_format = format;
            break;
        }
    }
    if (shadow.depth_image_format == VK_FORMAT_UNDEFINED) {
        std::cerr << "Failed to find supported depth image format for shadow map.\n";
        return false;
    }
    shadow.depth_aspect_mask = VK_IMAGE_ASPECT_DEPTH_BIT;
    if (shadow.depth_image_format == VK_FORMAT_D32_SFLOAT_S8_UINT ||
        shadow.depth_image_format == VK_FORMAT_D24_UNORM_S8_UINT)
    {
        shadow.depth_aspect_mask |= VK_IMAGE_ASPECT_STENCIL_BIT;
    }

    const VkImageCreateInfo shadow_depth_info = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType = VK_IMAGE_TYPE_2D,
        .format = shadow.depth_image_format,
        .extent = { shadow_map_size, shadow_map_size, 1 },
        .mipLevels = 1,
        .arrayLayers = 1,
        .samples = VK_SAMPLE_COUNT_1_BIT,
        .tiling = VK_IMAGE_TILING_OPTIMAL,
        .usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    const VmaAllocationCreateInfo shadow_depth_alloc_info = {
        .usage = VMA_MEMORY_USAGE_AUTO,
    };
    if (auto res = vmaCreateImage(ctx.allocator, &shadow_depth_info, &shadow_depth_alloc_info,
                                  &shadow.depth_image, &shadow.depth_image_allocation, nullptr);
        res != VK_SUCCESS)
    {
        std::cerr << "Failed to create shadow map depth image, code: " << res << ".\n";
        return false;
    }

    const VkImageViewCreateInfo shadow_depth_view_info = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image = shadow.depth_image,
        .viewType = VK_IMAGE_VIEW_TYPE_2D,
        .format = shadow.depth_image_format,
        .subresourceRange = {
            .aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT,
            .baseMipLevel = 0,
            .levelCount = 1,
            .baseArrayLayer = 0,
            .layerCount = 1,
        },
    };
    if (auto res = vkCreateImageView(ctx.device, &shadow_depth_view_info, nullptr,
                                     &shadow.depth_image_view);
        res != VK_SUCCESS)
    {
        std::cerr << "Failed to create shadow map depth image view, code: " << res << ".\n";
        return false;
    }

    spot_shadow.depth_image_format = shadow.depth_image_format;
    spot_shadow.depth_aspect_mask = shadow.depth_aspect_mask;

    VkImageCreateInfo spot_shadow_depth_info = shadow_depth_info;
    spot_shadow_depth_info.arrayLayers = max_spot_shadows;

    if (auto res =
            vmaCreateImage(ctx.allocator, &spot_shadow_depth_info, &shadow_depth_alloc_info,
                           &spot_shadow.depth_image, &spot_shadow.depth_image_allocation, nullptr);
        res != VK_SUCCESS)
    {
        std::cerr << "Failed to create spot shadow map depth image, code: " << res << ".\n";
        return false;
    }

    const VkImageViewCreateInfo spot_shadow_array_view_info = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image = spot_shadow.depth_image,
        .viewType = VK_IMAGE_VIEW_TYPE_2D_ARRAY,
        .format = spot_shadow.depth_image_format,
        .subresourceRange = {
            .aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT,
            .levelCount = 1,
            .baseArrayLayer = 0,
            .layerCount = max_spot_shadows,
        },
    };
    if (auto res = vkCreateImageView(ctx.device, &spot_shadow_array_view_info, nullptr,
                                     &spot_shadow.depth_image_view);
        res != VK_SUCCESS)
    {
        std::cerr << "Failed to create spot shadow map depth image view, code: " << res << ".\n";
        return false;
    }

    spot_shadow.layer_views.resize(max_spot_shadows);
    for (uint32_t i = 0; i < max_spot_shadows; ++i) {
        VkImageViewCreateInfo layer_view_info = spot_shadow_array_view_info;
        layer_view_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
        layer_view_info.subresourceRange.baseArrayLayer = i;
        layer_view_info.subresourceRange.layerCount = 1;
        if (auto res = vkCreateImageView(ctx.device, &layer_view_info, nullptr,
                              &spot_shadow.layer_views[i]);
            res != VK_SUCCESS) {
            std::cerr << "Failed to create spot shadow image view, code: " << res << ".\n";
            return false;
        }
    }

    const VkSamplerCreateInfo shadow_sampler_info = {
        .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter = VK_FILTER_LINEAR,
        .minFilter = VK_FILTER_LINEAR,
        .mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST,
        .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,
        .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,
        .addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .compareEnable = VK_TRUE,
        .compareOp = VK_COMPARE_OP_LESS,
        .borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE,
    };
    if (auto res = vkCreateSampler(ctx.device, &shadow_sampler_info, nullptr, &shadow_sampler);
        res != VK_SUCCESS)
    {
        std::cerr << "Failed to create shadow map sampler, code: " << res << ".\n";
        return false;
    }

    gpu_textures.resize(src_textures.size());

    const VkBufferCreateInfo staging_buffer_info = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = 128 * 1024 * 1024,
        .usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
    };

    const VmaAllocationCreateInfo staging_buffer_allocation_info = {
        .flags = VMA_ALLOCATION_CREATE_MAPPED_BIT |
                 VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT,
        .usage = VMA_MEMORY_USAGE_AUTO,
    };

    if (vmaCreateBuffer(ctx.allocator, &staging_buffer_info, &staging_buffer_allocation_info,
                        &vk_buffer_staging, &vk_buffer_staging_allocation, nullptr) != VK_SUCCESS)
    {
        std::cerr << "Failed to create and allocate Vulkan staging buffer\n";
        return false;
    }

    if (vmaMapMemory(ctx.allocator, vk_buffer_staging_allocation,
                     (void **)&vk_buffer_staging_memory) != VK_SUCCESS)
    {
        std::cerr << "Failed to map staging buffer memory\n";
        return false;
    }

    for (size_t i = 0; i < src_textures.size(); ++i) {
        const auto &texture = src_textures[i];
        auto &gpu_tex = gpu_textures[i];

        VkDeviceSize image_data_size = texture.get_width() * texture.get_height() * 4;

        vk_buffer_staging_offset = (vk_buffer_staging_offset + 3) & ~3;

        gpu_tex.staging_offset = vk_buffer_staging_offset;

        memcpy(vk_buffer_staging_memory + vk_buffer_staging_offset, texture.get_pixels().data(),
               image_data_size);

        vk_buffer_staging_offset += image_data_size;

        VkImageCreateInfo image_info = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
            .imageType = VK_IMAGE_TYPE_2D,
            .format = VK_FORMAT_B8G8R8A8_SRGB,
            .extent = {
                .width = texture.get_width(),
                .height = texture.get_height(),
                .depth = 1,
            },
            .mipLevels = 1,
            .arrayLayers = 1,
            .samples = VK_SAMPLE_COUNT_1_BIT,
            .tiling = VK_IMAGE_TILING_OPTIMAL,
            .usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT |
                    VK_IMAGE_USAGE_SAMPLED_BIT,
            .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
            .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
        };

        VmaAllocationCreateInfo image_allocation_info = {
            .usage = VMA_MEMORY_USAGE_GPU_ONLY,
        };

        VmaAllocationInfo image_allocation_result = {};

        if (vmaCreateImage(ctx.allocator, &image_info, &image_allocation_info,
                           /* VkImage */ &gpu_tex.image, &gpu_tex.allocation,
                           &image_allocation_result) != VK_SUCCESS)
        {
            std::cerr << "Failed to create and allocate Vulkan image\n";
            return false;
        }
        VkImageViewCreateInfo image_view_info{
            .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
            .image = gpu_tex.image,
            .viewType = VK_IMAGE_VIEW_TYPE_2D,
            .format = VK_FORMAT_B8G8R8A8_SRGB,
            .subresourceRange = {
                .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                .baseMipLevel = 0,
                .levelCount = 1,
                .baseArrayLayer = 0,
                .layerCount = 1,
            },
        };

        if (vkCreateImageView(ctx.device, &image_view_info, nullptr, &gpu_tex.view) != VK_SUCCESS) {
            std::cerr << "Failed to create Vulkan image view\n";
            return false;
        }

        VkSamplerCreateInfo image_sampler_info = {
            .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
            .magFilter = VK_FILTER_LINEAR,
            .minFilter = VK_FILTER_LINEAR,
            .mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST,
            .addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT,
            .addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT,
        };

        if (vkCreateSampler(ctx.device, &image_sampler_info, nullptr, &gpu_tex.sampler) !=
            VK_SUCCESS)
        {
            std::cerr << "Failed to create Vulkan image sampler\n";
            return false;
        }
    }

    VkCommandPoolCreateInfo command_pool_info = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .queueFamilyIndex = ctx.graphics_queue_index,
    };

    VkCommandPool vk_command_pool = VK_NULL_HANDLE;

    if (vkCreateCommandPool(ctx.device, &command_pool_info, nullptr, &vk_command_pool) !=
        VK_SUCCESS)
    {
        std::cerr << "Failed to create Vulkan command pool\n";
        return false;
    }

    VkCommandBufferAllocateInfo command_buffer_info = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .commandPool = vk_command_pool,
        .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = 1,
    };

    VkCommandBuffer oneshot_command_buffer = VK_NULL_HANDLE;

    if (vkAllocateCommandBuffers(ctx.device, &command_buffer_info, &oneshot_command_buffer) !=
        VK_SUCCESS)
    {
        std::cerr << "Failed to allocate Vulkan command buffer from pool\n";
        return false;
    }

    VkCommandBufferBeginInfo oneshot_begin = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
    };

    if (vkBeginCommandBuffer(oneshot_command_buffer, &oneshot_begin) != VK_SUCCESS) {
        std::cerr << "Failed to begin recording of a one-shot command buffer\n";
        return false;
    }

    for (size_t i = 0; i < src_textures.size(); ++i) {
        const auto &src_tex = src_textures[i];
        const auto &gpu_tex = gpu_textures[i];

        VkImageMemoryBarrier undef_to_transfer = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
            .srcAccessMask = 0,
            .dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
            .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
            .newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .image = gpu_tex.image,
            .subresourceRange = {
                .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                .baseMipLevel = 0,
                .levelCount = 1,
                .baseArrayLayer = 0,
                .layerCount = 1,
            },
        };

        vkCmdPipelineBarrier(oneshot_command_buffer,
                             /* srcStageMask = */ VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                             /* dstStageMask = */ VK_PIPELINE_STAGE_TRANSFER_BIT,
                             /* dependencyFlags = */ 0,
                             /* VkMemoryBarrier[] */ 0, nullptr,
                             /* VkBuferMemoryBarrier[] */ 0, nullptr,
                             /* VkImageMemoryBarrier */ 1, &undef_to_transfer);

        VkBufferImageCopy image_copy_region = {
            .bufferOffset = gpu_tex.staging_offset,
            .bufferRowLength = 0,
            .bufferImageHeight = 0,
            .imageSubresource = {
                .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                .mipLevel = 0,
                .baseArrayLayer = 0,
                .layerCount = 1,
            },
            .imageOffset = { 0, 0, 0 },
            .imageExtent = { (uint32_t)src_tex.get_width(), (uint32_t)src_tex.get_height(), 1, },
        };

        vkCmdCopyBufferToImage(oneshot_command_buffer, vk_buffer_staging, gpu_tex.image,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &image_copy_region);

        VkImageMemoryBarrier transfer_to_sampled = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
            .srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
            .dstAccessMask = VK_ACCESS_SHADER_READ_BIT,
            .oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            .newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
            .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .image = gpu_tex.image,
            .subresourceRange = {
                .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                .baseMipLevel = 0,
                .levelCount = 1,
                .baseArrayLayer = 0,
                .layerCount = 1,
            },
        };

        vkCmdPipelineBarrier(oneshot_command_buffer, VK_PIPELINE_STAGE_TRANSFER_BIT,
                             VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, nullptr, 0, nullptr, 1,
                             &transfer_to_sampled);
    }

    const VkDeviceSize vertices_offset = vk_buffer_staging_offset;

    memcpy(vk_buffer_staging_memory + vk_buffer_staging_offset, vertices, vertices_size);

    vk_buffer_staging_offset += vertices_size;

    const VkBufferCopy vertex_buffer_copy = {
        .srcOffset = vertices_offset,
        .dstOffset = 0,
        .size = vertices_size,
    };
    vkCmdCopyBuffer(oneshot_command_buffer, vk_buffer_staging, vk_vertex_buffer, 1,
                    &vertex_buffer_copy);

    const VkDeviceSize indices_offset = vk_buffer_staging_offset;

    memcpy(vk_buffer_staging_memory + vk_buffer_staging_offset, indices, indices_size);

    vk_buffer_staging_offset += indices_size;

    const VkBufferCopy index_buffer_copy = {
        .srcOffset = indices_offset,
        .dstOffset = 0,
        .size = indices_size,
    };
    vkCmdCopyBuffer(oneshot_command_buffer, vk_buffer_staging, vk_index_buffer, 1,
                    &index_buffer_copy);

    vkEndCommandBuffer(oneshot_command_buffer);

    VkFence oneshot_fence = VK_NULL_HANDLE;
    VkFenceCreateInfo oneshot_fence_info = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };

    if (vkCreateFence(ctx.device, &oneshot_fence_info, nullptr, &oneshot_fence) != VK_SUCCESS) {
        std::cerr << "Failed to create Vulkan one-shot buffer submit fence\n";
        return false;
    }

    VkSubmitInfo oneshot_submit_info = {
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .commandBufferCount = 1,
        .pCommandBuffers = &oneshot_command_buffer,
    };

    vkQueueSubmit(ctx.graphics_queue, 1, &oneshot_submit_info, oneshot_fence);
    vkWaitForFences(ctx.device, 1, &oneshot_fence, VK_TRUE, UINT64_MAX);

    vkDestroyFence(ctx.device, oneshot_fence, nullptr);
    vkDestroyCommandPool(ctx.device, vk_command_pool, nullptr);
    vmaUnmapMemory(ctx.allocator, vk_buffer_staging_allocation);
    vmaDestroyBuffer(ctx.allocator, vk_buffer_staging, vk_buffer_staging_allocation);

    const VkDescriptorSetAllocateInfo scene_set_alloc_info{
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
        .descriptorPool = descriptor_pool,
        .descriptorSetCount = 1,
        .pSetLayouts = &scene_descriptor_set_layout
    };
    if (auto res =
            vkAllocateDescriptorSets(ctx.device, &scene_set_alloc_info, &scene_descriptor_set);
        res != VK_SUCCESS)
    {
        std::cerr << "Failed to allocate scene descriptor set, code: Res=" << res << ".\n";
        return false;
    };
    const VkDescriptorBufferInfo scene_buffer_info{ .buffer = scene_uniform_buffer,
                                                    .offset = 0,
                                                    .range = sizeof(SceneUniform) };
    const VkDescriptorBufferInfo point_lights_buffer_descriptor_info{
        .buffer = point_lights_buffer,
        .offset = 0,
        .range = sizeof(PointLightData) * std::max(size_t(1), scene.point_lights.size()),
    };
    const VkDescriptorBufferInfo spot_lights_buffer_descriptor_info{
        .buffer = spot_lights_buffer,
        .offset = 0,
        .range = sizeof(SpotLightData) * std::max(size_t(1), scene.spot_lights.size()),
    };

    std::vector<VkDescriptorImageInfo> image_infos(gpu_textures.size());
    for (size_t i = 0; i < gpu_textures.size(); ++i) {
        image_infos[i] = {
            .sampler = gpu_textures[i].sampler,
            .imageView = gpu_textures[i].view,
            .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        };
    }

    const VkDescriptorImageInfo shadow_image_info = {
        .sampler = shadow_sampler,
        .imageView = shadow.depth_image_view,
        .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
    };

    const VkDescriptorImageInfo spot_shadow_image_info = {
        .sampler = shadow_sampler,
        .imageView = spot_shadow.depth_image_view,
        .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
    };

    const VkWriteDescriptorSet scene_descriptor_writes[] = {
        {
            .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet = scene_descriptor_set,
            .dstBinding = 0,
            .descriptorCount = 1,
            .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
            .pBufferInfo = &scene_buffer_info,
        },
        {
            .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet = scene_descriptor_set,
            .dstBinding = 1,
            .descriptorCount = 1,
            .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
            .pBufferInfo = &point_lights_buffer_descriptor_info,
        },
        {
            .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet = scene_descriptor_set,
            .dstBinding = 2,
            .descriptorCount = 1,
            .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
            .pBufferInfo = &spot_lights_buffer_descriptor_info,
        },
        {
            .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet = scene_descriptor_set,
            .dstBinding = 3,
            .dstArrayElement = 0,
            .descriptorCount = static_cast<uint32_t>(gpu_textures.size()),
            .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
            .pImageInfo = image_infos.data(),
        },
        {
            .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet = scene_descriptor_set,
            .dstBinding = 4,
            .descriptorCount = 1,
            .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
            .pImageInfo = &shadow_image_info,
        },
        {
            .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet = scene_descriptor_set,
            .dstBinding = 5,
            .descriptorCount = 1,
            .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
            .pImageInfo = &spot_shadow_image_info,
        },
    };
    vkUpdateDescriptorSets(ctx.device, std::size(scene_descriptor_writes), scene_descriptor_writes,
                           0, nullptr);

    const VkDescriptorSetAllocateInfo shadow_set_alloc_info{
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
        .descriptorPool = descriptor_pool,
        .descriptorSetCount = 1,
        .pSetLayouts = &scene_descriptor_set_layout,
    };
    if (auto res =
            vkAllocateDescriptorSets(ctx.device, &shadow_set_alloc_info, &shadow_descriptor_set);
        res != VK_SUCCESS)
    {
        std::cerr << "Failed to allocate shadow descriptor set, code: " << res << ".\n";
        return false;
    }
    const VkDescriptorBufferInfo shadow_buffer_info{
        .buffer = shadow_uniform_buffer,
        .offset = 0,
        .range = sizeof(ShadowUniform),
    };
    const VkWriteDescriptorSet shadow_descriptor_write{
        .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .dstSet = shadow_descriptor_set,
        .dstBinding = 0,
        .descriptorCount = 1,
        .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
        .pBufferInfo = &shadow_buffer_info,
    };
    vkUpdateDescriptorSets(ctx.device, 1, &shadow_descriptor_write, 0, nullptr);

    for (uint32_t i{}; i < max_spot_shadows; ++i) {
        if (auto res = vkAllocateDescriptorSets(ctx.device, &shadow_set_alloc_info,
                                     &spot_shadow_descriptor_sets[i]);
            res != VK_SUCCESS)
        {
            std::cerr << "Failed to allocate spot shadow descriptor set, code: " << res << ".\n";
            return false;
        }
        const VkDescriptorBufferInfo spot_shadow_buffer_info{
            .buffer = spot_shadow_uniform_buffers[i],
            .offset = 0,
            .range = sizeof(ShadowUniform),
        };
        const VkWriteDescriptorSet spot_shadow_descriptor_write{
            .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet = spot_shadow_descriptor_sets[i],
            .dstBinding = 0,
            .descriptorCount = 1,
            .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
            .pBufferInfo = &spot_shadow_buffer_info,
        };
        vkUpdateDescriptorSets(ctx.device, 1, &spot_shadow_descriptor_write, 0, nullptr);
    }

    const VkDescriptorSetAllocateInfo model_set_alloc_info{
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
        .descriptorPool = descriptor_pool,
        .descriptorSetCount = 1,
        .pSetLayouts = &model_descriptor_set_layout
    };
    if (auto res =
            vkAllocateDescriptorSets(ctx.device, &model_set_alloc_info, &vk_descriptor_set_model);
        res != VK_SUCCESS)
    {
        std::cerr << "Failed to allocate model descriptor sets, code: " << res << ".\n";
        return false;
    };
    const VkDescriptorBufferInfo model_uniform_buffer_descriptor_info{
        .buffer = model_uniforms_buffer,
        .offset = 0,
        .range = sizeof(ModelUniform),
    };
    const VkWriteDescriptorSet model_descriptor_writes[] = {
        {
            .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet = vk_descriptor_set_model,
            .dstBinding = 0,
            .descriptorCount = 1,
            .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC,
            .pBufferInfo = &model_uniform_buffer_descriptor_info,
        },
    };
    vkUpdateDescriptorSets(ctx.device, std::size(model_descriptor_writes), model_descriptor_writes,
                           0, nullptr);

    VkGraphicsPipelineCreateInfo pipelineInfo{
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .stageCount = 2,
        .pStages = stage_infos,
        .pVertexInputState = &vertex_input_state_info,
        .pInputAssemblyState = &assembly_state_info,
        .pViewportState = &viewport_info,
        .pRasterizationState = &raster_info,
        .pMultisampleState = &sample_info,
        .pDepthStencilState = &depth_info,
        .pColorBlendState = &blend_info,
        .pDynamicState = &dynamic_state,
        .layout = pipeline_layout,
        .renderPass = ctx.render_pass,
        .subpass = 0,
    };
    if (auto res = vkCreateGraphicsPipelines(ctx.device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr,
                                             &vk_pipeline);
        res != VK_SUCCESS)
    {
        std::cerr << "Failed to create graphics pipeline, code: " << res << ".\n";
        return false;
    }
    vkDestroyShaderModule(ctx.device, vk_vertex_shader, nullptr);
    vkDestroyShaderModule(ctx.device, vk_frag_shader, nullptr);

    VkShaderModule shadow_vertex_shader =
        loadShaderModule(SHADOW_VERT_SHADER_FILENAME, ctx.device);
    if (shadow_vertex_shader == VK_NULL_HANDLE) {
        std::cerr << "Failed to load shader module " << SHADOW_VERT_SHADER_FILENAME << ".\n";
        return false;
    }

    const VkPipelineShaderStageCreateInfo shadow_stage_infos[] = {
        {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .stage = VK_SHADER_STAGE_VERTEX_BIT,
            .module = shadow_vertex_shader,
            .pName = "main",
        },
    };

    const VkVertexInputBindingDescription shadow_buffer_binding = {
        .binding = 0,
        .stride = sizeof(Vertex),
        .inputRate = VK_VERTEX_INPUT_RATE_VERTEX,
    };

    const VkVertexInputAttributeDescription shadow_attributes[] = {
        {
            .location = 0,
            .binding = 0,
            .format = VK_FORMAT_R32G32B32_SFLOAT,
            .offset = offsetof(Vertex, pos),
        },
    };

    const VkPipelineVertexInputStateCreateInfo shadow_input_state_info = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
        .vertexBindingDescriptionCount = 1,
        .pVertexBindingDescriptions = &shadow_buffer_binding,
        .vertexAttributeDescriptionCount = std::size(shadow_attributes),
        .pVertexAttributeDescriptions = shadow_attributes,
    };

    const VkPipelineRasterizationStateCreateInfo shadow_raster_info = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
        .polygonMode = VK_POLYGON_MODE_FILL,
        .cullMode = VK_CULL_MODE_BACK_BIT,
        .frontFace = VK_FRONT_FACE_CLOCKWISE,
        .depthBiasEnable = VK_TRUE,
        .lineWidth = 1.0f,
    };

    const VkPipelineDepthStencilStateCreateInfo shadow_depth_stencil_info = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
        .depthTestEnable = VK_TRUE,
        .depthWriteEnable = VK_TRUE,
        .depthCompareOp = VK_COMPARE_OP_LESS,
    };

    const VkPipelineColorBlendStateCreateInfo shadow_blend_info = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
    };

    const VkDynamicState shadow_dyn_states[] = {
        VK_DYNAMIC_STATE_VIEWPORT,
        VK_DYNAMIC_STATE_SCISSOR,
        VK_DYNAMIC_STATE_DEPTH_BIAS,
    };

    const VkPipelineDynamicStateCreateInfo shadow_dyn_state_info = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
        .dynamicStateCount = std::size(shadow_dyn_states),
        .pDynamicStates = shadow_dyn_states,
    };

    const VkPipelineRenderingCreateInfo shadow_format_info = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
        .depthAttachmentFormat = shadow.depth_image_format,
    };

    const VkGraphicsPipelineCreateInfo shadow_pipeline_info = {
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .pNext = &shadow_format_info,
        .stageCount = std::size(shadow_stage_infos),
        .pStages = shadow_stage_infos,
        .pVertexInputState = &shadow_input_state_info,
        .pInputAssemblyState = &assembly_state_info,
        .pViewportState = &viewport_info,
        .pRasterizationState = &shadow_raster_info,
        .pMultisampleState = &sample_info,
        .pDepthStencilState = &shadow_depth_stencil_info,
        .pColorBlendState = &shadow_blend_info,
        .pDynamicState = &shadow_dyn_state_info,
        .layout = pipeline_layout,
    };

    if (auto res = vkCreateGraphicsPipelines(ctx.device, nullptr, 1, &shadow_pipeline_info,
                                             nullptr, &shadow_pipeline);
        res != VK_SUCCESS)
    {
        std::cerr << "Failed to create shadow graphics pipeline, code: " << res << ".\n";
        vkDestroyShaderModule(ctx.device, shadow_vertex_shader, nullptr);
        return false;
    }
    vkDestroyShaderModule(ctx.device, shadow_vertex_shader, nullptr);
    return true;
}

void shutdown() {
    auto &ctx = graphics::internal::context;
    vkQueueWaitIdle(ctx.graphics_queue);
    vkDestroyPipeline(ctx.device, shadow_pipeline, nullptr);
    vkDestroyPipeline(ctx.device, vk_pipeline, nullptr);
    vkDestroyPipelineLayout(ctx.device, pipeline_layout, nullptr);
    vkDestroyDescriptorSetLayout(ctx.device, scene_descriptor_set_layout, nullptr);
    vkDestroyDescriptorSetLayout(ctx.device, model_descriptor_set_layout, nullptr);
    vkDestroyDescriptorPool(ctx.device, descriptor_pool, nullptr);
    vkDestroySampler(ctx.device, shadow_sampler, nullptr);
    vkDestroyImageView(ctx.device, shadow.depth_image_view, nullptr);
    vmaDestroyImage(ctx.allocator, shadow.depth_image, shadow.depth_image_allocation);
    vkDestroyImageView(ctx.device, spot_shadow.depth_image_view, nullptr);
    vmaDestroyImage(ctx.allocator, spot_shadow.depth_image, spot_shadow.depth_image_allocation);
    for (auto &texture : gpu_textures) {
        vkDestroySampler(ctx.device, texture.sampler, nullptr);
        vkDestroyImageView(ctx.device, texture.view, nullptr);
        vmaDestroyImage(ctx.allocator, texture.image, texture.allocation);
    }
    gpu_textures.clear();
    vmaDestroyBuffer(ctx.allocator, vk_vertex_buffer, vk_vertex_buffer_allocation);
    vmaDestroyBuffer(ctx.allocator, vk_index_buffer, vk_index_buffer_allocation);
    vmaUnmapMemory(ctx.allocator, shadow_uniform_buffer_allocation);
    vmaDestroyBuffer(ctx.allocator, shadow_uniform_buffer, shadow_uniform_buffer_allocation);
    for (auto view : spot_shadow.layer_views) {
        vkDestroyImageView(ctx.device, view, nullptr);
    }
    spot_shadow.layer_views.clear();
    for (uint32_t i{}; i < max_spot_shadows; ++i) {
        vmaUnmapMemory(ctx.allocator, spot_shadow_uniform_allocations[i]);
        vmaDestroyBuffer(ctx.allocator, spot_shadow_uniform_buffers[i],
                         spot_shadow_uniform_allocations[i]);
    }
    vmaUnmapMemory(ctx.allocator, scene_uniform_buffer_allocation);
    vmaDestroyBuffer(ctx.allocator, scene_uniform_buffer, scene_uniform_buffer_allocation);
    vmaUnmapMemory(ctx.allocator, model_uniforms_buffer_allocation);
    vmaDestroyBuffer(ctx.allocator, model_uniforms_buffer, model_uniforms_buffer_allocation);
    vmaUnmapMemory(ctx.allocator, point_lights_buffer_allocation);
    vmaDestroyBuffer(ctx.allocator, point_lights_buffer, point_lights_buffer_allocation);
    vmaUnmapMemory(ctx.allocator, spot_lights_buffer_allocation);
    vmaDestroyBuffer(ctx.allocator, spot_lights_buffer, spot_lights_buffer_allocation);
}

void update([[maybe_unused]] double time) {
    auto &ctx = graphics::internal::context;
    static double last_time{};
    const double delta_time = time - last_time;
    last_time = time;

    scene.time = time;

    int current_proj_type = static_cast<int>(scene.projection_type);
    ImGui::Begin("Control panel");
    if (ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::TextUnformatted("Projection");
        ImGui::SameLine();
        ImGui::RadioButton("Perspective", &current_proj_type,
                           static_cast<int>(ProjectionType::PERSPECTIVE));
        ImGui::SameLine();
        ImGui::RadioButton("Orthographic", &current_proj_type,
                           static_cast<int>(ProjectionType::ORTHOGRAPHIC));
        ImGui::DragFloat3("Position X|Y|Z##Camera", &scene.camera.position.x, 0.05f);
        ImGui::DragFloat3("Rotation X|Y|Z##Camera", &scene.camera.rotation.x, 0.05f, -3.14f, 3.14f);
        ImGui::DragFloat3("Scale X|Y|Z", &scene.camera.scale.x, 0.05f, 0.0f, 10.0f);
        ImGui::SliderFloat("FovDeg", &scene.fov_deg, 10.0f, 130.0f);
        ImGui::SliderFloat("Near", &scene.view_near, 0.1f, 100.0f);
        ImGui::SliderFloat("Far", &scene.view_far, 0.1f, 100.0f);
        ImGui::SliderFloat("View size", &scene.view_size, 0.1f, 5.0f);
    }
    scene.projection_type = static_cast<ProjectionType>(current_proj_type);
    if (ImGui::CollapsingHeader("Ambient Light", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::ColorEdit3("Color##Ambient", &scene.ambient_light.x);
        ImGui::SliderFloat("Intensity##Ambient", &scene.ambient_light.w, 0.0f, 2.0f, "%.2f");
    }
    if (ImGui::CollapsingHeader("Directional Light", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::DragFloat3("Rotation X|Y|Z##DirLight", &scene.directional_light.rotation.x, 0.05f,
                          -3.14f, 3.14f);
        ImGui::ColorEdit3("Color##DirLight", &scene.directional_light.color_and_intensity.x);
        ImGui::SliderFloat("Intensity##DirLight", &scene.directional_light.color_and_intensity.w,
                           0.0f, 100.0f, "%.1f");
    }
    if (ImGui::CollapsingHeader("Shadow Mapping", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::SliderFloat("Sun Ortho Size##Shadow", &shadow_settings.ortho_size, 5.0f, 100.0f,
                           "%.1f");
        ImGui::SliderFloat("Depth Bias##Shadow", &shadow_settings.depth_bias_slope, 0.0f,
                           10.0f, "%.2f");
    }
    if (ImGui::CollapsingHeader("Point Lights", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Checkbox("Visible##PointLights", &scene.point_lights_visible);
        int id{};
        size_t i{};
        while (i < scene.point_lights.size()) {
            ImGui::PushID(id);
            ++id;
            auto &obj = scene.point_lights[i];
            const char *display_name = obj.name.empty() ? "Point light" : obj.name.c_str();
            std::string header_title = std::format("{} (ID: {})", display_name, id);
            if (ImGui::CollapsingHeader(header_title.c_str(), ImGuiTreeNodeFlags_DefaultOpen)) {
                ImGui::DragFloat3("Position X|Y|Z ", &obj.position.x, 0.05f);
                ImGui::ColorEdit3("Color", &obj.color_and_intensity.x);
                ImGui::SliderFloat("Intensity", &obj.color_and_intensity.w, 0.0f, 100.0f, "%.1f");
                if (ImGui::Button("Remove")) {
                    scene.point_lights.erase(scene.point_lights.begin() + i);
                } else {
                    ++i;
                }
            }
            ImGui::PopID();
        }
        if (ImGui::Button("Add point light")) {
            scene.point_lights.push_back(PointLight());
            scene.point_lights.back().position = glm::vec3(0.0f, -3.0f, -5.0f);
        }
    }
    if (ImGui::CollapsingHeader("Spot Lights", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Checkbox("Visible##SpotLights", &scene.spot_lights_visible);
        ImGui::DragFloat("Cone size", &scene.spot_light_cone_size, 0.05f, 0.0f, 1.0f);
        int id = 300;
        size_t i{};
        while (i < scene.spot_lights.size()) {
            ImGui::PushID(id);
            ++id;
            auto &obj = scene.spot_lights[i];
            const char *display_name = obj.name.empty() ? "Spot light" : obj.name.c_str();
            std::string header_title = std::format("{} (ID: {})", display_name, id);
            if (ImGui::CollapsingHeader(header_title.c_str(), ImGuiTreeNodeFlags_DefaultOpen)) {
                ImGui::DragFloat3("Position X|Y|Z ", &obj.position.x, 0.05f);
                ImGui::DragFloat3("Rotation X|Y|Z", &obj.rotation.x, 0.05f, -3.14f, 3.14f);
                ImGui::ColorEdit3("Color", &obj.color_and_intensity.x);
                ImGui::SliderFloat("Intensity", &obj.color_and_intensity.w, 0.0f, 100.0f, "%.1f");
                if (ImGui::DragFloat("Inner angle", &obj.inner_angle, 0.05f, 0, 3.14f)) {
                    if (obj.outer_angle < obj.inner_angle) {
                        obj.outer_angle = obj.inner_angle;
                    }
                }
                if (ImGui::DragFloat("Outer angle", &obj.outer_angle, 0.05f, 0.0f, 3.14f)) {
                    if (obj.outer_angle < obj.inner_angle) {
                        obj.inner_angle = obj.outer_angle;
                    }
                }
                if (ImGui::Button("Remove")) {
                    scene.spot_lights.erase(scene.spot_lights.begin() + i);
                } else {
                    ++i;
                }
            }
            ImGui::PopID();
        }
        if (ImGui::Button("Add spot light")) {
            scene.spot_lights.push_back(SpotLight());
            scene.spot_lights.back().position = glm::vec3(-3.0f, -3.0f, -5.0f);
            scene.spot_lights.back().rotation = glm::vec3(0.0f, 0.0f, -math::PI / 4);
        }
    }
    if (ImGui::CollapsingHeader("Materials", ImGuiTreeNodeFlags_DefaultOpen)) {
        int id = 100;
        for (auto &material : scene.materials) {
            ImGui::PushID(id);
            ++id;
            const char *display_name = material.name.empty() ? "Unnamed" : material.name.c_str();
            std::string header_title = std::format("{} (ID: {})", display_name, id);
            if (ImGui::CollapsingHeader(header_title.c_str(), ImGuiTreeNodeFlags_DefaultOpen)) {
                ImGui::ColorEdit3("Albedo", &material.albedo.x);
                ImGui::ColorEdit3("Specular Color", &material.specular_color.x);
                ImGui::SliderFloat("Specular Factor", &material.specular_color.w, 1.0f, 128.0f,
                                   "%.1f");
                if (ImGui::BeginCombo("Albedo Texture",
                                      src_textures[material.texture_idx].get_name().c_str()))
                {
                    for (uint32_t i = 0; i < src_textures.size(); ++i) {
                        const bool is_selected = (material.texture_idx == i);
                        std::string item_name = src_textures[i].get_name().empty()
                                                    ? "Texture #" + std::to_string(i)
                                                    : src_textures[i].get_name();
                        if (ImGui::Selectable(item_name.c_str(), is_selected)) {
                            material.texture_idx = i;
                        }
                        if (is_selected) {
                            ImGui::SetItemDefaultFocus();
                        }
                    }
                    ImGui::EndCombo();
                }
                if (ImGui::BeginCombo(
                        "Specular Texture",
                        src_textures[material.specular_texture_idx].get_name().c_str()))
                {
                    for (uint32_t i = 0; i < src_textures.size(); ++i) {
                        const bool is_selected = (material.specular_texture_idx == i);
                        std::string item_name = src_textures[i].get_name().empty()
                                                    ? "Texture #" + std::to_string(i)
                                                    : src_textures[i].get_name();
                        if (ImGui::Selectable(item_name.c_str(), is_selected)) {
                            material.specular_texture_idx = i;
                        }
                        if (is_selected) {
                            ImGui::SetItemDefaultFocus();
                        }
                    }
                    ImGui::EndCombo();
                }
                ImGui::ColorEdit3("Emissive Color", &material.emissive_color.x);
                if (ImGui::BeginCombo(
                        "Emissive Texture",
                        src_textures[material.emissive_texture_idx].get_name().c_str()))
                {
                    for (uint32_t i = 0; i < src_textures.size(); ++i) {
                        const bool is_selected = (material.emissive_texture_idx == i);
                        std::string item_name = src_textures[i].get_name().empty()
                                                    ? "Texture #" + std::to_string(i)
                                                    : src_textures[i].get_name();
                        if (ImGui::Selectable(item_name.c_str(), is_selected)) {
                            material.emissive_texture_idx = i;
                        }
                        if (is_selected) {
                            ImGui::SetItemDefaultFocus();
                        }
                    }
                    ImGui::EndCombo();
                }
                ImGui::SliderFloat("Emissive Intensity", &material.emissive_color.w, 0.0f, 10.0f,
                                   "%.2f");
                ImGui::SliderFloat("Texture scale", &material.texture_scale, 0.1f, 100.0f, "%.1f");
            }
            ImGui::PopID();
        }
    }
    if (ImGui::CollapsingHeader("Non-trivial sampling", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Checkbox("Enable##Non-trivial_sampling", &scene.non_trivial_sampling_enable);
        if (ImGui::BeginCombo("Object",
                              scene.objects[scene.non_trivial_sampling_obj_id].name.c_str()))
        {
            for (uint32_t i = 0; i < scene.objects.size(); ++i) {
                const bool is_selected = (i == scene.non_trivial_sampling_obj_id);
                std::string item_name = scene.objects[i].name;
                if (ImGui::Selectable(item_name.c_str(), is_selected)) {
                    scene.non_trivial_sampling_obj_id = i;
                }
                if (is_selected) {
                    ImGui::SetItemDefaultFocus();
                }
            }
            ImGui::EndCombo();
        }
        ImGui::SliderFloat("Wave speed", &scene.wave_speed, 0.0f, 10.0f, "%.1f");
        ImGui::SliderFloat("Wave freq", &scene.wave_freq, 0.0f, 100.0f, "%.1f");
        ImGui::SliderFloat("Wave amplitude", &scene.wave_amp, 0.0f, 1.0f, "%.2f");
    }
    if (ImGui::CollapsingHeader("Objects", ImGuiTreeNodeFlags_DefaultOpen)) {
        int id = 0;
        for (auto &obj : scene.objects) {
            if (obj.special_type != 0) {
                continue;
            }
            ImGui::PushID(id);
            ++id;
            ImGui::Checkbox("Visible##Object", &obj.visible);
            const char *display_name = obj.name.empty() ? "Unnamed" : obj.name.c_str();
            std::string header_title = std::format("{} (ID: {})", display_name, id);
            if (ImGui::CollapsingHeader(header_title.c_str(), ImGuiTreeNodeFlags_DefaultOpen)) {
                if (ImGui::CollapsingHeader("Transformation", ImGuiTreeNodeFlags_DefaultOpen)) {
                    ImGui::DragFloat3("Position X|Y|Z", &obj.position.x, 0.05f);
                    ImGui::DragFloat3("Rotation X|Y|Z", &obj.rotation.x, 0.05f, -3.14f, 3.14f);
                    ImGui::DragFloat("Scale", &obj.scale_factor, 0.05f, 0.1f, 10.0f);
                }
                if (ImGui::CollapsingHeader("Animation", ImGuiTreeNodeFlags_DefaultOpen)) {
                    if (obj.animator.animation_enable) {
                        if (ImGui::Button("Disable")) {
                            obj.animator.animation_enable = false;
                        }
                    } else {
                        if (ImGui::Button("Enable")) {
                            obj.animator.animation_enable = true;
                        }
                    }
                    if (obj.animator.animation_running) {
                        if (ImGui::Button("Pause")) {
                            obj.animator.animation_running = false;
                        }
                    } else {
                        if (ImGui::Button("Start")) {
                            obj.animator.animation_running = true;
                        }
                    }
                    ImGui::SliderFloat3("Translation speed X|Y|Z",
                                        &obj.animator.animation.translation_speed.x, 0.0f, 5.0f);
                    ImGui::SliderFloat3("Rotation speed X|Y|Z",
                                        &obj.animator.animation.rotation_speed.x, 0.0f, 5.0f);
                    ImGui::SliderFloat3("Translation k X|Y|Z",
                                        &obj.animator.animation.translation_k.x, 0.0f, 5.0f);
                }
            }
            ImGui::PopID();
        }
    }
    ImGui::End();

    static uint32_t last_point_lights_count{};
    uint32_t current_point_lights_count = static_cast<uint32_t>(scene.point_lights.size());
    if ((current_point_lights_count != last_point_lights_count) && (current_point_lights_count > 0))
    {
        if (point_lights_buffer != VK_NULL_HANDLE) {
            vmaUnmapMemory(ctx.allocator, point_lights_buffer_allocation);
            vmaDestroyBuffer(ctx.allocator, point_lights_buffer, point_lights_buffer_allocation);
        }
        const VkBufferCreateInfo point_lights_buffer_info{
            .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
            .size = sizeof(PointLightData) * current_point_lights_count,
            .usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
            .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        };
        const VmaAllocationCreateInfo point_lights_buffer_alloc_info{
            .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT,
            .usage = VMA_MEMORY_USAGE_AUTO,
        };
        if (auto res = vmaCreateBuffer(ctx.allocator, &point_lights_buffer_info,
                                       &point_lights_buffer_alloc_info, &point_lights_buffer,
                                       &point_lights_buffer_allocation, nullptr);
            res != VK_SUCCESS)
        {
            std::cerr << "Failed to create point lights storage buffer, code: " << res << ".\n";
        };
        if (auto res = vmaMapMemory(ctx.allocator, point_lights_buffer_allocation,
                                    (void **)&point_lights_buffer_memory);
            res != VK_SUCCESS)
        {
            std::cerr << "Failed to map point lights storage buffer memory, code: " << res << ".\n";
        }

        const VkDescriptorBufferInfo point_lights_buffer_descriptor_info{
            .buffer = point_lights_buffer,
            .offset = 0,
            .range = sizeof(PointLightData) * current_point_lights_count,
        };
        const VkWriteDescriptorSet write{
            .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet = scene_descriptor_set,
            .dstBinding = 1,
            .descriptorCount = 1,
            .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
            .pBufferInfo = &point_lights_buffer_descriptor_info,
        };
        vkUpdateDescriptorSets(ctx.device, 1, &write, 0, nullptr);
        last_point_lights_count = current_point_lights_count;
    }

    static uint32_t last_spot_lights_count{};
    uint32_t current_spot_lights_count = static_cast<uint32_t>(scene.spot_lights.size());
    if ((current_spot_lights_count != last_spot_lights_count) && (current_spot_lights_count > 0)) {
        if (spot_lights_buffer != VK_NULL_HANDLE) {
            vmaUnmapMemory(ctx.allocator, spot_lights_buffer_allocation);
            vmaDestroyBuffer(ctx.allocator, spot_lights_buffer, spot_lights_buffer_allocation);
        }
        const VkBufferCreateInfo spot_lights_buffer_info{
            .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
            .size = sizeof(SpotLightData) * current_spot_lights_count,
            .usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
            .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        };
        const VmaAllocationCreateInfo spot_lights_buffer_alloc_info{
            .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT,
            .usage = VMA_MEMORY_USAGE_AUTO,
        };
        if (auto res = vmaCreateBuffer(ctx.allocator, &spot_lights_buffer_info,
                                       &spot_lights_buffer_alloc_info, &spot_lights_buffer,
                                       &spot_lights_buffer_allocation, nullptr);
            res != VK_SUCCESS)
        {
            std::cerr << "Failed to create spot lights storage buffer, code: " << res << ".\n";
        };
        if (auto res = vmaMapMemory(ctx.allocator, spot_lights_buffer_allocation,
                                    (void **)&spot_lights_buffer_memory);
            res != VK_SUCCESS)
        {
            std::cerr << "Failed to map spot lights storage buffer memory, code: " << res << ".\n";
        }

        const VkDescriptorBufferInfo spot_lights_buffer_descriptor_info{
            .buffer = spot_lights_buffer,
            .offset = 0,
            .range = sizeof(SpotLightData) * current_spot_lights_count,
        };
        const VkWriteDescriptorSet write{
            .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet = scene_descriptor_set,
            .dstBinding = 2,
            .descriptorCount = 1,
            .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
            .pBufferInfo = &spot_lights_buffer_descriptor_info,
        };
        vkUpdateDescriptorSets(ctx.device, 1, &write, 0, nullptr);
        last_spot_lights_count = current_spot_lights_count;
    }
    const auto aspect = static_cast<float>(ctx.swapchain_extent.width) /
                        static_cast<float>(ctx.swapchain_extent.height);
    const glm::mat4 view_mtrx = scene.camera.get_inverse_transform_matrix();
    const auto projection_mtrx = [&]() {
        glm::mat4 proj;
        switch (scene.projection_type) {
        case ProjectionType::PERSPECTIVE:
            proj = glm::perspective(glm::radians(scene.fov_deg), aspect, scene.view_near,
                                    scene.view_far);
            break;
        case ProjectionType::ORTHOGRAPHIC:
            proj = glm::ortho(-scene.view_size * aspect, scene.view_size * aspect, -scene.view_size,
                              scene.view_size, -10.0f, 10.0f);
            break;
        default:
            assert(false && "Unknown projection type.");
            return glm::mat4(1.0f);
        }
        return proj;
    }();
    const auto view_proj{ projection_mtrx * view_mtrx };
    const auto dir_light_rot_mtrx = scene.directional_light.get_rotation_matrix();
    const auto light_direction =
        glm::normalize(glm::vec3(dir_light_rot_mtrx * glm::vec4(scene.forward, 0.0f)));

    const float shadow_ortho_size = shadow_settings.ortho_size;
    constexpr float shadow_distance = 35.0f;
    constexpr float shadow_near = 0.1f;
    constexpr float shadow_far = 100.0f;
    const glm::vec3 shadow_target = scene.camera.position;
    const glm::vec3 shadow_light_pos = shadow_target - light_direction * shadow_distance;
    glm::vec3 shadow_up = glm::vec3(0.0f, -1.0f, 0.0f);
    if (std::abs(glm::dot(light_direction, shadow_up)) > 0.99f) {
        shadow_up = glm::vec3(0.0f, 0.0f, 1.0f);
    }
    const glm::mat4 shadow_view = glm::lookAt(shadow_light_pos, shadow_target, shadow_up);
    const glm::mat4 shadow_ortho =
        glm::ortho(-shadow_ortho_size, shadow_ortho_size, -shadow_ortho_size, shadow_ortho_size,
                   shadow_near, shadow_far);
    const glm::mat4 shadow_projection = shadow_ortho * shadow_view;

    if (shadow_uniform_buffer_memory) {
        shadow_uniform_buffer_memory->shadow_projection = shadow_projection;
    }
    if (scene_uniform_buffer_memory) {
        scene_uniform_buffer_memory->view_proj = view_proj;
        scene_uniform_buffer_memory->shadow_projection = shadow_projection;
        scene_uniform_buffer_memory->camera_pos = scene.camera.position;
        scene_uniform_buffer_memory->ambient_light = scene.ambient_light;
        scene_uniform_buffer_memory->directional_light_direction = light_direction;
        scene_uniform_buffer_memory->directional_light =
            scene.directional_light.color_and_intensity;
        scene_uniform_buffer_memory->point_lights_count =
            static_cast<int32_t>(scene.point_lights.size());
        scene_uniform_buffer_memory->spot_lights_count =
            static_cast<int32_t>(scene.spot_lights.size());
        scene_uniform_buffer_memory->cone_len = scene.spot_light_cone_size;
        scene_uniform_buffer_memory->shadow_spots = max_spot_shadows;
    }
    const float time_f{ static_cast<float>(time) };
    for (size_t i{}; i < scene.objects.size(); ++i) {
        auto &obj = scene.objects[i];
        const auto &material = scene.materials[obj.material_id];
        obj.animator.update(delta_time);
        const auto model_mtrx = obj.get_transform_matrix();
        if (model_uniforms_buffer_memory) {
            auto *uniform_buffer_data_ptr = reinterpret_cast<ModelUniform *>(
                model_uniforms_buffer_memory + (i * vk_buffer_model_uniforms_sizeof));
            uniform_buffer_data_ptr->model = model_mtrx;
            uniform_buffer_data_ptr->albedo = material.albedo;
            uniform_buffer_data_ptr->specular_color = material.specular_color;
            uniform_buffer_data_ptr->emissive_color = material.emissive_color;
            uniform_buffer_data_ptr->special_type = obj.special_type;
            uniform_buffer_data_ptr->texture_idx = scene.materials[obj.material_id].texture_idx;
            uniform_buffer_data_ptr->specular_texture_idx =
                scene.materials[obj.material_id].specular_texture_idx;
            uniform_buffer_data_ptr->emissive_texture_idx =
                scene.materials[obj.material_id].emissive_texture_idx;
            uniform_buffer_data_ptr->obj_id = i;
            uniform_buffer_data_ptr->texture_scale = material.texture_scale;
        }
    }
    if (point_lights_buffer_memory) {
        for (size_t i{}; i < std::min(scene.point_lights.size(), scene.MAX_LIGHTS); ++i) {
            const auto &p_light = scene.point_lights[i];
            auto *buffer_p_light_ptr = point_lights_buffer_memory + i;
            buffer_p_light_ptr->color_and_intensity = p_light.color_and_intensity;
            buffer_p_light_ptr->position = p_light.position;
        }
    }
    if (spot_lights_buffer_memory) {
        for (size_t i{}; i < std::min(scene.spot_lights.size(), scene.MAX_LIGHTS); ++i) {
            const auto &s_light = scene.spot_lights[i];
            const auto s_light_rot_mtrx = s_light.get_rotation_matrix();
            const glm::vec3 s_light_direction =
                glm::normalize(glm::vec3(s_light_rot_mtrx * glm::vec4(scene.forward, 0.0f)));

            auto spot_up = glm::vec3(0.0f, -1.0f, 0.0f);
            if (std::abs(glm::dot(s_light_direction, spot_up)) > 0.99f) {
                spot_up = glm::vec3(0.0f, 0.0f, 1.0f);
            }
            const float spot_fov =
                std::clamp(s_light.outer_angle * 2.0f, glm::radians(1.0f), glm::radians(179.0f));
            constexpr float spot_z_near = 0.1f;
            constexpr float spot_z_far = 100.0f;
            const glm::mat4 spot_view = glm::lookAt(s_light.position, s_light.position + s_light_direction, spot_up);
            const glm::mat4 spot_proj = glm::perspective(spot_fov, 1.0f, spot_z_near, spot_z_far);
            const glm::mat4 spot_shadow_projection = spot_proj * spot_view;

            if (spot_shadow_uniform_memories[i]) {
                spot_shadow_uniform_memories[i]->shadow_projection = spot_shadow_projection;
            }

            auto *buffer_s_light_ptr = spot_lights_buffer_memory + i;
            buffer_s_light_ptr->model_mtrx = s_light.get_transform_matrix();
            buffer_s_light_ptr->shadow_projection = spot_shadow_projection;
            buffer_s_light_ptr->color_and_intensity = s_light.color_and_intensity;
            buffer_s_light_ptr->position = s_light.position;
            buffer_s_light_ptr->direction = s_light_direction;
            buffer_s_light_ptr->inner_angle = s_light.inner_angle;
            buffer_s_light_ptr->outer_angle = s_light.outer_angle;
        }
    }
}

void render(const graphics::internal::FrameData &fd) {
    auto &ctx = graphics::internal::context;
    vkResetCommandBuffer(fd.command_buffer, 0);
    const VkCommandBufferBeginInfo command_buffer_begin = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
    };
    vkBeginCommandBuffer(fd.command_buffer, &command_buffer_begin);

    const VkDeviceSize vertex_buffer_offset{};

    const auto record_shadow_pass = [&](VkImage target_image, VkImageView target_view,
                                        VkImageAspectFlags aspect_mask, uint32_t base_layer,
                                        VkDescriptorSet target_descriptor_set) {
        const VkImageMemoryBarrier shadow_to_attachment = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
            .srcAccessMask = 0,
            .dstAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
            .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
            .newLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
            .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .image = target_image,
            .subresourceRange = {
                .aspectMask = aspect_mask,
                .levelCount = 1,
                .baseArrayLayer = base_layer,
                .layerCount = 1,
            },
        };
        vkCmdPipelineBarrier(fd.command_buffer,
            VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
            VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
            0, 0, nullptr, 0, nullptr, 1, &shadow_to_attachment);

        const VkRenderingAttachmentInfo shadow_depth_attachment = {
            .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
            .imageView = target_view,
            .imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
            .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
            .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
            .clearValue = { .depthStencil = { 1.0f, 0 } },
        };
        const VkRenderingInfo shadow_rendering_info = {
            .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
            .renderArea = { 0, 0, shadow_map_size, shadow_map_size },
            .layerCount = 1,
            .pDepthAttachment = &shadow_depth_attachment,
        };
        vkCmdBeginRendering(fd.command_buffer, &shadow_rendering_info);

        const VkViewport shadow_viewport = {
            .x = 0.0f,
            .y = 0.0f,
            .width = static_cast<float>(shadow_map_size),
            .height = static_cast<float>(shadow_map_size),
            .minDepth = 0.0f,
            .maxDepth = 1.0f,
        };
        vkCmdSetViewport(fd.command_buffer, 0, 1, &shadow_viewport);

        const VkRect2D shadow_scissor = { 0, 0, shadow_map_size, shadow_map_size };

        vkCmdSetScissor(fd.command_buffer, 0, 1, &shadow_scissor);

        vkCmdSetDepthBias(fd.command_buffer, 1.25, 0.0, shadow_settings.depth_bias_slope);

        vkCmdBindPipeline(fd.command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, shadow_pipeline);
        vkCmdBindVertexBuffers(fd.command_buffer, 0, 1, &vk_vertex_buffer,
                                &vertex_buffer_offset);
        vkCmdBindIndexBuffer(fd.command_buffer, vk_index_buffer, 0, VK_INDEX_TYPE_UINT32);
        vkCmdBindDescriptorSets(fd.command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                                pipeline_layout, 0, 1, &target_descriptor_set, 0, nullptr);

        for (size_t i{}; i < scene.objects.size(); ++i) {
            if (!scene.objects[i].visible || scene.objects[i].special_type != 0) {
                continue;
            }
            uint32_t offset = static_cast<uint32_t>(i * vk_buffer_model_uniforms_sizeof);
            vkCmdBindDescriptorSets(fd.command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                                    pipeline_layout, 1, 1, &vk_descriptor_set_model, 1,
                                    &offset);
            vkCmdDrawIndexed(
                fd.command_buffer,
                static_cast<uint32_t>(scene.meshes[scene.objects[i].mesh_id].indices.size()), 1,
                scene.meshes[scene.objects[i].mesh_id].indices_offset,
                scene.meshes[scene.objects[i].mesh_id].vertices_offset, 0);
        }

        vkCmdEndRendering(fd.command_buffer);

        const VkImageMemoryBarrier shadow_to_shader_read = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
            .srcAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
            .dstAccessMask = VK_ACCESS_SHADER_READ_BIT,
            .oldLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
            .newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
            .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .image = target_image,
            .subresourceRange = {
                .aspectMask = aspect_mask,
                .levelCount = 1,
                .baseArrayLayer = base_layer,
                .layerCount = 1,
            },
        };
        vkCmdPipelineBarrier(fd.command_buffer,
            VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
            VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, nullptr, 0, nullptr, 1,
            &shadow_to_shader_read);
    };

    record_shadow_pass(shadow.depth_image, shadow.depth_image_view, shadow.depth_aspect_mask,
                       0, shadow_descriptor_set);
    const uint32_t active_spot_shadows = std::min(static_cast<uint32_t>(scene.spot_lights.size()), max_spot_shadows);
    for (uint32_t i{}; i < active_spot_shadows; ++i) {
        record_shadow_pass(spot_shadow.depth_image, spot_shadow.layer_views[i], spot_shadow.depth_aspect_mask,
                           i, spot_shadow_descriptor_sets[i]);
    }

    const VkClearValue clear_values[] = {
        { .color = { .float32 = { 0.1f, 0.1f, 0.1f, 1.0f } } },
        { .depthStencil = { 1.0f, 0 } },
    };
    const VkRenderPassBeginInfo render_pass_begin = {
        .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
        .renderPass = ctx.render_pass,
        .framebuffer = fd.framebuffer,
        .renderArea = { .extent = ctx.swapchain_extent },
        .clearValueCount = std::size(clear_values),
        .pClearValues = clear_values,
    };
    vkCmdBeginRenderPass(fd.command_buffer, &render_pass_begin, VK_SUBPASS_CONTENTS_INLINE);
    const VkViewport viewport{
        .x = 0.0f,
        .y = 0.0f,
        .width = static_cast<float>(ctx.swapchain_extent.width),
        .height = static_cast<float>(ctx.swapchain_extent.height),
        .minDepth = 0.0f,
        .maxDepth = 1.0f,
    };
    vkCmdSetViewport(fd.command_buffer, 0, 1, &viewport);
    const VkRect2D scissor{ .extent = ctx.swapchain_extent };
    vkCmdSetScissor(fd.command_buffer, 0, 1, &scissor);
    vkCmdBindVertexBuffers(fd.command_buffer, 0, 1, &vk_vertex_buffer, &vertex_buffer_offset);
    vkCmdBindIndexBuffer(fd.command_buffer, vk_index_buffer, 0, VK_INDEX_TYPE_UINT32);
    vkCmdBindPipeline(fd.command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk_pipeline);

    vkCmdBindDescriptorSets(fd.command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_layout, 0,
                            1, &scene_descriptor_set, 0, nullptr);
    const PipelineConsts consts = {
        .non_trivial_sampling_enable = scene.non_trivial_sampling_enable,
        .non_trivial_sampling_obj_id = scene.non_trivial_sampling_obj_id,
        .time = scene.time,
        .wave_speed = scene.wave_speed,
        .wave_freq = scene.wave_freq,
        .wave_amp = scene.wave_amp,
    };
    vkCmdPushConstants(fd.command_buffer, pipeline_layout,
                       VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                       sizeof(PipelineConsts), &consts);

    for (size_t i{}; i < scene.objects.size(); ++i) {
        if (!scene.objects[i].visible || scene.objects[i].special_type != 0) {
            continue;
        }
        uint32_t offset = i * vk_buffer_model_uniforms_sizeof;
        vkCmdBindDescriptorSets(fd.command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_layout,
                                1, 1, &vk_descriptor_set_model, 1, &offset);
        vkCmdDrawIndexed(
            fd.command_buffer,
            static_cast<uint32_t>(scene.meshes[scene.objects[i].mesh_id].indices.size()), 1,
            scene.meshes[scene.objects[i].mesh_id].indices_offset,
            scene.meshes[scene.objects[i].mesh_id].vertices_offset, 0);
    }

    uint32_t lights_count = static_cast<uint32_t>(scene.point_lights.size());
    if (scene.point_lights_visible && lights_count > 0) {
        uint32_t offset{ 0 };
        vkCmdBindDescriptorSets(fd.command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_layout,
                                1, 1, &vk_descriptor_set_model, 1, &offset);

        vkCmdDrawIndexed(fd.command_buffer, static_cast<uint32_t>(scene.meshes[0].indices.size()),
                         lights_count, scene.meshes[0].indices_offset,
                         scene.meshes[0].vertices_offset, 0);
    }
    uint32_t spot_lights_count = static_cast<uint32_t>(scene.spot_lights.size());
    if (scene.spot_lights_visible && spot_lights_count > 0) {
        const uint32_t mesh_ids[3] = { 1, 1, 0 };
        const uint32_t obj_idxs[3] = { 1, 2, 3 };
        for (int m = 0; m < 3; ++m) {
            uint32_t offset = static_cast<uint32_t>(obj_idxs[m] * vk_buffer_model_uniforms_sizeof);
            vkCmdBindDescriptorSets(fd.command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                                    pipeline_layout, 1, 1, &vk_descriptor_set_model, 1, &offset);
            vkCmdDrawIndexed(fd.command_buffer,
                             static_cast<uint32_t>(scene.meshes[mesh_ids[m]].indices.size()),
                             spot_lights_count, scene.meshes[mesh_ids[m]].indices_offset,
                             scene.meshes[mesh_ids[m]].vertices_offset, 0);
        }
    }
    vkCmdEndRenderPass(fd.command_buffer);
    vkEndCommandBuffer(fd.command_buffer);
}

} // namespace application