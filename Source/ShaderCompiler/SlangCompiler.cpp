
#include "SlangCompiler.h"

#define SLANG_STATIC
#include <slang/slang.h>
#include <slang/slang-com-ptr.h>

#include "CompilerOptions.h"

namespace Internal
{
class SlangFileSystem : public ISlangFileSystem
{
    virtual SlangResult loadFile(const char* path, ISlangBlob** outBlob) noexcept override;
};

ShaderStage FromSlangStage(SlangStage stage)
{
    switch (stage)
    {
    case SLANG_STAGE_VERTEX:
        return ShaderStage::Vertex;
    case SLANG_STAGE_FRAGMENT:
        return ShaderStage::Fragment;
    case SLANG_STAGE_COMPUTE:
        return ShaderStage::Compute;
    case SLANG_STAGE_NONE:
    default:
        std::unreachable();
    }
}
}

class SlangCompiler::Impl
{
public:
    Impl(const CompilerOptions& options);

    CompiledShader CompileShaderImpl();

private:
    template <class T>
    using SlangPtr = Slang::ComPtr<T>;

    SlangPtr<slang::ISession> session;
    SlangPtr<slang::IModule> module;
};

//////////////////////////////////////////////////////////////////////////
// SlangCompiler::Impl implementation
//////////////////////////////////////////////////////////////////////////
SlangCompiler::Impl::Impl(const CompilerOptions& options)
{
    static SlangPtr<slang::IGlobalSession> globalSession;
    if (!globalSession)
    {
        slang::createGlobalSession(globalSession.writeRef());
    }

    // TODO - Log this information...
    NOT_USED const char* buildTag = globalSession->getBuildTagString();

    StaticArray targetDescs = 
    {
        slang::TargetDesc
        {
            .format = SLANG_SPIRV,
            .profile = globalSession->findProfile("spirv_1_6")
        },
        slang::TargetDesc
        {
            .format = SLANG_SPIRV_ASM,
            .profile = globalSession->findProfile("spirv_1_6")
        }
    };

    DynamicArray<slang::PreprocessorMacroDesc> macros;
    for (const MacroDefinition& macro : options.preprocessorDefs)
    {
        macros.Emplace(*macro.first, *macro.second);
    }

    DynamicArray<const char*> searchPaths;
    for (const StringView& path : options.searchPaths)
    {
        searchPaths.Add(*path);
    }

    const SlangCapabilityID descriptorHeapExtId = globalSession->findCapability("spvDescriptorHeapEXT");
    if (descriptorHeapExtId == SLANG_CAPABILITY_UNKNOWN)
    {
        Assert(false);
        return;
    }

    DynamicArray<slang::CompilerOptionEntry> slangcOptions =
    {
        {
            slang::CompilerOptionName::WarningsAsErrors,
            {slang::CompilerOptionValueKind::String, 0, 0, "all", nullptr}
        },
        {
            slang::CompilerOptionName::VulkanUseEntryPointName,
            {slang::CompilerOptionValueKind::Int, 1, 0, nullptr, nullptr}
        },
        // This allows the slang compiler to correctly label descriptor heaps in SPIR-V
        {
            slang::CompilerOptionName::Capability,
            {slang::CompilerOptionValueKind::String, 0, 0, "spvDescriptorHeapEXT", nullptr}
        },
        {
            slang::CompilerOptionName::ForceCLayout,
            {slang::CompilerOptionValueKind::Int, 1, 0, nullptr, nullptr}
        }
    };

    SlangDebugInfoLevel debugInfoLevel = SLANG_DEBUG_INFO_LEVEL_NONE;
    SlangOptimizationLevel optimizationLevel = SLANG_OPTIMIZATION_LEVEL_HIGH;
    if (options.compileDebug)
    {
        debugInfoLevel = SLANG_DEBUG_INFO_LEVEL_MAXIMAL;
        optimizationLevel = SLANG_OPTIMIZATION_LEVEL_DEFAULT;
    }

    slangcOptions.Emplace(
        slang::CompilerOptionName::DebugInformation,
        slang::CompilerOptionValue{ slang::CompilerOptionValueKind::Int, (i32)debugInfoLevel, 0, nullptr, nullptr });
    slangcOptions.Emplace(
        slang::CompilerOptionName::Optimization,
        slang::CompilerOptionValue{ slang::CompilerOptionValueKind::Int, (i32)optimizationLevel, 0, nullptr, nullptr });

    slang::SessionDesc sessionDesc = {};
    sessionDesc.targets = targetDescs.GetData();
    sessionDesc.targetCount = targetDescs.Size();
    sessionDesc.preprocessorMacros = macros.GetData();
    sessionDesc.preprocessorMacroCount = macros.Size();
    sessionDesc.compilerOptionEntries = slangcOptions.GetData();
    sessionDesc.compilerOptionEntryCount = slangcOptions.Size();
    sessionDesc.searchPaths = searchPaths.GetData();
    sessionDesc.searchPathCount = searchPaths.Size();
    sessionDesc.defaultMatrixLayoutMode = SLANG_MATRIX_LAYOUT_COLUMN_MAJOR;

    const SlangResult result = globalSession->createSession(sessionDesc, session.writeRef());
    if (SLANG_FAILED(result))
    {
    }

    // Load the shader module from options
    Slang::ComPtr<slang::IBlob> diagnostics;
    module = session->loadModule(*options.shaderFilename, diagnostics.writeRef());

    if (diagnostics != nullptr)
    {
        StringView diagStr((const tchar*)diagnostics->getBufferPointer(), diagnostics->getBufferSize());
    }

    if (module == nullptr)
    {
        // Handle failure
        return;
    }
}

CompiledShader SlangCompiler::Impl::CompileShaderImpl()
{
    // Get the __only__ entry point that should be around in the program
    const u32 definedEntryPoints = module->getDefinedEntryPointCount();
    Assert(definedEntryPoints == 1);
    SlangPtr<slang::IEntryPoint> entryPoint;
    constexpr i32 targetIndex = 0;
    module->getDefinedEntryPoint(targetIndex, entryPoint.writeRef());

    // Compose the module with the entry point, enabling entry point reflection
    StaticArray<slang::IComponentType*, 2> componentTypes = { module, entryPoint };
    SlangPtr<slang::IComponentType> composedProgram;
    {
        Slang::ComPtr<slang::IBlob> diagnostics;
        SlangResult result = session->createCompositeComponentType(
            componentTypes.GetData(), componentTypes.Size(), 
            composedProgram.writeRef(), diagnostics.writeRef());

        if (diagnostics != nullptr)
        {
            StringView diagStr((const tchar*)diagnostics->getBufferPointer(), diagnostics->getBufferSize());
        }

        if (SLANG_FAILED(result))
        {
            // Handle failure
            return {};
        }
    }

    Slang::ComPtr<slang::IComponentType> linkedProgram;
    {
        Slang::ComPtr<slang::IBlob> diagnostics;
        SlangResult result = composedProgram->link(linkedProgram.writeRef(), diagnostics.writeRef());

        if (diagnostics != nullptr)
        {
            StringView diagStr((const tchar*)diagnostics->getBufferPointer(), diagnostics->getBufferSize());
        }

        if (SLANG_FAILED(result))
        {
            // Handle failure
            return {};
        }
    }

    Slang::ComPtr<slang::IBlob> spirvCode;
    {
        Slang::ComPtr<slang::IBlob> diagnostics;
        SlangResult result = linkedProgram->getTargetCode(targetIndex, spirvCode.writeRef(), diagnostics.writeRef());

        if (diagnostics != nullptr)
        {
            StringView diagStr((const tchar*)diagnostics->getBufferPointer(), diagnostics->getBufferSize());
        }

        if (SLANG_FAILED(result))
        {
            // Handle failure
            return {};
        }
    }

    Slang::ComPtr<slang::IBlob> humanReadableCode;
    {
        Slang::ComPtr<slang::IBlob> diagnostics;
        SlangResult result = linkedProgram->getTargetCode(1, humanReadableCode.writeRef(), diagnostics.writeRef());

        if (diagnostics != nullptr)
        {
            StringView diagStr((const tchar*)diagnostics->getBufferPointer(), diagnostics->getBufferSize());
        }

        if (SLANG_FAILED(result))
        {
            // Handle failure
            return {};
        }

        StringView spirvString((const tchar*)humanReadableCode->getBufferPointer(), humanReadableCode->getBufferSize());
    }

    CompiledShader compiledShader;
    compiledShader.spirvCode.Resize(spirvCode->getBufferSize() / sizeof(u32));
    StringView spirvView((const tchar*)spirvCode->getBufferPointer(), spirvCode->getBufferSize());
    Memcpy(compiledShader.spirvCode.GetData(), spirvCode->getBufferPointer(), spirvCode->getBufferSize());

    // Accesses shader information through reflection
    slang::ProgramLayout* programLayout = linkedProgram->getLayout();
    const u32 entryPointCount = programLayout->getEntryPointCount();
    Assert(entryPointCount == 1);
    slang::EntryPointReflection* entryPointLayout = programLayout->getEntryPointByIndex(0);

    const SlangStage slangStage = entryPointLayout->getStage();
    const char* entryPointName = entryPointLayout->getName();

    compiledShader.entryPoint = entryPointName;
    compiledShader.stage = Internal::FromSlangStage(slangStage);

    return compiledShader;
}

//////////////////////////////////////////////////////////////////////////
// SlangCompiler implementation
//////////////////////////////////////////////////////////////////////////

SlangCompiler::~SlangCompiler() = default;

SlangCompiler::SlangCompiler(const CompilerOptions& options)
{
    slangImpl = std::make_unique<Impl>(options);
}

CompiledShader SlangCompiler::CompileModule()
{
    return slangImpl->CompileShaderImpl();
}
