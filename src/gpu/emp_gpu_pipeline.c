/* The pipelines contain the shaders and the blend mode. */

#include "gpu_private.h"

#include <emp_internal/assert.h>
#include <emp_internal/memory.h>

/* The two shaders of a pipeline */
enum { VERTEX, FRAGMENT, STAGE_COUNT };

static const VkColorComponentFlags all_channels =
    VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

/* These states are equal for all pipelines. */

static const VkPipelineInputAssemblyStateCreateInfo assembly = {
    .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
    .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP,
};

static const VkPipelineViewportStateCreateInfo viewport = {
    .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
    .viewportCount = 1,
    .scissorCount = 1,
};

static const VkPipelineRasterizationStateCreateInfo rasterization = {
    .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
    .polygonMode = VK_POLYGON_MODE_FILL,
    .cullMode = VK_CULL_MODE_NONE,
    .lineWidth = 1.0f,
};

static const VkPipelineMultisampleStateCreateInfo samples = {
    .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
    .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
};

/* emp_gpu_pass_begin sets these states in the command buffer. */
static const VkDynamicState dynamic_states[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};

static const VkPipelineDynamicStateCreateInfo dynamic = {
    .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
    .dynamicStateCount = sizeof(dynamic_states) / sizeof(dynamic_states[0]),
    .pDynamicStates = dynamic_states,
};

static VkPipelineColorBlendAttachmentState blend_state(emp_gpu_blend_t blend)
{
    /* The color of the shader is already multiplied by its alpha, thus its factor is 1. */
    VkPipelineColorBlendAttachmentState state = {
        .blendEnable = blend != EMP_GPU_BLEND_NONE ? VK_TRUE : VK_FALSE,
        .srcColorBlendFactor = VK_BLEND_FACTOR_ONE,
        .dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
        .colorBlendOp = VK_BLEND_OP_ADD,
        .srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
        .dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
        .alphaBlendOp = VK_BLEND_OP_ADD,
        .colorWriteMask = all_channels,
    };
    if (blend == EMP_GPU_BLEND_DUAL_SOURCE) {
        state.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC1_COLOR;
        state.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC1_ALPHA;
    } else if (blend == EMP_GPU_BLEND_MASK) {
        state.srcColorBlendFactor = VK_BLEND_FACTOR_ZERO;
        state.dstColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
        state.srcAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
        state.dstAlphaBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
    }
    return state;
}

static emp_result_t create_shader(const emp_gpu_shader_t *shader, VkShaderStageFlagBits stage,
                                  VkPipelineShaderStageCreateInfo *info)
{
    *info = (VkPipelineShaderStageCreateInfo){
        .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
        .stage = stage,
        .pName = "main",
    };
    const VkShaderModuleCreateInfo module = {
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .codeSize = shader->size,
        .pCode = shader->code,
    };
    return emp_gpu_check(emp_vk.CreateShaderModule(emp_gpu_device()->device, &module, NULL, &info->module),
                         "vkCreateShaderModule");
}

static emp_result_t create_layout(uint32_t push_constant_size, VkPipelineLayout *layout)
{
    const VkPushConstantRange range = {
        .stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
        .size = push_constant_size,
    };
    const VkPipelineLayoutCreateInfo info = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount = 1,
        .pSetLayouts = emp_gpu_texture_set_layout(),
        .pushConstantRangeCount = push_constant_size > 0U ? 1U : 0U,
        .pPushConstantRanges = &range,
    };
    return emp_gpu_check(emp_vk.CreatePipelineLayout(emp_gpu_device()->device, &info, NULL, layout),
                         "vkCreatePipelineLayout");
}

static emp_result_t create_pipeline(const emp_gpu_pipeline_desc_t *desc, const VkPipelineShaderStageCreateInfo *stages,
                                    emp_gpu_pipeline_t *pipeline)
{
    const VkVertexInputBindingDescription instances = {
        .stride = desc->instance_size,
        .inputRate = VK_VERTEX_INPUT_RATE_INSTANCE,
    };
    const VkPipelineVertexInputStateCreateInfo input = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
        .vertexBindingDescriptionCount = 1,
        .pVertexBindingDescriptions = &instances,
        .vertexAttributeDescriptionCount = desc->attribute_count,
        .pVertexAttributeDescriptions = desc->attributes,
    };
    const VkPipelineColorBlendAttachmentState blend = blend_state(desc->blend);
    const VkPipelineColorBlendStateCreateInfo blending = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
        .attachmentCount = 1,
        .pAttachments = &blend,
    };
    const VkPipelineRenderingCreateInfo rendering = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
        .colorAttachmentCount = 1,
        .pColorAttachmentFormats = &desc->target_format,
    };
    const VkGraphicsPipelineCreateInfo info = {
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .pNext = &rendering,
        .stageCount = STAGE_COUNT,
        .pStages = stages,
        .pVertexInputState = &input,
        .pInputAssemblyState = &assembly,
        .pViewportState = &viewport,
        .pRasterizationState = &rasterization,
        .pMultisampleState = &samples,
        .pColorBlendState = &blending,
        .pDynamicState = &dynamic,
        .layout = pipeline->layout,
    };
    return emp_gpu_check(emp_vk.CreateGraphicsPipelines(emp_gpu_device()->device, emp_gpu_pipeline_cache(), 1, &info,
                                                        NULL, &pipeline->pipeline),
                         "vkCreateGraphicsPipelines");
}

emp_result_t emp_gpu_pipeline_create(const emp_gpu_pipeline_desc_t *desc, emp_gpu_pipeline_t **pipeline)
{
    *pipeline = NULL;
    emp_assert(desc->push_constant_size <= EMP_GPU_PUSH_CONSTANTS_MAX, "The push constants are small.");
    if (desc->blend == EMP_GPU_BLEND_DUAL_SOURCE && !emp_gpu_device()->dual_source_blending) {
        return EMP_ERROR_NOT_SUPPORTED;
    }
    emp_gpu_pipeline_t *made = emp_alloc_zeroed(1, sizeof(*made));
    if (made == NULL) {
        return emp_gpu_check(VK_ERROR_OUT_OF_HOST_MEMORY, "emp_gpu_pipeline_create"); /* The frame is then incomplete. */
    }
    made->push_constant_size = desc->push_constant_size;

    VkPipelineShaderStageCreateInfo stages[STAGE_COUNT] = {0};
    emp_result_t result = create_shader(&desc->vertex, VK_SHADER_STAGE_VERTEX_BIT, &stages[VERTEX]);
    if (result == EMP_OK) {
        result = create_shader(&desc->fragment, VK_SHADER_STAGE_FRAGMENT_BIT, &stages[FRAGMENT]);
    }
    if (result == EMP_OK) {
        result = create_layout(desc->push_constant_size, &made->layout);
    }
    if (result == EMP_OK) {
        result = create_pipeline(desc, stages, made);
    }
    /* The pipeline does not need the shader modules after its creation. */
    for (size_t i = 0; i < STAGE_COUNT; i++) {
        if (stages[i].module != VK_NULL_HANDLE) {
            emp_vk.DestroyShaderModule(emp_gpu_device()->device, stages[i].module, NULL);
        }
    }
    if (result != EMP_OK) {
        emp_gpu_pipeline_destroy(made);
        return result;
    }
    *pipeline = made;
    return EMP_OK;
}

void emp_gpu_pipeline_destroy(emp_gpu_pipeline_t *pipeline)
{
    if (pipeline == NULL) {
        return;
    }
    const VkDevice device = emp_gpu_device()->device;
    if (pipeline->pipeline != VK_NULL_HANDLE) {
        (void)emp_gpu_wait(); /* After an error, the GPU does not use the pipeline. */
        emp_vk.DestroyPipeline(device, pipeline->pipeline, NULL);
    }
    if (pipeline->layout != VK_NULL_HANDLE) {
        emp_vk.DestroyPipelineLayout(device, pipeline->layout, NULL);
    }
    emp_free(pipeline);
}
