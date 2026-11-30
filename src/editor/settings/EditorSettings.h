#pragma once

#include "editor/viewport/snapping/SnapSettings.h"

#include <filesystem>
#include <string>

namespace editor
{

class CEditorSettings final
{
public: // Constructor

  CEditorSettings();

public: // Interface

  bool Load(const std::filesystem::path & _FilePath, std::string & _Error);

  bool Save(std::string & _Error);

  const TSnapSettings & GetSnapSettings() const noexcept;

  void SetSnapSettings(const TSnapSettings & _Settings);

private: // Implementation

  bool ReadSettings(const std::string & _Text, std::string & _Error);

private: // Attributes

  std::filesystem::path m_FilePath;
  TSnapSettings         m_SnapSettings;
  bool                  m_IsModified;
};

} // namespace editor
