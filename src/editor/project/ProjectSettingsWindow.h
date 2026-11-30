#pragma once

#include "editor/ui/DockedWindow.h"
#include "editor/ui/elements/InputText.h"
#include "editor/ui/elements/Text.h"

#include <memory>
#include <string>

namespace editor
{

namespace core
{
class CLog;
} // namespace core

namespace ui
{
struct TToolBoxDesc;
} // namespace ui

class CProject;

class CProjectSettingsWindow final:
  public ui::CDockedWindow
{
public: // Constructor

  CProjectSettingsWindow(const ui::TToolBoxDesc & _Desc, std::shared_ptr<CProject> _Project, std::shared_ptr<core::CLog> _Log);

private: // CWindow

  void OnGui() override;

private: // Implementation

  void SyncFromProject();

  void ApplyName();

private: // Attributes

  std::shared_ptr<CProject>   m_Project;
  std::shared_ptr<core::CLog> m_Log;
  ui::CInputText              m_NameInput;
  ui::CText                   m_PathText;
  std::string                 m_Error;
  bool                        m_IsSynced;
};

} // namespace editor
