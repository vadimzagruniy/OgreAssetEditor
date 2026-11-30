#pragma once

#include "Window.h"
#include "editor/ui/layout/Layout.h"

#include <string>
#include <string_view>

namespace editor::ui
{

class CInputText;

class CDockedWindow:
  public CWindow
{
protected: // Constructor

  CDockedWindow(std::string _Title, const std::string & _StableId, bool _Visible = true);

public: // CWindow

  bool IsOpen() const noexcept override;

protected: // CWindow

  bool BeginWindow() override;

  void EndWindow(bool _IsBegun) override;

public: // Interface

  bool IsVisible() const noexcept;

  void SetVisible(bool _Visible) noexcept;

  void SetTitleBarHidden(bool _IsTitleBarHidden) noexcept;

protected: // Search

  void EnableSearch(std::string _Hint);

  CLayout & GetSearchBar() noexcept;

  bool IsSearchActive() const noexcept;

  const std::string & GetSearchText() const noexcept;

  bool MatchesSearch(std::string_view _Text) const;

private: // Implementation

  void DrawSearchBar();

protected: // Events

  virtual void OnSearchChanged();

private: // Attributes

  bool         m_Visible;
  bool         m_IsTitleBarHidden;
  bool         m_IsSearchEnabled;
  bool         m_IsContentOpen;
  CLayout      m_SearchBar;
  CInputText & m_SearchInput;
  std::string  m_SearchKey;
};

} // namespace editor::ui
