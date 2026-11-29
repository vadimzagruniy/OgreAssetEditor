#include "editor/settings/EditorSettings.h"

namespace editor
{

//
// Constructor
//

CEditorSettings::CEditorSettings():
  m_SnapSettings()
{
  // Empty
}

//
// Interface
//

const TSnapSettings & CEditorSettings::GetSnapSettings() const noexcept
{
  return m_SnapSettings;
}

void CEditorSettings::SetSnapSettings(const TSnapSettings & _Settings)
{
  m_SnapSettings = _Settings;
}

} // namespace editor
