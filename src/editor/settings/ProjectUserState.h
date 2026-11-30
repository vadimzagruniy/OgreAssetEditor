#pragma once

#include "editor/utils/Json.h"

#include <nlohmann/json.hpp>

#include <filesystem>
#include <string>

namespace editor
{

class CProjectUserState final
{
public: // Constructor

  CProjectUserState();

  CProjectUserState(const CProjectUserState &) = delete;

  CProjectUserState & operator=(const CProjectUserState &) = delete;

public: // Interface

  bool Load(const std::filesystem::path & _ProjectRoot, std::string & _Error);

  bool Save(std::string & _Error);

  TJson GetSection(const std::string & _Name) const;

  void SetSection(const std::string & _Name, const TJson & _Section);

private: // Implementation

  static std::filesystem::path MakeFilePath(const std::filesystem::path & _ProjectRoot);

  bool ReadSections(const std::string & _Text, std::string & _Error);

private: // Attributes

  std::filesystem::path m_FilePath;
  TJson                 m_Sections;
  bool                  m_IsModified;
};

} // namespace editor
