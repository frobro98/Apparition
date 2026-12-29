
#include "ComputeShader.h"

#include "glTFModel/VulkanglTFModel.h"
#include "glTFModel/VulkanTexture.h"

namespace
{
struct Vertex
{
    float pos[3];
    float uv[2];
};

// Input image
vks::Texture2D textureColorMap;
// Storage image that the compute shader uses to apply the filter effect to
vks::Texture2D storageImage;

struct Graphics
{
    AptnDescriptorSetLayout descriptorSetLayout;
    struct DescriptorSets
    {
        AptnDescriptorSet preCompute;
        AptnDescriptorSet postCompute;
    };
    StaticArray<DescriptorSets, maxConcurrentFrames> descriptorSets;
    AptnPipelineDescription pipelineDesc;
    AptnGraphicsPipeline pipeline;
    struct UniformData
    {
        Matrix4 projection;
        Matrix4 modelView;
    } uniformData;
    StaticArray<AptnBuffer, maxConcurrentFrames> uniformBuffers;
} graphics;

struct Compute
{
    AptnQueue queue;
    AptnCommandPool commandPool;
    StaticArray<AptnCommandBuffer, maxConcurrentFrames> commandBuffers;
    // TODO - SUPPORT FENCES
    //StaticArray<AptnFence, maxConcurrentFrames> fences;
    AptnDescriptorSetLayout descriptorSetLayout;
    AptnDescriptorSet descriptorSet;
    AptnPipelineDescription pipelineDesc;
    DynamicArray<AptnComputePipeline> pipelines;
    i32 pipelineIndex = 0;
} compute;

AptnBuffer vertexBuffer;
AptnBuffer indexBuffer;
u32 indexCount = 0;
u32 vertexBufferSize = 0;

DynamicArray<String> filterNames;

}

void InitializeComputeShaderExample(AptnDevice device)
{
    UNUSED(device);
}

void TickComputeShaderExample()
{

}

void DestroyComputeShaderExample()
{

}
