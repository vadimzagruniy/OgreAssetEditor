#pragma once

#include "editor/utils/Json.h"

#include <nlohmann/json.hpp>

#include <filesystem>
#include <string>

namespace editor
{

class CUserStateFile
{
protected: // Constructor/Destructor

  CUserStateFile();

  ~CUserStateFile();

  CUserStateFile(const CUserStateFile &) = delete;

  CUserStateFile & operator=(const CUserStateFile &) = delete;

public: // Interface

  bool Load(const std::filesystem::path & _FilePath, std::string & _Error);

  bool Save(std::string & _Error);

  TJson GetSection(const std::string & _Name) const;

  void SetSection(const std::string & _Name, const TJson & _Section);

private: // Implementation

  bool ReadSections(const std::string & _Text, std::string & _Error);

private: // Attributes

  std::filesystem::path m_FilePath;
  TJson                 m_Sections;
  bool                  m_IsModified;
};

} // namespace editor
