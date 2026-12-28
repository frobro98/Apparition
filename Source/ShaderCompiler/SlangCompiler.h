#pragma once

#include "ShaderCompilerAPI.hpp"

#include "Containers/DynamicArray.hpp"
#include "String/StringView.hpp"

#include "CompilerOptions.h"
#include "CompiledShader.h"

namespace Slang
{
template<class T>
class ComPtr;
}

namespace slang
{
struct IModule;
struct ISession;
}


class SHADERCOMPILER_API SlangCompiler
{
public:
    SlangCompiler(const CompilerOptions& options);
    ~SlangCompiler();

    void LoadShaderModule(StringView path);
    CompiledShader CompileModule();

private:
    class Impl;
    std::unique_ptr<Impl> slangImpl;
};