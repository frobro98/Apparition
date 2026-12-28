#pragma once

#include <utility>

#include "Containers/ArrayView.hpp"
#include "String/StringView.hpp"

using MacroDefinition = std::pair<StringView, StringView>;

struct CompilerOptions
{
    ArrayView<MacroDefinition> preprocessorDefs;
    ArrayView<StringView> searchPaths;
    StringView shaderFilename;
    bool compileDebug = false;
};
