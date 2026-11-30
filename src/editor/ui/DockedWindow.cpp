#include "DockedWindow.h"
#include "core/utils/StringUtils.h"
#include "editor/ui/elements/InputText.h"

#include <imgui.h>
#include <imgui_internal.h>

#include <utility>

namespace editor::ui
{

//
// Constructor
//

CDockedWindow::CDockedWindow(std::string _Title, const std::string & _StableId, bool _Visible):
  CWindow(_Title, _Title + "###" + _StableId),
  m_Visible(_Visible),
  m_IsTitleBarHidden(false),
  m_IsSearchEnabled(false),
  m_IsContentOpen(false),
  m_SearchBar(ELayoutDirection::Row),
  m_SearchInput(m_SearchBar.Add(CInputText("##Search"))),
  m_SearchKey()
{
  m_SearchInput.SetWidth(TSizeRule{ESizeMode::Fill}).OnChanged([this](const std::string & _Text)
  {
    m_SearchKey = core::ToLower(_Text);
    OnSearchChanged();
  });
}

//
// CWindow
//

bool CDockedWindow::IsOpen() const noexcept
{
  return m_Visible;
}

bool CDockedWindow::BeginWindow()
{
  if (m_IsTitleBarHidden)
  {
    ImGuiWindowClass WindowClass;
    WindowClass.DockNodeFlagsOverrideSet = ImGuiDockNodeFlags_NoTabBar | ImGuiDockNodeFlags_NoDockingOverMe;

    ImGui::SetNextWindowClass(&WindowClass);
  }

  const bool IsBegun = ImGui::Begin(GetLabel().c_str(), &m_Visible);
  if (!IsBegun || !m_IsSearchEnabled)
    return IsBegun;

  DrawSearchBar();

  ImGui::BeginChild("##Content");
  m_IsContentOpen = true;

  return true;
}

void CDockedWindow::EndWindow(bool /*_IsBegun*/)
{
  if (m_IsContentOpen)
  {
    ImGui::EndChild();
    m_IsContentOpen = false;
  }

  ImGui::End();
}

//
// Interface
//

bool CDockedWindow::IsVisible() const noexcept
{
  return m_Visible;
}

void CDockedWindow::SetVisible(bool _Visible) noexcept
{
  m_Visible = _Visible;
}

void CDockedWindow::SetTitleBarHidden(bool _IsTitleBarHidden) noexcept
{
  m_IsTitleBarHidden = _IsTitleBarHidden;
}

//
// Search
//

void CDockedWindow::EnableSearch(std::string _Hint)
{
  m_IsSearchEnabled = true;
  m_SearchInput.SetHint(std::move(_Hint) + " (Ctrl+F)");
}

CLayout & CDockedWindow::GetSearchBar() noexcept
{
  return m_SearchBar;
}

bool CDockedWindow::IsSearchActive() const noexcept
{
  return !m_SearchKey.empty();
}

const std::string & CDockedWindow::GetSearchText() const noexcept
{
  return m_SearchInput.GetText();
}

bool CDockedWindow::MatchesSearch(std::string_view _Text) const
{
  return m_SearchKey.empty() || core::ToLower(std::string(_Text)).find(m_SearchKey) != std::string::npos;
}

//
// Implementation
//

void CDockedWindow::DrawSearchBar()
{
  if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_F))
    m_SearchInput.RequestFocus();

  m_SearchBar.Draw();

  ImGui::Separator();
}

//
// Events
//

void CDockedWindow::OnSearchChanged()
{
  // Empty
}

} // namespace editor::ui
