#pragma once

#include <imgui.h>

#include <string>

namespace editor
{

ImU32 ScaleAlpha(ImU32 _Color, float _Alpha);

std::string FitTextToWidth(const std::string & _Text, float _Width);

} // namespace editor
