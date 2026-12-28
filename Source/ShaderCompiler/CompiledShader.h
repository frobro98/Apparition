#pragma once

#include "Containers/DynamicArray.hpp"
#include "String/String.h"

enum class ShaderStage : u32
{
    Vertex,
    Fragment,
    Compute
};

struct CompiledShader
{
    DynamicArray<u32> spirvCode;
    String entryPoint;
    ShaderStage stage;
};