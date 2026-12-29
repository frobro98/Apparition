
#include "DeviceManager.h"

#include "Apparition/Pipeline.h"

#include "Apparition/Internal/ApparitionInternals.h"
#include "Apparition/Internal/ApparitionHandleInternal.h"
#include "Apparition/Internal/Conversions.h"
#include "Apparition/Internal/ImageFormatConversion.h"

namespace
{
// Vk structs
DynamicArray<VkVertexInputAttributeDescription> ApparitionAttributesToVk(const ArrayView<const AptnVertexAttributeDescription>& attributes)
{
    DynamicArray<VkVertexInputAttributeDescription> vkAttributes(attributes.Size());
    for (u32 i = 0; i < attributes.Size(); ++i)
    {
        const AptnVertexAttributeDescription& attribute = attributes[i];
        vkAttributes[i] = VkVertexInputAttributeDescription{
            .location = attribute.location,
            .binding = attribute.binding,
            .format = ApparitionInputFormatToVk(attribute.format),
            .offset = attribute.offset
        };
    }

    return vkAttributes;
}

DynamicArray<VkVertexInputBindingDescription> ApparitionBindingsToVk(const ArrayView<const AptnVertexBindingDescription>& bindings)
{
    DynamicArray<VkVertexInputBindingDescription> vkBindings(bindings.Size());
    for (u32 i = 0; i < bindings.Size(); ++i)
    {
        const AptnVertexBindingDescription& binding = bindings[i];
        vkBindings[i] = VkVertexInputBindingDescription{
            .binding = binding.binding,
            .stride = binding.stride,
            .inputRate = ApparitionInputRateToVk(binding.inputRate)
        };
    }

    return vkBindings;
}

DynamicArray<VkFormat> ApparitionFormatsToVk(const ArrayView<const AptnImageFormat>& formats)
{
    DynamicArray<VkFormat> vkFormats(formats.Size());
    for (u32 i = 0; i < formats.Size(); ++i)
    {
        vkFormats[i] = ApparitionFormatToVk(formats[i]);
    }

    return vkFormats;
}

DynamicArray<VkPipelineColorBlendAttachmentState> ApparitionBlendAttachmentsToVk(const ArrayView<const AptnColorBlendAttachment>& blendAttachments)
{
    DynamicArray<VkPipelineColorBlendAttachmentState> vkAttachments(blendAttachments.Size());
    for (u32 i = 0; i < blendAttachments.Size(); ++i)
    {
        const AptnColorBlendAttachment& blendAttachment = blendAttachments[i];
        vkAttachments[i] = VkPipelineColorBlendAttachmentState
        {
            .blendEnable = blendAttachment.colorBlendOperation != AptnBlendOperation::None ||
                           blendAttachment.alphaBlendOperation != AptnBlendOperation::None,
            .srcColorBlendFactor = ApparitionBlendFactorToVk(blendAttachment.srcColorFactor),
            .dstColorBlendFactor = ApparitionBlendFactorToVk(blendAttachment.dstColorFactor),
            .colorBlendOp = ApparitionBlendOpToVk(blendAttachment.colorBlendOperation),
            .srcAlphaBlendFactor = ApparitionBlendFactorToVk(blendAttachment.srcAlphaFactor),
            .dstAlphaBlendFactor = ApparitionBlendFactorToVk(blendAttachment.dstAlphaFactor),
            .alphaBlendOp = ApparitionBlendOpToVk(blendAttachment.alphaBlendOperation),
            .colorWriteMask = ApparitionColorWriteMaskToVk(blendAttachment.colorMask)
        };
    }

    return vkAttachments;
}
}

///////////////////////////////////////////////

AptnVertexInputPipelineState DeviceManager::CreateVertexInputPipelineState(AptnDevice device, const AptnVertexInputPipelineStateCreationParams& params)
{
    const DynamicArray<VkVertexInputBindingDescription> vkBindings = ApparitionBindingsToVk(params.bindings);
    Assert(vkBindings.Size() == params.bindings.Size());
    const DynamicArray<VkVertexInputAttributeDescription> vkAttributes = ApparitionAttributesToVk(params.attributes);
    Assert(vkAttributes.Size() == params.attributes.Size());

    const VkPipelineVertexInputStateCreateInfo vertexInputInfo
    {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
        .vertexBindingDescriptionCount = params.bindings.Size(),
        .pVertexBindingDescriptions = vkBindings.GetData(),
        .vertexAttributeDescriptionCount = params.attributes.Size(),
        .pVertexAttributeDescriptions = vkAttributes.GetData()
    };

    const VkPipelineInputAssemblyStateCreateInfo inputAssembly
    {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
        .topology = ApparitionTopologyToVk(params.primitiveTopology),
        .primitiveRestartEnable = VK_FALSE
    };

    const VkGraphicsPipelineLibraryCreateInfoEXT libraryInfo
    {
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_LIBRARY_CREATE_INFO_EXT,
        .flags = VK_GRAPHICS_PIPELINE_LIBRARY_VERTEX_INPUT_INTERFACE_BIT_EXT
    };

    VkPipelineCreateFlags2CreateInfo pipelineFlagsInfo
    {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_CREATE_FLAGS_2_CREATE_INFO,
        .pNext = &libraryInfo,
        .flags = VK_PIPELINE_CREATE_2_LIBRARY_BIT_KHR | VK_PIPELINE_CREATE_2_RETAIN_LINK_TIME_OPTIMIZATION_INFO_BIT_EXT
    };
    if (params.pipelineDesc.useDescriptorHeaps)
    {
        pipelineFlagsInfo.flags |= VK_PIPELINE_CREATE_2_DESCRIPTOR_HEAP_BIT_EXT;
    }

    const VkGraphicsPipelineCreateInfo pipelineStateInfo
    {
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .pNext = &pipelineFlagsInfo,
        // This is ignored because of the VkPipelineCreateFlags2CreateInfo is chained
        //.flags = ,
        .pVertexInputState = &vertexInputInfo,
        .pInputAssemblyState = &inputAssembly
    };
    
    DeviceInternal& deviceInternal = DeviceInternalFrom(device);
    VkPipeline vertexInputState = VK_NULL_HANDLE;
    const VkResult result = vkCreateGraphicsPipelines(deviceInternal.handle, VK_NULL_HANDLE, 1, &pipelineStateInfo, nullptr, &vertexInputState);
    CHECK_VK(result);
    if (result == VK_SUCCESS)
    {
        const VertexInputPipelineStateInternal vertexInputInternal
        {
            .vkHandle = vertexInputState
        };
        const u32 handleIndex = PopFreeHandleIndex(deviceInternal.vertexInputResourcesHandlePool);
        if (handleIndex != InvalidHandleIndex)
        {
            GetVertexInputPipelineStateInternalFromIndex(deviceInternal, handleIndex) = vertexInputInternal;

            const u32 indexGeneration = GetHandleGeneration(deviceInternal.vertexInputResourcesHandlePool, handleIndex);
            // TODO(nblane): this MUST be moved so that it can be reused
            const u64 handleData = (device.handle << DEVICE_INDEX_SHIFT)
                | (((u64)indexGeneration) << RESOURCE_GEN_SHIFT)
                | (handleIndex & RESOURCE_INDEX_MASK);
            return AptnVertexInputPipelineState{ handleData };
        }
    }
    return { AptnInvalidHandle };
}

AptnPrerasterShadersPipelineState DeviceManager::CreatePrerasterShadersPipelineState(AptnDevice device, const AptnPreRasterShadersPipelineStateCreationParams& params)
{
    // Dynamic State
    DynamicArray<VkDynamicState> dynamicStates = {
        VK_DYNAMIC_STATE_VIEWPORT,
        VK_DYNAMIC_STATE_SCISSOR
    };

    VkPipelineDynamicStateCreateInfo dynamicState{};
    dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamicState.dynamicStateCount = static_cast<uint32_t>(dynamicStates.Size());
    dynamicState.pDynamicStates = dynamicStates.GetData();

    // Viewport State
    VkPipelineViewportStateCreateInfo viewportState
    {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
        .viewportCount = 1,
        .scissorCount = 1
    };

    // Rasterizer
    VkPipelineRasterizationStateCreateInfo rasterizer
    {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
        .rasterizerDiscardEnable = VK_FALSE,
        .polygonMode = ApparitionFillToVk(params.fillMode),
        .cullMode = ApparitionCullToVk(params.cullingMode),
        .frontFace = ApparitionFrontFaceToVk(params.frontFace),
        .lineWidth = params.lineWidth
    };

    VkShaderModuleCreateInfo shaderInfo{
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .codeSize = params.vertexShader.code.SizeInBytes(),
        .pCode = params.vertexShader.code.GetData()
    };

    // Shader Module
    VkPipelineShaderStageCreateInfo vertStageInfo{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
        .pNext = &shaderInfo,
        .stage = VK_SHADER_STAGE_VERTEX_BIT,
        .pName = params.vertexShader.entryName
    };

    DeviceInternal& deviceInternal = DeviceInternalFrom(device);
    // Create VkPipelineLayout for this operation
    VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
    if (!params.pipelineDesc.useDescriptorHeaps)
    {
        AptnPipelineDescription pipelineDesc = params.pipelineDesc;
        DynamicArray<VkDescriptorSetLayout> vkLayouts;
        vkLayouts.Reserve(pipelineDesc.descriptorSets.Size());
        for (const AptnDescriptorSetLayout& dsLayout : pipelineDesc.descriptorSets)
        {
            const DescriptorSetLayoutInternal& dslInternal = GetDescriptorSetLayoutInternal(dsLayout);
            vkLayouts.Add(dslInternal.vkHandle);
        }

        VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
        pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        pipelineLayoutInfo.setLayoutCount = vkLayouts.Size(); // Optional
        pipelineLayoutInfo.pSetLayouts = vkLayouts.GetData(); // Optional
        pipelineLayoutInfo.pushConstantRangeCount = 0; // Optional
        pipelineLayoutInfo.pPushConstantRanges = nullptr; // Optional
        const VkResult result = vkCreatePipelineLayout(deviceInternal.handle, &pipelineLayoutInfo, nullptr, &pipelineLayout);
        CHECK_VK(result);
    }

    // GraphicsPipelineLibrary setup
    const VkGraphicsPipelineLibraryCreateInfoEXT libraryInfo
    {
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_LIBRARY_CREATE_INFO_EXT,
        .flags = VK_GRAPHICS_PIPELINE_LIBRARY_PRE_RASTERIZATION_SHADERS_BIT_EXT
    };

    VkPipelineCreateFlags2CreateInfo pipelineFlagsInfo
    {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_CREATE_FLAGS_2_CREATE_INFO,
        .pNext = &libraryInfo,
        .flags = VK_PIPELINE_CREATE_2_LIBRARY_BIT_KHR | VK_PIPELINE_CREATE_2_RETAIN_LINK_TIME_OPTIMIZATION_INFO_BIT_EXT
    };
    if (params.pipelineDesc.useDescriptorHeaps)
    {
        pipelineFlagsInfo.flags |= VK_PIPELINE_CREATE_2_DESCRIPTOR_HEAP_BIT_EXT;
    }

    // Pipeline State creation
    VkGraphicsPipelineCreateInfo pipelineStateInfo
    {
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .pNext = &pipelineFlagsInfo,
        // This flags is not used because we're chaining VkPipelineCreateFlags2CreateInfo
        //.flags = ,
        .stageCount = 1,
        .pStages = &vertStageInfo,
        .pViewportState = &viewportState,
        .pRasterizationState = &rasterizer,
        .pDynamicState = &dynamicState,
        .layout = pipelineLayout
    };

    VkPipeline prerasterShadersState = VK_NULL_HANDLE;
    const VkResult result = vkCreateGraphicsPipelines(deviceInternal.handle, VK_NULL_HANDLE, 1, &pipelineStateInfo, nullptr, &prerasterShadersState);
    CHECK_VK(result);
    if (result == VK_SUCCESS)
    {
        if (pipelineLayout != VK_NULL_HANDLE)
        {
            vkDestroyPipelineLayout(deviceInternal.handle, pipelineLayout, nullptr);
        }

        const PrerasterShadersPipelineStateInternal prerasterShadersInternal
        {
            .vkHandle = prerasterShadersState
        };
        const u32 handleIndex = PopFreeHandleIndex(deviceInternal.prerasterShadersResourcesHandlePool);
        if (handleIndex != InvalidHandleIndex)
        {
            GetPrerasterShadersPipelineStateInternalFromIndex(deviceInternal, handleIndex) = prerasterShadersInternal;

            const u32 indexGeneration = GetHandleGeneration(deviceInternal.prerasterShadersResourcesHandlePool, handleIndex);
            // TODO(nblane): this MUST be moved so that it can be reused
            const u64 handleData = (device.handle << DEVICE_INDEX_SHIFT)
                | (((u64)indexGeneration) << RESOURCE_GEN_SHIFT)
                | (handleIndex & RESOURCE_INDEX_MASK);
            return AptnPrerasterShadersPipelineState{ handleData };
        }
    }

    // TODO - make this one call instead of multiple calls
    if (pipelineLayout != VK_NULL_HANDLE)
    {
        vkDestroyPipelineLayout(deviceInternal.handle, pipelineLayout, nullptr);
    }

    return { AptnInvalidHandle };
}

AptnFragmentShaderPipelineState DeviceManager::CreateFragmentShaderPipelineState(AptnDevice device, const AptnFragmentShaderPipelineStateCreationParams& params)
{
    // Depth/Stencil
    const VkPipelineDepthStencilStateCreateInfo depthStencilState{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
        .depthTestEnable = params.depthTestEnabled,
        .depthWriteEnable = params.depthWriteEnabled,
        .depthCompareOp = ApparitionCompareOpToVk(params.depthCompareOp),
        .back = {.compareOp = VK_COMPARE_OP_ALWAYS}
    };

    // TODO - Support multisampling
    // Multisampling
    VkPipelineMultisampleStateCreateInfo multisampling{};
    multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampling.sampleShadingEnable = VK_FALSE;
    multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    multisampling.minSampleShading = 1.0f; // Optional
    multisampling.pSampleMask = nullptr; // Optional
    multisampling.alphaToCoverageEnable = VK_FALSE; // Optional
    multisampling.alphaToOneEnable = VK_FALSE; // Optional

    const VkShaderModuleCreateInfo shaderInfo{
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .codeSize = params.fragmentShader.code.SizeInBytes(),
        .pCode = params.fragmentShader.code.GetData(),
    };

    VkPipelineShaderStageCreateInfo fragStageInfo{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
        .pNext = &shaderInfo,
        .stage = VK_SHADER_STAGE_FRAGMENT_BIT,
        .pName = params.fragmentShader.entryName
    };

    DeviceInternal& deviceInternal = DeviceInternalFrom(device);

    // Create VkPipelineLayout for this operation
    VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
    if (!params.pipelineDesc.useDescriptorHeaps)
    {
        AptnPipelineDescription pipelineDesc = params.pipelineDesc;
        DynamicArray<VkDescriptorSetLayout> vkLayouts;
        vkLayouts.Reserve(pipelineDesc.descriptorSets.Size());
        for (const AptnDescriptorSetLayout& dsLayout : pipelineDesc.descriptorSets)
        {
            const DescriptorSetLayoutInternal& dslInternal = GetDescriptorSetLayoutInternal(dsLayout);
            vkLayouts.Add(dslInternal.vkHandle);
        }

        VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
        pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        pipelineLayoutInfo.setLayoutCount = vkLayouts.Size(); // Optional
        pipelineLayoutInfo.pSetLayouts = vkLayouts.GetData(); // Optional
        pipelineLayoutInfo.pushConstantRangeCount = 0; // Optional
        pipelineLayoutInfo.pPushConstantRanges = nullptr; // Optional
        const VkResult result = vkCreatePipelineLayout(deviceInternal.handle, &pipelineLayoutInfo, nullptr, &pipelineLayout);
        CHECK_VK(result);
    }

    const VkGraphicsPipelineLibraryCreateInfoEXT libraryInfo
    {
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_LIBRARY_CREATE_INFO_EXT,
        .flags = VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_SHADER_BIT_EXT
    };

    VkPipelineCreateFlags2CreateInfo pipelineFlagsInfo
    {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_CREATE_FLAGS_2_CREATE_INFO,
        .pNext = &libraryInfo,
        .flags = VK_PIPELINE_CREATE_2_LIBRARY_BIT_KHR | VK_PIPELINE_CREATE_2_RETAIN_LINK_TIME_OPTIMIZATION_INFO_BIT_EXT
    };
    if (params.pipelineDesc.useDescriptorHeaps)
    {
        pipelineFlagsInfo.flags |= VK_PIPELINE_CREATE_2_DESCRIPTOR_HEAP_BIT_EXT;
    }

    // Pipeline State creation
    VkGraphicsPipelineCreateInfo pipelineStateInfo
    {
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .pNext = &pipelineFlagsInfo,
        // This is ignored because of the VkPipelineCreateFlags2CreateInfo is chained
        //.flags = ,
        .stageCount = 1,
        .pStages = &fragStageInfo,
        .pMultisampleState = &multisampling,
        .pDepthStencilState = &depthStencilState,
        .layout = pipelineLayout
    };

    VkPipeline fragmentShaderState = VK_NULL_HANDLE;
    const VkResult result = vkCreateGraphicsPipelines(deviceInternal.handle, VK_NULL_HANDLE, 1, &pipelineStateInfo, nullptr, &fragmentShaderState);
    CHECK_VK(result);
    if (result == VK_SUCCESS)
    {
        if (pipelineLayout != VK_NULL_HANDLE)
        {
            vkDestroyPipelineLayout(deviceInternal.handle, pipelineLayout, nullptr);
        }

        const FragmentShaderPipelineStateInternal fragmentShadersInternal
        {
            .vkHandle = fragmentShaderState
        };
        const u32 handleIndex = PopFreeHandleIndex(deviceInternal.fragmentShaderResourcesHandlePool);
        if (handleIndex != InvalidHandleIndex)
        {
            GetFragmentShaderPipelineStateInternalFromIndex(deviceInternal, handleIndex) = fragmentShadersInternal;

            const u32 indexGeneration = GetHandleGeneration(deviceInternal.fragmentShaderResourcesHandlePool, handleIndex);
            // TODO(nblane): this MUST be moved so that it can be reused
            const u64 handleData = (device.handle << DEVICE_INDEX_SHIFT)
                | (((u64)indexGeneration) << RESOURCE_GEN_SHIFT)
                | (handleIndex & RESOURCE_INDEX_MASK);
            return AptnFragmentShaderPipelineState{ handleData };
        }
    }
    if (pipelineLayout != VK_NULL_HANDLE)
    {
        vkDestroyPipelineLayout(deviceInternal.handle, pipelineLayout, nullptr);
    }

    return { AptnInvalidHandle };
}

AptnFragmentOutputPipelineState DeviceManager::CreateFragmentOutputPipelineState(AptnDevice device, const AptnFragmentOutputPipelineStateCreationParams& params)
{
    // Color Blending
    const DynamicArray<VkPipelineColorBlendAttachmentState> vkBlendAttachments = ApparitionBlendAttachmentsToVk(params.attachments);
    VkPipelineColorBlendStateCreateInfo colorBlending{};
    colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    colorBlending.attachmentCount = vkBlendAttachments.Size();
    colorBlending.pAttachments = vkBlendAttachments.GetData();
    //colorBlending.logicOpEnable = VK_FALSE;
    //colorBlending.logicOp = VK_LOGIC_OP_COPY; // Optional
    //colorBlending.blendConstants[0] = 0.0f; // Optional
    //colorBlending.blendConstants[1] = 0.0f; // Optional
    //colorBlending.blendConstants[2] = 0.0f; // Optional
    //colorBlending.blendConstants[3] = 0.0f; // Optional

    // TODO - Support multisampling
    // Multisampling
    VkPipelineMultisampleStateCreateInfo multisampling{};
    multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    multisampling.sampleShadingEnable = VK_FALSE;
    multisampling.minSampleShading = 1.0f; // Optional
    multisampling.pSampleMask = nullptr; // Optional
    multisampling.alphaToCoverageEnable = VK_FALSE; // Optional
    multisampling.alphaToOneEnable = VK_FALSE; // Optional


    // Dynamic Rendering Setup: Gets passed to shader stages
    const DynamicArray<VkFormat> vkFormats = ApparitionFormatsToVk(params.colorAttachmentFormats);
    const VkPipelineRenderingCreateInfoKHR pipelineRenderingCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO_KHR,
        .viewMask = 0,
        .colorAttachmentCount = vkFormats.Size(),
        .pColorAttachmentFormats = vkFormats.GetData(),
        .depthAttachmentFormat = ApparitionFormatToVk(params.depthAttachmentFormat),
        .stencilAttachmentFormat = ApparitionFormatToVk(params.stencilAttachmentFormat)
    };

    const VkGraphicsPipelineLibraryCreateInfoEXT libraryInfo
    {
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_LIBRARY_CREATE_INFO_EXT,
        .pNext = &pipelineRenderingCreateInfo,
        .flags = VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_OUTPUT_INTERFACE_BIT_EXT
    };

    VkPipelineCreateFlags2CreateInfo pipelineFlagsInfo
    {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_CREATE_FLAGS_2_CREATE_INFO,
        .pNext = &libraryInfo,
        .flags = VK_PIPELINE_CREATE_2_LIBRARY_BIT_KHR | VK_PIPELINE_CREATE_2_RETAIN_LINK_TIME_OPTIMIZATION_INFO_BIT_EXT
    };
    if (params.pipelineDesc.useDescriptorHeaps)
    {
        pipelineFlagsInfo.flags |= VK_PIPELINE_CREATE_2_DESCRIPTOR_HEAP_BIT_EXT;
    }

    // Pipeline State creation
    const VkGraphicsPipelineCreateInfo pipelineStateInfo
    {
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .pNext = &pipelineFlagsInfo,
        // This is ignored because of the VkPipelineCreateFlags2CreateInfo is chained
        //.flags = ,
        .pMultisampleState = &multisampling,
        .pColorBlendState = &colorBlending,
    };

    DeviceInternal& deviceInternal = DeviceInternalFrom(device);
    VkPipeline fragmentOutputState = VK_NULL_HANDLE;
    const VkResult result = vkCreateGraphicsPipelines(deviceInternal.handle, VK_NULL_HANDLE, 1, &pipelineStateInfo, nullptr, &fragmentOutputState);
    CHECK_VK(result);
    if (result == VK_SUCCESS)
    {
        const FragmentOutputPipelineStateInternal fragmentOutputInternal
        {
            .vkHandle = fragmentOutputState
        };
        const u32 handleIndex = PopFreeHandleIndex(deviceInternal.fragmentOutputResourcesHandlePool);
        if (handleIndex != InvalidHandleIndex)
        {
            GetFragmentOutputPipelineStateInternalFromIndex(deviceInternal, handleIndex) = fragmentOutputInternal;

            const u32 indexGeneration = GetHandleGeneration(deviceInternal.fragmentOutputResourcesHandlePool, handleIndex);
            // TODO(nblane): this MUST be moved so that it can be reused
            const u64 handleData = (device.handle << DEVICE_INDEX_SHIFT)
                | (((u64)indexGeneration) << RESOURCE_GEN_SHIFT)
                | (handleIndex & RESOURCE_INDEX_MASK);
            return AptnFragmentOutputPipelineState{ handleData };
        }
    }
    return { AptnInvalidHandle };
}

void DeviceManager::DestroyVertexInputPipelineState(AptnVertexInputPipelineState /*state*/)
{
    // TODO - Destroy VI state
}

void DeviceManager::DestroyPrerasterShadersPipelineState(AptnPrerasterShadersPipelineState /*state*/)
{
    // TODO - Destroy PS state
}

void DeviceManager::DestroyFragmentShaderPipelineState(AptnFragmentShaderPipelineState /*state*/)
{
    // TODO - Destroy FS state
}

void DeviceManager::DestroyFragmentOutputPipelineState(AptnFragmentOutputPipelineState /*state*/)
{
    // TODO - Destroy FO state
}

AptnGraphicsPipeline DeviceManager::CreateGraphicsPipeline(AptnDevice device, const AptnGraphicsPipelineCreationParams& params)
{
    // Find VkPipeline handles for API handles
    DeviceInternal& deviceInternal = DeviceInternalFrom(device);

    // TODO - Figure out if we should store this in some way within the pipeline
    // Maybe it makes sense to reference the index? But if it gets destroyed by the user, it won't be correct...
    VertexInputPipelineStateInternal& vertexInputInternal = GetVertexInputPipelineStateInternal(params.vertexInput);
    PrerasterShadersPipelineStateInternal& prerasterShadersInternal = GetPrerasterShadersPipelineStateInternal(params.prerasterShaders);
    FragmentShaderPipelineStateInternal& fragmentShaderInternal = GetFragmentShaderPipelineStateInternal(params.fragmentShader);
    FragmentOutputPipelineStateInternal& fragmentOutputInternal = GetFragmentOutputPipelineStateInternal(params.fragmentOutput);
    VkPipeline vertexInput = vertexInputInternal.vkHandle;
    VkPipeline prerasterShaders = prerasterShadersInternal.vkHandle;
    VkPipeline fragmentShader = fragmentShaderInternal.vkHandle;
    VkPipeline fragmentOutput = fragmentOutputInternal.vkHandle;

    constexpr u32 numPipelineStates = 4;
    const StaticArray<VkPipeline, numPipelineStates> libraries
    {
        vertexInput,
        prerasterShaders,
        fragmentShader,
        fragmentOutput
    };

    // Pipeline Library Info
    VkPipelineLibraryCreateInfoKHR pipelineLibraryInfo
    {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LIBRARY_CREATE_INFO_KHR,
        .libraryCount = libraries.Size(),
        .pLibraries = libraries.internalData
    };

    // Create VkPipelineLayout
    VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
    if (!params.pipelineDesc.useDescriptorHeaps)
    {
        AptnPipelineDescription pipelineDesc = params.pipelineDesc;
        DynamicArray<VkDescriptorSetLayout> vkLayouts;
        vkLayouts.Reserve(pipelineDesc.descriptorSets.Size());
        for (const AptnDescriptorSetLayout& dsLayout : pipelineDesc.descriptorSets)
        {
            const DescriptorSetLayoutInternal& dslInternal = GetDescriptorSetLayoutInternal(dsLayout);
            vkLayouts.Add(dslInternal.vkHandle);
        }

        VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
        pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        pipelineLayoutInfo.setLayoutCount = vkLayouts.Size(); // Optional
        pipelineLayoutInfo.pSetLayouts = vkLayouts.GetData(); // Optional
        pipelineLayoutInfo.pushConstantRangeCount = 0; // Optional
        pipelineLayoutInfo.pPushConstantRanges = nullptr; // Optional
        const VkResult result = vkCreatePipelineLayout(deviceInternal.handle, &pipelineLayoutInfo, nullptr, &pipelineLayout);
        CHECK_VK(result);
    }

    if (params.pipelineDesc.useDescriptorHeaps)
    {
        const VkPipelineCreateFlags2CreateInfo pipelineFlagsInfo
        {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_CREATE_FLAGS_2_CREATE_INFO,
            .flags = VK_PIPELINE_CREATE_2_DESCRIPTOR_HEAP_BIT_EXT
        };
        pipelineLibraryInfo.pNext = &pipelineFlagsInfo;
    }

    // Graphics Pipeline
    const VkGraphicsPipelineCreateInfo pipelineInfo
    {
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .pNext = &pipelineLibraryInfo,
        .layout = pipelineLayout
    };

    VkPipeline pipeline = VK_NULL_HANDLE;
    const VkResult result = vkCreateGraphicsPipelines(deviceInternal.handle, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &pipeline);
    CHECK_VK(result);
    if (result == VK_SUCCESS)
    {
        if (pipelineLayout != VK_NULL_HANDLE)
        {
            vkDestroyPipelineLayout(deviceInternal.handle, pipelineLayout, nullptr);
        }

        const GraphicsPipelineInternal pipelineInternal
        {
            .vkHandle = pipeline
        };
        const u32 handleIndex = PopFreeHandleIndex(deviceInternal.graphicsPipelineResourcesHandlePool);
        if (handleIndex != InvalidHandleIndex)
        {
            GetGraphicsPipelineInternalFromIndex(deviceInternal, handleIndex) = pipelineInternal;

            const u32 indexGeneration = GetHandleGeneration(deviceInternal.graphicsPipelineResourcesHandlePool, handleIndex);
            // TODO(nblane): this MUST be moved so that it can be reused
            const u64 handleData = (device.handle << DEVICE_INDEX_SHIFT)
                | (((u64)indexGeneration) << RESOURCE_GEN_SHIFT)
                | (handleIndex & RESOURCE_INDEX_MASK);
            return AptnGraphicsPipeline{ handleData };
        }
    }
    if (pipelineLayout != VK_NULL_HANDLE)
    {
        vkDestroyPipelineLayout(deviceInternal.handle, pipelineLayout, nullptr);
    }

    return { AptnInvalidHandle };
}

void DeviceManager::DestroyGraphicsPipeline(AptnGraphicsPipeline pipeline)
{
    DeviceInternal& deviceInternal = GetDeviceInternal(pipeline);
    GraphicsPipelineInternal& pipelineInternal = GetGraphicsPipelineInternal(pipeline);
    vkDestroyPipeline(deviceInternal.handle, pipelineInternal.vkHandle, nullptr);

    PushFreedHandleIndex(deviceInternal.graphicsPipelineResourcesHandlePool, GetHandleIndex(pipeline));
}

AptnComputePipeline DeviceManager::CreateComputePipeline(AptnDevice device, const AptnComputePipelineCreationParams& params)
{
    // Find VkPipeline handles for API handles
    DeviceInternal& deviceInternal = DeviceInternalFrom(device);

    const VkShaderModuleCreateInfo shaderInfo{
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .codeSize = params.computeShader.code.SizeInBytes(),
        .pCode = params.computeShader.code.GetData(),
    };

    const VkPipelineShaderStageCreateInfo shaderStage
    {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
        .pNext = &shaderInfo,
        .stage = VK_SHADER_STAGE_COMPUTE_BIT,
        .pName = params.computeShader.entryName
    };

    VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
    if (!params.pipelineDesc.useDescriptorHeaps)
    {
        AptnPipelineDescription pipelineDesc = params.pipelineDesc;
        DynamicArray<VkDescriptorSetLayout> vkLayouts;
        vkLayouts.Reserve(pipelineDesc.descriptorSets.Size());
        for (const AptnDescriptorSetLayout& dsLayout : pipelineDesc.descriptorSets)
        {
            const DescriptorSetLayoutInternal& dslInternal = GetDescriptorSetLayoutInternal(dsLayout);
            vkLayouts.Add(dslInternal.vkHandle);
        }

        VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
        pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        pipelineLayoutInfo.setLayoutCount = vkLayouts.Size(); // Optional
        pipelineLayoutInfo.pSetLayouts = vkLayouts.GetData(); // Optional
        pipelineLayoutInfo.pushConstantRangeCount = 0; // Optional
        pipelineLayoutInfo.pPushConstantRanges = nullptr; // Optional
        const VkResult result = vkCreatePipelineLayout(deviceInternal.handle, &pipelineLayoutInfo, nullptr, &pipelineLayout);
        CHECK_VK(result);
    }

    VkPipelineCreateFlags2CreateInfo pipelineFlagsInfo
    {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_CREATE_FLAGS_2_CREATE_INFO,
    };
    if (params.pipelineDesc.useDescriptorHeaps)
    {
        pipelineFlagsInfo.flags = VK_PIPELINE_CREATE_2_DESCRIPTOR_HEAP_BIT_EXT;
    }

    // Compute Pipeline
    const VkComputePipelineCreateInfo pipelineInfo
    {
        .sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
        .pNext = &pipelineFlagsInfo,
        .stage = shaderStage,
        .layout = pipelineLayout,
    };

    VkPipeline pipeline = VK_NULL_HANDLE;
    const VkResult result = vkCreateComputePipelines(deviceInternal.handle, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &pipeline);
    CHECK_VK(result);
    if (result == VK_SUCCESS)
    {
        if (pipelineLayout != VK_NULL_HANDLE)
        {
            vkDestroyPipelineLayout(deviceInternal.handle, pipelineLayout, nullptr);
        }

        const ComputePipelineInternal pipelineInternal
        {
            .vkHandle = pipeline
        };
        const u32 handleIndex = PopFreeHandleIndex(deviceInternal.computePipelineResourcesHandlePool);
        if (handleIndex != InvalidHandleIndex)
        {
            GetComputePipelineInternalFromIndex(deviceInternal, handleIndex) = pipelineInternal;

            const u32 indexGeneration = GetHandleGeneration(deviceInternal.computePipelineResourcesHandlePool, handleIndex);
            // TODO(nblane): this MUST be moved so that it can be reused
            const u64 handleData = (device.handle << DEVICE_INDEX_SHIFT)
                | (((u64)indexGeneration) << RESOURCE_GEN_SHIFT)
                | (handleIndex & RESOURCE_INDEX_MASK);
            return AptnComputePipeline{ handleData };
        }
    }
    if (pipelineLayout != VK_NULL_HANDLE)
    {
        vkDestroyPipelineLayout(deviceInternal.handle, pipelineLayout, nullptr);
    }

    return { AptnInvalidHandle };
}

void DeviceManager::DestroyComputePipeline(AptnComputePipeline pipeline)
{
    DeviceInternal& deviceInternal = GetDeviceInternal(pipeline);
    ComputePipelineInternal& pipelineInternal = GetComputePipelineInternal(pipeline);
    vkDestroyPipeline(deviceInternal.handle, pipelineInternal.vkHandle, nullptr);

    PushFreedHandleIndex(deviceInternal.computePipelineResourcesHandlePool, GetHandleIndex(pipeline));
}