#include "editor/project/Project.h"
#include "core/utils/FileUtils.h"
#include "core/utils/PathUtils.h"
#include "editor/utils/Json.h"
#include "editor/utils/JsonUtils.h"

#include <nlohmann/json.hpp>

#include <cstdint>
#include <string>
#include <system_error>

namespace editor
{

namespace
{

constexpr std::int64_t FileVersion       = 1;
constexpr const char * UserStateExtension = ".user";

} // namespace

//
// Constructor
//

CProject::CProject():
  m_FilePath(),
  m_Name()
{
  // Empty
}

//
// Interface
//

bool CProject::Open(const std::filesystem::path & _Path, std::string & _Error)
{
  std::filesystem::path FilePath;
  if (!FindProjectFile(_Path, FilePath, _Error))
    return false;

  std::string Text;
  if (!core::ReadFileText(FilePath, Text, _Error))
    return false;

  m_FilePath = FilePath;

  return ReadProject(Text, _Error);
}

bool CProject::Save(std::string & _Error) const
{
  TJson Root = TJson::object();
  Root["version"] = FileVersion;
  Root["name"]    = m_Name;

  const std::string Text = Root.dump(2, ' ', false, TJson::error_handler_t::replace) + "\n";

  return core::WriteFileAtomic(m_FilePath, Text, _Error);
}

const std::filesystem::path & CProject::GetFilePath() const noexcept
{
  return m_FilePath;
}

std::filesystem::path CProject::GetRootPath() const
{
  return m_FilePath.parent_path();
}

std::filesystem::path CProject::GetUserStatePath() const
{
  return std::filesystem::path(m_FilePath).replace_extension(UserStateExtension);
}

const std::string & CProject::GetName() const noexcept
{
  return m_Name;
}

bool CProject::SetName(const std::string & _Name, std::string & _Error)
{
  if (_Name.empty())
  {
    _Error = "Project name cannot be empty.";
    return false;
  }

  m_Name = _Name;

  return true;
}

//
// Implementation
//

bool CProject::FindProjectFile(const std::filesystem::path & _Path, std::filesystem::path & _FilePath, std::string & _Error)
{
  std::error_code ErrorCode;

  const auto Path = std::filesystem::absolute(_Path, ErrorCode).lexically_normal();
  if (ErrorCode)
  {
    _Error = "Cannot resolve project path: " + ErrorCode.message();
    return false;
  }

  if (std::filesystem::is_directory(Path, ErrorCode))
    return FindInFolder(Path, _FilePath, _Error);

  if (Path.extension() != FileExtension || !std::filesystem::is_regular_file(Path, ErrorCode))
  {
    _Error = core::PathToUtf8(Path) + " is not a project folder or a " + std::string(FileExtension) + " file.";
    return false;
  }

  _FilePath = Path;

  return true;
}

bool CProject::FindInFolder(const std::filesystem::path & _Folder, std::filesystem::path & _FilePath, std::string & _Error)
{
  std::error_code ErrorCode;
  int             FileCount = 0;

  for (const auto & Entry : std::filesystem::directory_iterator(_Folder, ErrorCode))
  {
    if (!Entry.is_regular_file(ErrorCode) || Entry.path().extension() != FileExtension)
      continue;

    _FilePath = Entry.path();
    ++FileCount;
  }

  if (ErrorCode)
  {
    _Error = "Cannot read " + core::PathToUtf8(_Folder) + ": " + ErrorCode.message();
    return false;
  }

  if (FileCount == 0)
  {
    _Error = core::PathToUtf8(_Folder) + " has no " + std::string(FileExtension) + " file.";
    return false;
  }

  if (FileCount > 1)
  {
    _Error = core::PathToUtf8(_Folder) + " has several " + std::string(FileExtension) + " files; open one of them directly.";
    return false;
  }

  return true;
}

bool CProject::ReadProject(const std::string & _Text, std::string & _Error)
{
  const auto Root = TJson::parse(_Text, nullptr, false);
  if (Root.is_discarded() || !Root.is_object())
  {
    _Error = core::PathToUtf8(m_FilePath.filename()) + " is not a valid JSON object.";
    return false;
  }

  std::int64_t Version = 0;
  if (!ReadInt64(Root, "version", Version, _Error))
    return false;

  if (Version != FileVersion)
  {
    _Error = core::PathToUtf8(m_FilePath.filename()) + " has an unsupported version " + std::to_string(Version) + ".";
    return false;
  }

  if (!ReadString(Root, "name", m_Name, _Error))
    return false;

  if (m_Name.empty())
  {
    _Error = core::PathToUtf8(m_FilePath.filename()) + " has an empty project name.";
    return false;
  }

  return true;
}

} // namespace editor
