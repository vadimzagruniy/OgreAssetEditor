#pragma once

#include "editor/viewport/snapping/SnapSettings.h"

namespace editor
{

class CEditorSettings final
{
public: // Constructor

  CEditorSettings();

public: // Interface

  const TSnapSettings & GetSnapSettings() const noexcept;

  void SetSnapSettings(const TSnapSettings & _Settings);

private: // Attributes

  TSnapSettings m_SnapSettings;
};

} // namespace editor
