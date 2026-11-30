#include "editor/project/ProjectSettingsWindow.h"
#include "core/Log.h"
#include "core/utils/PathUtils.h"
#include "editor/project/Project.h"
#include "editor/ui/ToolBoxDesc.h"

#include <imgui.h>

#include <utility>

namespace editor
{

namespace
{

const ImVec4 ErrorColour(0.95f, 0.40f, 0.35f, 1.0f);

} // namespace

//
// Constructor
//

CProjectSettingsWindow::CProjectSettingsWindow(const ui::TToolBoxDesc & _Desc, std::shared_ptr<CProject> _Project, std::shared_ptr<core::CLog> _Log):
  CDockedWindow(_Desc.Title, "ProjectSettings", _Desc.Visible),
  m_Project(std::move(_Project)),
  m_Log(std::move(_Log)),
  m_NameInput("Name"),
  m_PathText(""),
  m_Error(),
  m_IsSynced(false)
{
  m_NameInput.SetWidth(ui::TSizeRule{ui::ESizeMode::Fill}).OnEditEnd([this]
  {
    ApplyName();
  });
}

//
// CWindow
//

void CProjectSettingsWindow::OnGui()
{
  SyncFromProject();

  ImGui::SeparatorText("General");

  m_NameInput.Draw();
  m_PathText.Draw();

  if (!m_Error.empty())
    ImGui::TextColored(ErrorColour, "%s", m_Error.c_str());
}

//
// Implementation
//

void CProjectSettingsWindow::SyncFromProject()
{
  if (m_IsSynced)
    return;

  m_NameInput.SetText(m_Project->GetName());
  m_PathText.SetLabel("File: " + core::PathToUtf8(m_Project->GetFilePath())).SetColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  m_IsSynced = true;
}

void CProjectSettingsWindow::ApplyName()
{
  const std::string OldName = m_Project->GetName();
  const std::string NewName = m_NameInput.GetText();
  if (NewName == OldName)
    return;

  std::string Error;
  if (m_Project->SetName(NewName, Error) && m_Project->Save(Error))
  {
    m_Error.clear();
    return;
  }

  std::string RevertError;
  m_Project->SetName(OldName, RevertError);
  m_NameInput.SetText(OldName);

  m_Error = Error;
  m_Log->Write(core::ELogLevel::Error, "Project settings: " + Error);
}

} // namespace editor
