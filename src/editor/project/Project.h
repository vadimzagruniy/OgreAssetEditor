#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace editor
{

class CProject final
{
public: // Constants

  static constexpr std::string_view FileExtension = ".oproject";

public: // Constructor

  CProject();

public: // Interface

  bool Open(const std::filesystem::path & _Path, std::string & _Error);

  bool Save(std::string & _Error) const;

  const std::filesystem::path & GetFilePath() const noexcept;

  std::filesystem::path GetRootPath() const;

  std::filesystem::path GetUserStatePath() const;

  const std::string & GetName() const noexcept;

  bool SetName(const std::string & _Name, std::string & _Error);

private: // Implementation

  static bool FindProjectFile(const std::filesystem::path & _Path, std::filesystem::path & _FilePath, std::string & _Error);

  static bool FindInFolder(const std::filesystem::path & _Folder, std::filesystem::path & _FilePath, std::string & _Error);

  bool ReadProject(const std::string & _Text, std::string & _Error);

private: // Attributes

  std::filesystem::path m_FilePath;
  std::string           m_Name;
};

} // namespace editor
