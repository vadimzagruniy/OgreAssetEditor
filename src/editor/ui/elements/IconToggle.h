#pragma once

#include "editor/ui/elements/ElementSetup.h"
#include "editor/ui/elements/ToggleGlyph.h"

#include <functional>
#include <string>

namespace editor::ui
{

class CIconToggle final:
  public CElementSetup<CIconToggle>
{
public: // Constructor

  CIconToggle(std::string _Label, EToggleGlyph _Glyph);

protected: // CElement

  ImVec2 CalcContentSize() const override;

  void OnDraw(const ImVec2 & _Size) override;

public: // Setup

  CIconToggle & SetChecked(bool _IsChecked) noexcept;

  CIconToggle & SetInherited(bool _IsInherited) noexcept;

  CIconToggle & OnToggled(std::function<void(bool)> _Callback);

public: // Interface

  bool IsChecked() const noexcept;

private: // Implementation

  ImU32 GetGlyphColour(bool _IsHovered) const;

private: // Attributes

  std::function<void(bool)> m_ToggleCallback;
  EToggleGlyph              m_Glyph;
  bool                      m_IsChecked;
  bool                      m_IsInherited;
};

} // namespace editor::ui
