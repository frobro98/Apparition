// Copyright 2020, Nathan Blane

#pragma once

#ifdef SHADERCOMPILER_EXPORT
#define SHADERCOMPILER_API __declspec(dllexport)
#else
#define SHADERCOMPILER_API __declspec(dllimport)
#endif

#define SHADER_TEMPLATE

