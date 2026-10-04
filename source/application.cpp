#include "application.hpp"

namespace application {

const std::string VERT_SHADER_FILENAME{"shader.vert.spv"};
const std::string FRAG_SHADER_FILENAME{"shader.frag.spv"};

VkDescriptorSetLayout vk_descriptor_set_layout = VK_NULL_HANDLE;
VkDescriptorPool descriptor_pool = VK_NULL_HANDLE;

VkPipelineLayout pipeline_layout = VK_NULL_HANDLE;
VkPipeline vk_pipeline = VK_NULL_HANDLE;

VkBuffer vk_vertex_buffer = VK_NULL_HANDLE;
VmaAllocation vk_vertex_buffer_allocation = nullptr;

VkBuffer vk_index_buffer = VK_NULL_HANDLE;
VmaAllocation vk_index_buffer_allocation = nullptr;

uint32_t indices_count{};

VkShaderModule loadShaderModule(const std::string& filename, VkDevice device) {
    std::ifstream file(filename, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        std::cerr << "Failed to open shader file: " << filename << "\n";
        return VK_NULL_HANDLE;
    }
    const size_t fileSize = static_cast<size_t>(file.tellg());    
    std::vector<uint32_t> buffer(fileSize / sizeof(uint32_t));
    file.seekg(0);
    file.read(reinterpret_cast<char*>(buffer.data()), fileSize);
    file.close();
    VkShaderModuleCreateInfo create_info{
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .codeSize = fileSize,
        .pCode = buffer.data(),
    };
    VkShaderModule shaderModule;
    if (auto res = vkCreateShaderModule(device, &create_info, nullptr, &shaderModule
	) != VK_SUCCESS) {
        std::cerr << "Failed to create Vulkan shader module from: " << filename << ", code: " << res << ".\n";
        return VK_NULL_HANDLE;
    }
    return shaderModule;
}

void generateDodecahedron(std::vector<Vertex>& vertices, std::vector<uint32_t>& indices) {
    const float phi{(1.0f + std::sqrt(5.0f)) / 2.0f};
    std::vector<math::Vec3> points = {
        {-1, -1, -1}, {-1, -1,  1}, {-1,  1, -1}, {-1,  1,  1},
        { 1, -1, -1}, { 1, -1,  1}, { 1,  1, -1}, { 1,  1,  1},
        {0, -1/phi, -phi}, {0, -1/phi,  phi}, {0,  1/phi, -phi}, {0,  1/phi,  phi},
        {-1/phi, -phi, 0}, {-1/phi,  phi, 0}, { 1/phi, -phi, 0}, { 1/phi,  phi, 0},
        {-phi, 0, -1/phi}, {-phi, 0,  1/phi}, { phi, 0, -1/phi}, { phi, 0,  1/phi}
    };
	const float len{std::sqrt(3.0f)};
    for (auto& p : points) {
        p.x /= len;
		p.y /= len;
		p.z /= len;
    }
	const int FACES_COUNT{12};
	const int POINTS_ON_FACE{5};
    static const int face_indices[FACES_COUNT][POINTS_ON_FACE] = {
		{ 16,  2, 10,  8,  0 },
		{  0, 12,  1, 17, 16 },
		{  0,  8,  4, 14, 12 },
		{ 13, 15,  6, 10,  2 },
		{ 16, 17,  3, 13,  2 },
		{  6, 18,  4,  8, 10 },
		{ 15,  7, 19, 18,  6 },
		{  3, 11,  7, 15, 13 },
		{  1,  9, 11,  3, 17 },
		{ 12, 14,  5,  9,  1 },
		{ 18, 19,  5, 14,  4 },
		{  7, 11,  9,  5, 19 },
	};
	for (int i{}; i < points.size(); ++i) {
		math::Vec3 p = points[i];
		math::Vec3 c = { 
			(points[i].x + 1.0f) * 0.5f,
        	(points[i].y + 1.0f) * 0.5f,
        	(points[i].z + 1.0f) * 0.5f
		};
		vertices.push_back({ p, c });
	}
    for (int i{}; i < FACES_COUNT; ++i) {
        indices.push_back(face_indices[i][0]);
		indices.push_back(face_indices[i][1]);
		indices.push_back(face_indices[i][2]);

        indices.push_back(face_indices[i][0]);
		indices.push_back(face_indices[i][2]);
		indices.push_back(face_indices[i][3]);

        indices.push_back(face_indices[i][0]);
		indices.push_back(face_indices[i][3]);
		indices.push_back(face_indices[i][4]);
    }
}

bool initialize() {
    auto& ctx = graphics::internal::context;

	std::vector<Vertex> vertices_vector;
	std::vector<uint32_t> indices_vector;
	generateDodecahedron(vertices_vector, indices_vector);

	const Vertex *vertices = vertices_vector.data();
	const size_t vertices_size{vertices_vector.size() * sizeof(vertices_vector[0])};

	const uint32_t *indices = indices_vector.data();
	const size_t indices_size{indices_vector.size() * sizeof(indices_vector[0])};
	indices_count = static_cast<uint32_t>(indices_vector.size());

    const VkBufferCreateInfo vertex_buffer_info{
        .sType       = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size        = vertices_size,
        .usage       = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
		.sharingMode = VK_SHARING_MODE_EXCLUSIVE,
    };
    const VmaAllocationCreateInfo vertex_buffer_alloc_info = {
		.flags = VMA_ALLOCATION_CREATE_MAPPED_BIT |
				 VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT,
		.usage = VMA_MEMORY_USAGE_AUTO,
	};
    if (auto res = vmaCreateBuffer(ctx.allocator, &vertex_buffer_info, &vertex_buffer_alloc_info, 
					        	   &vk_vertex_buffer, &vk_vertex_buffer_allocation, nullptr);
		res != VK_SUCCESS)
	{
		std::cerr << "Failed to create vertex buffer, code: " << res << ".\n";
		return false; 
	}
    Vertex* vk_vertex_buffer_memory;
    if (auto res = vmaMapMemory(ctx.allocator, vk_vertex_buffer_allocation,
								(void**)&vk_vertex_buffer_memory);
		res != VK_SUCCESS)
	{
		std::cerr << "Failed to map vertex buffer memory, code: " << res << ".\n";
    	return false;
	}
    memcpy(vk_vertex_buffer_memory, vertices, vertices_size);
	vmaUnmapMemory(ctx.allocator, vk_vertex_buffer_allocation);

    const VkBufferCreateInfo index_buffer_info{
        .sType       = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size        = indices_size,
        .usage       = VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
		.sharingMode = VK_SHARING_MODE_EXCLUSIVE,
    };
	const VmaAllocationCreateInfo index_buffer_alloc_info = {
		.flags = VMA_ALLOCATION_CREATE_MAPPED_BIT |
				 VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT,
		.usage = VMA_MEMORY_USAGE_AUTO,
	};
    if (auto res = vmaCreateBuffer(ctx.allocator, &index_buffer_info, &index_buffer_alloc_info,
								   &vk_index_buffer, &vk_index_buffer_allocation, nullptr);
		res != VK_SUCCESS)
	{
		std::cerr << "Failed to create index buffer, code: " << res << ".\n";
		return false;
	}
	uint32_t* vk_index_buffer_memory;
	if (auto res = vmaMapMemory(ctx.allocator, vk_index_buffer_allocation,
								(void**)&vk_index_buffer_memory);
		res != VK_SUCCESS)
	{
		std::cerr << "Failed to map index buffer memory, code: " << res << ".\n";
    	return false;
	}
    memcpy(vk_index_buffer_memory, indices, indices_size);
	vmaUnmapMemory(ctx.allocator, vk_index_buffer_allocation);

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
			.sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
			.stage  = VK_SHADER_STAGE_VERTEX_BIT, 
			.module = vk_vertex_shader, 
			.pName  = "main"
		},
        {
			.sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, 
			.stage  = VK_SHADER_STAGE_FRAGMENT_BIT, 
			.module = vk_frag_shader, 
			.pName  = "main"
		}
    };

    VkVertexInputBindingDescription vertex_bindings[] = {
		{
			.binding   = 0, 
			.stride    = sizeof(Vertex), 
			.inputRate = VK_VERTEX_INPUT_RATE_VERTEX
		}
	};

    VkVertexInputAttributeDescription vertex_attributes[] = {
        {
			.location = 0, 
			.binding  = 0, 
			.format   = VK_FORMAT_R32G32B32_SFLOAT, 
			.offset   = offsetof(Vertex, pos)
		},
        {
			.location = 1, 
			.binding  = 0, 
			.format   = VK_FORMAT_R32G32B32_SFLOAT, 
			.offset   = offsetof(Vertex, color)
		}
    };

    VkPipelineVertexInputStateCreateInfo vertex_input_state_info{
        .sType                           = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
        .vertexBindingDescriptionCount   = std::size(vertex_bindings),
        .pVertexBindingDescriptions      = vertex_bindings,
        .vertexAttributeDescriptionCount = std::size(vertex_attributes),
        .pVertexAttributeDescriptions    = vertex_attributes
    };

    VkPipelineInputAssemblyStateCreateInfo assembly_state_info{
        .sType    = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
        .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST
    };

    VkPipelineViewportStateCreateInfo viewport_info{
        .sType 		   = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
        .viewportCount = 1,
        .scissorCount  = 1
    };

    VkPipelineRasterizationStateCreateInfo raster_info{
        .sType       = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
        .polygonMode = VK_POLYGON_MODE_FILL,
        .cullMode    = VK_CULL_MODE_BACK_BIT,
        .frontFace   = VK_FRONT_FACE_CLOCKWISE,
        .lineWidth   = 1.0f,
    };

    VkPipelineMultisampleStateCreateInfo sample_info{
        .sType 				  = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
        .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT
    };

    VkPipelineDepthStencilStateCreateInfo depth_info{
        .sType 			  = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
        .depthTestEnable  = VK_TRUE,
        .depthWriteEnable = VK_TRUE,
        .depthCompareOp   = VK_COMPARE_OP_LESS,
    };

    VkPipelineColorBlendAttachmentState attachment_info{
        .colorWriteMask = VK_COLOR_COMPONENT_R_BIT |
						  VK_COLOR_COMPONENT_G_BIT |
						  VK_COLOR_COMPONENT_B_BIT |
						  VK_COLOR_COMPONENT_A_BIT,
    };
    VkPipelineColorBlendStateCreateInfo blend_info{
        .sType           = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
        .attachmentCount = 1,
        .pAttachments    = &attachment_info
    };

    const VkDynamicState dynamic_states[] = {
		VK_DYNAMIC_STATE_VIEWPORT,
		VK_DYNAMIC_STATE_SCISSOR,
	};

	VkPipelineDynamicStateCreateInfo dynamic_state = {
		.sType 			   = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
		.dynamicStateCount = std::size(dynamic_states),
		.pDynamicStates    = dynamic_states,
	};

	const VkDescriptorSetLayoutBinding descriptor_set_bindings[] = {
		{
			.binding 		 = 0,
			.descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
			.descriptorCount = 1,
			.stageFlags      = VK_SHADER_STAGE_VERTEX_BIT |
					           VK_SHADER_STAGE_FRAGMENT_BIT,
		},
	};
	VkDescriptorSetLayoutCreateInfo descriptor_set_layout_info{
		.sType 		  = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
		.bindingCount = std::size(descriptor_set_bindings),
		.pBindings	  = descriptor_set_bindings,
	};
	if (auto res = vkCreateDescriptorSetLayout(ctx.device, &descriptor_set_layout_info,
											   nullptr, &vk_descriptor_set_layout);
		res != VK_SUCCESS)
	{
		std::cerr << "Failed to create descriptor set layout, code: " << res << ".\n";
		return false;
	};

	VkPipelineLayoutCreateInfo pipeline_layout_info{
		.sType          = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
		.setLayoutCount = 1,
		.pSetLayouts    = &vk_descriptor_set_layout,
	};
	if (auto res = vkCreatePipelineLayout(ctx.device, &pipeline_layout_info,
										  nullptr, &pipeline_layout);
		res != VK_SUCCESS)
	{
		std::cerr << "Failed to create pipeline layout, code: " << res << ".\n";
		return false;
	}

	const uint32_t MAX_OBJECTS = static_cast<uint32_t>(objects.size());
	const VkDescriptorPoolSize descriptor_pool_sizes[] = { 
		{
			.type            = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 
			.descriptorCount = MAX_OBJECTS,
		}
	};
	const VkDescriptorPoolCreateInfo descriptor_pool_info{
		.sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
		.maxSets       = MAX_OBJECTS,
		.poolSizeCount = static_cast<uint32_t>(std::size(descriptor_pool_sizes)),
		.pPoolSizes    = descriptor_pool_sizes
	};
	if (auto res = vkCreateDescriptorPool(ctx.device, &descriptor_pool_info,
										  nullptr, &descriptor_pool);
		res != VK_SUCCESS)
	{
		std::cerr << "Failed to create descriptor pool, code: " << res << ".\n";
		return false;
	};

	object_resources.resize(objects.size());
	for (size_t i{}; i < objects.size(); ++i) {
		const VkBufferCreateInfo uniform_buffer_info{
			.sType       = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
			.size        = sizeof(GlobalUniforms),
			.usage       = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
			.sharingMode = VK_SHARING_MODE_EXCLUSIVE,
		};
		const VmaAllocationCreateInfo uniform_buffer_alloc_info{ 
			.flags = VMA_ALLOCATION_CREATE_MAPPED_BIT |
					 VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT,
			.usage = VMA_MEMORY_USAGE_AUTO,
		};
		if (auto res = vmaCreateBuffer(ctx.allocator, &uniform_buffer_info,
									   &uniform_buffer_alloc_info,
									   &object_resources[i].uniform_buffer,
									   &object_resources[i].uniform_buffer_allocation,
									   nullptr);
			res != VK_SUCCESS)
		{
			std::cerr << "Failed to create uniform buffer, code: " << res << ".\n";
			return false;
		};
		if (auto res = vmaMapMemory(ctx.allocator, object_resources[i].uniform_buffer_allocation,
									(void**)&object_resources[i].mapped_memory);
			res != VK_SUCCESS)
		{
			std::cerr << "Failed to map uniform buffer memory, code: " << res << ".\n";
			return false;
		}

		const VkDescriptorSetAllocateInfo descriptor_set{
			.sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
			.descriptorPool     = descriptor_pool,
			.descriptorSetCount = 1,
			.pSetLayouts        = &vk_descriptor_set_layout
		};
		if (auto res = vkAllocateDescriptorSets(ctx.device, &descriptor_set,
												&object_resources[i].descriptor_set);
			res != VK_SUCCESS)
		{
			std::cerr << "Failed to allocate descriptor sets, code: " << res << ".\n";
			return false;
		};
		const VkDescriptorBufferInfo uniform_buffer_descriptor_info{
			.buffer = object_resources[i].uniform_buffer,
			.offset = 0,
			.range  = sizeof(GlobalUniforms)
		};
		const VkWriteDescriptorSet descriptor_writes[] = {
			{
				.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
				.dstSet          = object_resources[i].descriptor_set,
				.dstBinding      = 0,
				.descriptorCount = 1,
				.descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
				.pBufferInfo     = &uniform_buffer_descriptor_info
			},
		};
		vkUpdateDescriptorSets(ctx.device, std::size(descriptor_writes),
			descriptor_writes, 0, nullptr);
	}
	VkGraphicsPipelineCreateInfo pipelineInfo{
		.sType   			 = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
		.stageCount          = 2,
		.pStages  			 = stage_infos,
		.pVertexInputState   = &vertex_input_state_info,
		.pInputAssemblyState = &assembly_state_info,
		.pViewportState      = &viewport_info,
		.pRasterizationState = &raster_info,
		.pMultisampleState   = &sample_info,
		.pDepthStencilState  = &depth_info,
		.pColorBlendState    = &blend_info,
		.pDynamicState       = &dynamic_state,
		.layout              = pipeline_layout,
		.renderPass          = ctx.render_pass,
		.subpass 			 = 0
	};
	if (auto res = vkCreateGraphicsPipelines(ctx.device, VK_NULL_HANDLE, 1, &pipelineInfo, 
											 nullptr, &vk_pipeline);
		res != VK_SUCCESS)
	{
		std::cerr << "Failed to create graphics pipeline, code: " << res << ".\n";
		return false;
	}
	vkDestroyShaderModule(ctx.device, vk_vertex_shader, nullptr);
	vkDestroyShaderModule(ctx.device, vk_frag_shader, nullptr);
	return true;
}
	
void shutdown() {
	auto& ctx = graphics::internal::context;
	vkQueueWaitIdle(ctx.graphics_queue);
	vkDestroyPipeline(ctx.device, vk_pipeline, nullptr);
	vkDestroyPipelineLayout(ctx.device, pipeline_layout, nullptr);
	vmaDestroyBuffer(ctx.allocator, vk_vertex_buffer, vk_vertex_buffer_allocation);
	vmaDestroyBuffer(ctx.allocator, vk_index_buffer, vk_index_buffer_allocation);
	for (auto& obj_res : object_resources) {
        if (obj_res.uniform_buffer_allocation) {
            vmaUnmapMemory(ctx.allocator, obj_res.uniform_buffer_allocation);
            vmaDestroyBuffer(ctx.allocator, obj_res.uniform_buffer, obj_res.uniform_buffer_allocation);
        }
    }
}

void update([[maybe_unused]] double time) {
	auto& ctx = graphics::internal::context;

	static double last_time{0};
	const double delta_time = time - last_time;
	last_time = time;

	int current_proj_type = static_cast<int>(projection_type);
	ImGui::Begin("Control panel");
	if (ImGui::CollapsingHeader("Projection", ImGuiTreeNodeFlags_DefaultOpen)) {
		ImGui::RadioButton("Perspective", &current_proj_type,
						   static_cast<int>(ProjectionType::PERSPECTIVE));
		ImGui::SameLine();
		ImGui::RadioButton("Orthographic", &current_proj_type,
		                   static_cast<int>(ProjectionType::ORTHOGRAPHIC));
	}
	projection_type = static_cast<ProjectionType>(current_proj_type);
	if (ImGui::CollapsingHeader("Objects", ImGuiTreeNodeFlags_DefaultOpen)) {
        int id = 0;
		for (auto& obj : objects) {
			ImGui::PushID(id);
			++id;
			const char* display_name = obj.name.empty() ? "Unnamed" : obj.name.c_str();
			std::string header_title = std::format("{} (ID: {})", display_name, id);
			if (ImGui::CollapsingHeader(header_title.c_str(), ImGuiTreeNodeFlags_DefaultOpen)) {
				if (ImGui::CollapsingHeader("Transformation", ImGuiTreeNodeFlags_DefaultOpen)) {
					ImGui::DragFloat3("Position X|Y|Z", &obj.position.x, 0.05f);
					ImGui::DragFloat3("Rotation X|Y|Z", &obj.rotation.x, 0.05f, -3.14f, 3.14f);
					ImGui::DragFloat3("Scale X|Y|Z", &obj.scale.x, 0.05f, 0.1f, 10.0f);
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
					ImGui::SliderFloat3("Scaling speed X|Y|Z",
						&obj.animator.animation.scale_speed.x, 0.0f, 5.0f);
					ImGui::SliderFloat3("Translation k X|Y|Z",
						&obj.animator.animation.translation_k.x, 0.0f, 5.0f);
				}
				if (ImGui::CollapsingHeader("Color", ImGuiTreeNodeFlags_DefaultOpen)) {
					ImGui::ColorEdit4("Color", obj.color);
				}
			}
			ImGui::PopID();
		}
	}
	if (ImGui::CollapsingHeader("Other", ImGuiTreeNodeFlags_DefaultOpen)) {
		ImGui::SliderFloat("FovDeg", &fov_deg, 10, 90);
	}
	ImGui::End();

	const auto aspect = static_cast<float>(ctx.swapchain_extent.width) / 
        static_cast<float>(ctx.swapchain_extent.height);
	const auto view_mtrx{math::Matrix4::Identity()};
	const auto projection_mtrx = [&]() {
		switch (projection_type) {
		case ProjectionType::PERSPECTIVE:
			return math::Matrix4::Perspective(fov_deg, aspect, VIEW_NEAR, VIEW_FAR);
		case ProjectionType::ORTHOGRAPHIC:
			return math::Matrix4::Orthographic(
				-VIEW_SIZE * aspect, VIEW_SIZE * aspect,
				VIEW_SIZE, -VIEW_SIZE,
				-10.0f, 10.0f
			);
		default:
			assert(false && "Unknown projection type.");
			return math::Matrix4::Identity();
		}
	}();
	float time_f{static_cast<float>(time)};
	float time_f_arr[4] = {time_f, time_f, time_f,time_f};
	for (size_t i{}; i < objects.size(); ++i) {
    	auto& obj = objects[i];
		obj.animator.update(delta_time);
		const auto model_mtrx = obj.get_transform_matrix();
		const auto mvp{projection_mtrx * view_mtrx * model_mtrx};
		if (object_resources[i].mapped_memory) {
			memcpy(object_resources[i].mapped_memory->mvp, mvp.elems.data(),
				sizeof(object_resources[i].mapped_memory->mvp));
			memcpy(object_resources[i].mapped_memory->color,
				obj.color, sizeof(object_resources[i].mapped_memory->color));
			memcpy(object_resources[i].mapped_memory->time,
				time_f_arr, sizeof(object_resources[i].mapped_memory->time));
		}
	}
}

void render(const graphics::internal::FrameData& fd) {
	auto& ctx = graphics::internal::context;
	vkResetCommandBuffer(fd.command_buffer, 0);
	const VkCommandBufferBeginInfo command_buffer_begin = {
		.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
		.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
	};
	vkBeginCommandBuffer(fd.command_buffer, &command_buffer_begin);
	const VkClearValue clear_values[] = {
		{ .color = { .float32 = { 0.1f, 0.1f, 0.1f, 1.0f } } },
		{ .depthStencil = { 1.0f, 0 } },
	};
	const VkRenderPassBeginInfo render_pass_begin = {
		.sType           = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
		.renderPass      = ctx.render_pass,
		.framebuffer     = fd.framebuffer,
		.renderArea      = { .extent = ctx.swapchain_extent },
		.clearValueCount = std::size(clear_values),
		.pClearValues    = clear_values,
	};
	vkCmdBeginRenderPass(fd.command_buffer, &render_pass_begin,
		VK_SUBPASS_CONTENTS_INLINE);
	const VkViewport viewport{
		.x        = 0.0f,
		.y        = 0.0f,
		.width    = static_cast<float>(ctx.swapchain_extent.width),
		.height   = static_cast<float>(ctx.swapchain_extent.height),
		.minDepth = 0.0f,
		.maxDepth = 1.0f,
	};
	vkCmdSetViewport(fd.command_buffer, 0, 1, &viewport); 
	const VkRect2D scissor{ 
		.extent = ctx.swapchain_extent
	}; 
	vkCmdSetScissor(fd.command_buffer, 0, 1, &scissor);
	const VkDeviceSize vertex_buffer_offset{};
	vkCmdBindVertexBuffers(fd.command_buffer, 0, 1, &vk_vertex_buffer, &vertex_buffer_offset);
	vkCmdBindIndexBuffer(fd.command_buffer, vk_index_buffer, 0, VK_INDEX_TYPE_UINT32);
	vkCmdBindPipeline(fd.command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vk_pipeline);
	for (size_t i{}; i < objects.size(); ++i) {
		vkCmdBindDescriptorSets(
			fd.command_buffer,
			VK_PIPELINE_BIND_POINT_GRAPHICS,
			pipeline_layout, 0, 1,
			&object_resources[i].descriptor_set,
			0, nullptr
		);
		vkCmdDrawIndexed(fd.command_buffer, indices_count, 1, 0, 0, 0);
	}
	vkCmdEndRenderPass(fd.command_buffer);
	vkEndCommandBuffer(fd.command_buffer);
}

} // namespace application