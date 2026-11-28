#include "editor/utils/ImGuiUtils.h"

namespace editor
{

namespace
{

constexpr const char * Ellipsis = "...";

bool IsUtf8Continuation(char _Character)
{
  return (static_cast<unsigned char>(_Character) & 0xC0) == 0x80;
}

} // namespace

ImU32 ScaleAlpha(ImU32 _Color, float _Alpha)
{
  ImVec4 Color = ImGui::ColorConvertU32ToFloat4(_Color);
  Color.w *= _Alpha;

  return ImGui::ColorConvertFloat4ToU32(Color);
}

std::string FitTextToWidth(const std::string & _Text, float _Width)
{
  if (ImGui::CalcTextSize(_Text.c_str()).x <= _Width)
    return _Text;

  const float EllipsisWidth = ImGui::CalcTextSize(Ellipsis).x;
  std::string Fitted        = _Text;

  while (!Fitted.empty() && ImGui::CalcTextSize(Fitted.c_str()).x + EllipsisWidth > _Width)
  {
    Fitted.pop_back();

    while (!Fitted.empty() && IsUtf8Continuation(Fitted.back()))
      Fitted.pop_back();
  }

  return Fitted + Ellipsis;
}

} // namespace editor
