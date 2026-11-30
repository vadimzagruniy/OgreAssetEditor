#include "IconToggle.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

namespace editor::ui
{

namespace
{

constexpr float HalfTurn           = std::numbers::pi_v<float>;
constexpr float GlyphRadiusScale   = 0.38f;
constexpr float GlyphThickness     = 1.5f;
constexpr float InactiveGlyphAlpha = 0.35f;

void DrawEyeGlyph(ImDrawList & _DrawList, const ImVec2 & _Center, float _Radius, ImU32 _Colour, bool _IsClosed)
{
  if (_IsClosed)
  {
    _DrawList.PathArcTo(ImVec2(_Center.x, _Center.y - _Radius * 0.6f), _Radius, 0.2f * HalfTurn, 0.8f * HalfTurn);
    _DrawList.PathStroke(_Colour, ImDrawFlags_None, GlyphThickness);
    return;
  }

  _DrawList.AddEllipse(_Center, ImVec2(_Radius, _Radius * 0.6f), _Colour, 0.0f, 0, GlyphThickness);
  _DrawList.AddCircleFilled(_Center, _Radius * 0.3f, _Colour);
}

void DrawLockGlyph(ImDrawList & _DrawList, const ImVec2 & _Center, float _Radius, ImU32 _Colour, bool _IsClosed)
{
  const float ShackleRadius = _Radius * 0.5f;
  const float BodyTop       = _Center.y - _Radius * 0.1f;
  const float ShackleEnd    = _IsClosed ? 2.0f * HalfTurn : 1.7f * HalfTurn;

  _DrawList.AddRectFilled(ImVec2(_Center.x - _Radius * 0.75f, BodyTop), ImVec2(_Center.x + _Radius * 0.75f, _Center.y + _Radius * 0.85f), _Colour, 1.0f);

  _DrawList.PathLineTo(ImVec2(_Center.x - ShackleRadius, BodyTop));
  _DrawList.PathArcTo(ImVec2(_Center.x, BodyTop - ShackleRadius * 0.6f), ShackleRadius, HalfTurn, ShackleEnd);

  if (_IsClosed)
    _DrawList.PathLineTo(ImVec2(_Center.x + ShackleRadius, BodyTop));

  _DrawList.PathStroke(_Colour, ImDrawFlags_None, GlyphThickness);
}

} // namespace

//
// Constructor
//

CIconToggle::CIconToggle(std::string _Label, EToggleGlyph _Glyph):
  CElementSetup(std::move(_Label)),
  m_Glyph(_Glyph),
  m_IsChecked(false),
  m_IsInherited(false)
{
  // Empty
}

//
// CElement
//

ImVec2 CIconToggle::CalcContentSize() const
{
  const float LineHeight = ImGui::GetTextLineHeight();

  return ImVec2(LineHeight, LineHeight);
}

void CIconToggle::OnDraw(const ImVec2 & _Size)
{
  const bool IsClicked = ImGui::InvisibleButton(GetLabel().c_str(), _Size);
  const bool IsHovered = ImGui::IsItemHovered();

  const ImVec2 Minimum = ImGui::GetItemRectMin();
  const ImVec2 Center(Minimum.x + _Size.x * 0.5f, Minimum.y + _Size.y * 0.5f);

  const float Radius   = std::floor(std::min(_Size.x, _Size.y) * GlyphRadiusScale);
  const ImU32 Colour   = GetGlyphColour(IsHovered);
  const bool  IsClosed = m_IsChecked || m_IsInherited;

  auto & DrawList = *ImGui::GetWindowDrawList();

  switch (m_Glyph)
  {
    case EToggleGlyph::Eye:
      DrawEyeGlyph(DrawList, Center, Radius, Colour, IsClosed);
      break;

    case EToggleGlyph::Lock:
      DrawLockGlyph(DrawList, Center, Radius, Colour, IsClosed);
      break;
  }

  if (!IsClicked)
    return;

  m_IsChecked = !m_IsChecked;

  if (m_ToggleCallback)
    m_ToggleCallback(m_IsChecked);
}

//
// Setup
//

CIconToggle & CIconToggle::SetChecked(bool _IsChecked) noexcept
{
  m_IsChecked = _IsChecked;
  return *this;
}

CIconToggle & CIconToggle::SetInherited(bool _IsInherited) noexcept
{
  m_IsInherited = _IsInherited;
  return *this;
}

CIconToggle & CIconToggle::OnToggled(std::function<void(bool)> _Callback)
{
  m_ToggleCallback = std::move(_Callback);
  return *this;
}

//
// Interface
//

bool CIconToggle::IsChecked() const noexcept
{
  return m_IsChecked;
}

//
// Implementation
//

ImU32 CIconToggle::GetGlyphColour(bool _IsHovered) const
{
  if (m_IsChecked || _IsHovered)
    return ImGui::GetColorU32(ImGuiCol_Text);

  if (m_IsInherited)
    return ImGui::GetColorU32(ImGuiCol_TextDisabled);

  return ImGui::GetColorU32(ImGuiCol_TextDisabled, InactiveGlyphAlpha);
}

} // namespace editor::ui
