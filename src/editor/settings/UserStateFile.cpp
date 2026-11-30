#include "editor/settings/UserStateFile.h"
#include "core/utils/FileUtils.h"
#include "core/utils/PathUtils.h"

#include <cstdint>
#include <system_error>

namespace editor
{

namespace
{

constexpr std::int64_t FileVersion = 1;

} // namespace

//
// Constructor/Destructor
//

CUserStateFile::CUserStateFile():
  m_FilePath(),
  m_Sections(TJson::object()),
  m_IsModified(false)
{
  // Empty
}

CUserStateFile::~CUserStateFile() = default;

//
// Interface
//

bool CUserStateFile::Load(const std::filesystem::path & _FilePath, std::string & _Error)
{
  m_FilePath   = _FilePath;
  m_Sections   = TJson::object();
  m_IsModified = false;

  std::error_code ErrorCode;
  if (!std::filesystem::exists(m_FilePath, ErrorCode))
    return true;

  std::string Text;
  if (!core::ReadFileText(m_FilePath, Text, _Error))
    return false;

  return ReadSections(Text, _Error);
}

bool CUserStateFile::Save(std::string & _Error)
{
  if (!m_IsModified || m_FilePath.empty())
    return true;

  std::error_code ErrorCode;
  std::filesystem::create_directories(m_FilePath.parent_path(), ErrorCode);
  if (ErrorCode)
  {
    _Error = "Could not create " + core::PathToUtf8(m_FilePath.parent_path()) + ": " + ErrorCode.message();
    return false;
  }

  TJson Root = TJson::object();
  Root["version"]  = FileVersion;
  Root["sections"] = m_Sections;

  const std::string Text = Root.dump(2, ' ', false, TJson::error_handler_t::replace) + "\n";
  if (!core::WriteFileAtomic(m_FilePath, Text, _Error))
    return false;

  m_IsModified = false;

  return true;
}

TJson CUserStateFile::GetSection(const std::string & _Name) const
{
  const auto Section = m_Sections.find(_Name);
  if (Section == m_Sections.end())
    return TJson::object();

  return *Section;
}

void CUserStateFile::SetSection(const std::string & _Name, const TJson & _Section)
{
  const bool IsEmpty = _Section.is_null() || ((_Section.is_object() || _Section.is_array()) && _Section.empty());

  if (IsEmpty)
  {
    m_IsModified = m_Sections.erase(_Name) > 0 || m_IsModified;
    return;
  }

  auto & Section = m_Sections[_Name];
  if (Section == _Section)
    return;

  Section      = _Section;
  m_IsModified = true;
}

//
// Implementation
//

bool CUserStateFile::ReadSections(const std::string & _Text, std::string & _Error)
{
  const auto Root = TJson::parse(_Text, nullptr, false);
  if (Root.is_discarded() || !Root.is_object())
  {
    _Error = core::PathToUtf8(m_FilePath.filename()) + " is not a valid JSON object.";
    return false;
  }

  const auto Version = Root.find("version");
  if (Version == Root.end() || !Version->is_number_integer() || Version->get<std::int64_t>() != FileVersion)
  {
    _Error = core::PathToUtf8(m_FilePath.filename()) + " has an unsupported 'version'.";
    return false;
  }

  const auto Sections = Root.find("sections");
  if (Sections == Root.end() || !Sections->is_object())
  {
    _Error = core::PathToUtf8(m_FilePath.filename()) + " has no 'sections' object.";
    return false;
  }

  m_Sections = *Sections;

  return true;
}

} // namespace editor
