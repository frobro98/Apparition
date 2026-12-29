#pragma once

#include "BasicTypes/Intrinsics.hpp"
#include "Apparition/ApparitionCore.h"
#include "Apparition/ApparitionDefinitions.h"
#include "Apparition/Device.h"
#include "Apparition/DescriptorSet.h"
#include "Apparition/ApparitionAPI.hpp"


struct AptnShaderData
{
    ArrayView<u32> code;
    const char* entryName = nullptr;
};

struct AptnPipelineDescription
{
    ArrayView<const AptnDescriptorSetLayout> descriptorSets;
    bool useDescriptorHeaps = false;
};

HANDLE_TYPE(AptnVertexInputPipelineState);
HANDLE_TYPE(AptnPrerasterShadersPipelineState);
HANDLE_TYPE(AptnFragmentShaderPipelineState);
HANDLE_TYPE(AptnFragmentOutputPipelineState);
HANDLE_TYPE(AptnGraphicsPipeline);
HANDLE_TYPE(AptnComputePipeline);

struct AptnVertexAttributeDescription
{
    u32 location = 0;
    u32 binding = 0;
    AptnVertexInputFormat format;
    u32 offset = 0;
};

struct AptnVertexBindingDescription
{
    u32 binding = 0;
    u32 stride = 0;
    AptnVertexInputRate inputRate;
};

struct AptnVertexInputPipelineStateCreationParams
{
    AptnPipelineDescription pipelineDesc;

    // Input Assembly
    AptnPrimitiveTopology primitiveTopology;

    // Vertex attributes
    ArrayView<const AptnVertexAttributeDescription> attributes;

    // Vertex bindings
    ArrayView<const AptnVertexBindingDescription> bindings;
};


struct AptnPreRasterShadersPipelineStateCreationParams
{
    AptnPipelineDescription pipelineDesc;

    // Rasterization State
    AptnFillMode fillMode = AptnFillMode::Full;
    AptnCullMode cullingMode = AptnCullMode::Back;
    AptnFrontFace frontFace = AptnFrontFace::CounterClockwise;
    f32 lineWidth = 1.f;

    // Vertex shader
    AptnShaderData vertexShader;
};


struct AptnFragmentShaderPipelineStateCreationParams
{
    AptnPipelineDescription pipelineDesc;

    // Fragment shader
    AptnShaderData fragmentShader;

    // Depth stencil state
    bool depthTestEnabled = false;
    bool depthWriteEnabled = false;
    AptnCompareOperation depthCompareOp = AptnCompareOperation::LessThanOrEqual;
    // TODO - support stencil
    
    // Multisample state
    // TODO - Support Multisampling
};


struct AptnColorBlendAttachment
{
    AptnBlendFactor srcColorFactor = AptnBlendFactor::One;
    AptnBlendFactor dstColorFactor = AptnBlendFactor::Zero;
    AptnBlendOperation colorBlendOperation = AptnBlendOperation::None;
    AptnBlendFactor srcAlphaFactor = AptnBlendFactor::One;
    AptnBlendFactor dstAlphaFactor = AptnBlendFactor::Zero;
    AptnBlendOperation alphaBlendOperation = AptnBlendOperation::None;
    AptnColorComponentFlags colorMask = AptnColorComponentFlags::RGBA;
};

struct AptnFragmentOutputPipelineStateCreationParams
{
    AptnPipelineDescription pipelineDesc;

    // Blend states
    ArrayView<const AptnColorBlendAttachment> attachments;

    // Multisample State
    //MultisampleState multisampleState;

    // Output
    ArrayView<const AptnImageFormat> colorAttachmentFormats;
    AptnImageFormat depthAttachmentFormat = AptnImageFormat::Invalid;
    AptnImageFormat stencilAttachmentFormat = AptnImageFormat::Invalid;
};

struct AptnGraphicsPipelineCreationParams
{
    AptnPipelineDescription pipelineDesc;

    AptnVertexInputPipelineState vertexInput;
    AptnPrerasterShadersPipelineState prerasterShaders;
    AptnFragmentShaderPipelineState fragmentShader;
    AptnFragmentOutputPipelineState fragmentOutput;
};

struct AptnComputePipelineCreationParams
{
    AptnPipelineDescription pipelineDesc;
    AptnShaderData computeShader;
};

namespace Apparition
{
NODISCARD APPARITION_API AptnVertexInputPipelineState CreateVertexInputPipelineState(AptnDevice device, const AptnVertexInputPipelineStateCreationParams& params);
APPARITION_API void DestroyVertexInputPipelineState(AptnVertexInputPipelineState state);
NODISCARD APPARITION_API AptnPrerasterShadersPipelineState CreatePrerasterShadersPipelineState(AptnDevice device, const AptnPreRasterShadersPipelineStateCreationParams& params);
APPARITION_API void DestroyPrerasterShadersPipelineState(AptnPrerasterShadersPipelineState state);
NODISCARD APPARITION_API AptnFragmentShaderPipelineState CreateFragmentShaderPipelineState(AptnDevice device, const AptnFragmentShaderPipelineStateCreationParams& params);
APPARITION_API void DestroyFragmentShaderPipelineState(AptnFragmentShaderPipelineState state);
NODISCARD APPARITION_API AptnFragmentOutputPipelineState CreateFragmentOutputPipelineState(AptnDevice device, const AptnFragmentOutputPipelineStateCreationParams& params);
APPARITION_API void DestroyFragmentOutputPipelineState(AptnFragmentOutputPipelineState state);

NODISCARD APPARITION_API AptnGraphicsPipeline CreateGraphicsPipeline(AptnDevice device, const AptnGraphicsPipelineCreationParams& params);
APPARITION_API void DestroyGraphicsPipeline(AptnGraphicsPipeline pipeline);

NODISCARD APPARITION_API AptnComputePipeline CreateComputePipeline(AptnDevice device, const AptnComputePipelineCreationParams& params);
APPARITION_API void DestroyComputePipeline(AptnComputePipeline pipeline);
}
