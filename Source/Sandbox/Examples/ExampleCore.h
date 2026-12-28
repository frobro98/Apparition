#pragma once

#include "BasicTypes/Intrinsics.hpp"
#include "Containers/MemoryBuffer.hpp"
#include "File/FileSystem.hpp"
#include "Math/MathFunctions.hpp"
#include "Math/Matrix4.hpp"
#include "Math/MatrixFunctions.hpp"
#include "Math/Quat.hpp"
#include "Math/Vector3.hpp"

#include <ctime>
#include <random>

// General Includes to help
#include "Apparition/Backbuffer.h"
#include "Apparition/Buffer.h"
#include "Apparition/CommandBuffer.h"
#include "Apparition/CommandBufferCommands.h"
#include "Apparition/Device.h"
#include "Apparition/Image.h"
#include "Apparition/Queue.h"
#include "Apparition/Pipeline.h"

#include "SlangCompiler.h"

// Sandbox includes
#include "Window/Window.h"

constexpr u32 maxConcurrentFrames = 2;

constexpr const tchar* SandboxRootPath()
{
	return "../../../";
}

constexpr const tchar* SandboxAssetPath()
{
	return "../../../Assets/";
}

constexpr const tchar* SandboxModelPath()
{
	return "../../../Assets/Models/";
}

constexpr const tchar* SandboxTexturePath()
{
	return "../../../Assets/Textures/";
}

constexpr const tchar* SandboxShaderBasePath()
{
	return "../../../Assets/Shaders/";
}

inline MemoryBuffer LoadShader(const char* shaderFile)
{
	MemoryBuffer shaderCode;
	FileSystem::Handle fileHandle;
	Path fullShaderPath = Path(SandboxShaderBasePath()) / shaderFile;
	if (FileSystem::OpenFile(fileHandle, fullShaderPath.GetString(), FileMode::Read))
	{
		u64 fileSize = FileSystem::FileSize(fileHandle);
		MemoryBuffer file{ fileSize };
		if (FileSystem::ReadFile(fileHandle, file.GetData(), (u32)fileSize))
		{
			file.CopyTo(shaderCode);
		}

		FileSystem::CloseFile(fileHandle);
	}

	return shaderCode;
}

inline CompiledShader LoadAndCompileSlangShader(const char* shaderFile)
{
	const Path shaderPath = Path(SandboxShaderBasePath()) / shaderFile;
	const Path shaderDirectory = shaderPath.GetDirectoryPath();
	StaticArray<StringView, 1> paths = { shaderDirectory.GetString() };
	CompilerOptions options;
	options.searchPaths = paths;
	options.compileDebug = true;
	
	options.shaderFilename = shaderPath.GetFileNameWithoutExtension();

	SlangCompiler compiler(options);

	return compiler.CompileModule();
}

// HACK: Window exposing to every example
extern Window* window;
