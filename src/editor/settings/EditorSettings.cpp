#include "editor/settings/EditorSettings.h"
#include "core/utils/FileUtils.h"
#include "core/utils/PathUtils.h"
#include "editor/utils/Json.h"
#include "editor/utils/JsonUtils.h"

#include <nlohmann/json.hpp>

#include <cstdint>
#include <system_error>

namespace editor
{

namespace
{

constexpr std::int64_t FileVersion = 1;

bool IsSameSnap(const TSnapSettings & _Left, const TSnapSettings & _Right)
{
  return _Left.IsEnabled == _Right.IsEnabled && _Left.TranslateStep == _Right.TranslateStep && _Left.RotateStep == _Right.RotateStep && _Left.ScaleStep == _Right.ScaleStep;
}

bool ReadSnap(const TJson & _Data, TSnapSettings & _Snap, std::string & _Error)
{
  TSnapSettings Snap;

  const bool IsRead = ReadBool(_Data, "enabled", Snap.IsEnabled, _Error)
                   && ReadFloat(_Data, "translateStep", Snap.TranslateStep, _Error)
                   && ReadFloat(_Data, "rotateStep", Snap.RotateStep, _Error)
                   && ReadFloat(_Data, "scaleStep", Snap.ScaleStep, _Error);

  if (!IsRead)
    return false;

  if (Snap.TranslateStep <= 0.0f || Snap.RotateStep <= 0.0f || Snap.ScaleStep <= 0.0f)
  {
    _Error = "Snap steps must be positive.";
    return false;
  }

  _Snap = Snap;

  return true;
}

TJson WriteSnap(const TSnapSettings & _Snap)
{
  TJson Data = TJson::object();

  Data["enabled"]       = _Snap.IsEnabled;
  Data["translateStep"] = _Snap.TranslateStep;
  Data["rotateStep"]    = _Snap.RotateStep;
  Data["scaleStep"]     = _Snap.ScaleStep;

  return Data;
}

} // namespace

//
// Constructor
//

CEditorSettings::CEditorSettings():
  m_FilePath(),
  m_SnapSettings(),
  m_IsModified(false)
{
  // Empty
}

//
// Interface
//

bool CEditorSettings::Load(const std::filesystem::path & _FilePath, std::string & _Error)
{
  m_FilePath     = _FilePath;
  m_SnapSettings = TSnapSettings();
  m_IsModified   = false;

  std::error_code ErrorCode;
  if (!std::filesystem::exists(m_FilePath, ErrorCode))
    return true;

  std::string Text;
  if (!core::ReadFileText(m_FilePath, Text, _Error))
    return false;

  return ReadSettings(Text, _Error);
}

bool CEditorSettings::Save(std::string & _Error)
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
  Root["version"] = FileVersion;
  Root["snap"]    = WriteSnap(m_SnapSettings);

  const std::string Text = Root.dump(2, ' ', false, TJson::error_handler_t::replace) + "\n";
  if (!core::WriteFileAtomic(m_FilePath, Text, _Error))
    return false;

  m_IsModified = false;

  return true;
}

const TSnapSettings & CEditorSettings::GetSnapSettings() const noexcept
{
  return m_SnapSettings;
}

void CEditorSettings::SetSnapSettings(const TSnapSettings & _Settings)
{
  if (IsSameSnap(m_SnapSettings, _Settings))
    return;

  m_SnapSettings = _Settings;
  m_IsModified   = true;
}

//
// Implementation
//

bool CEditorSettings::ReadSettings(const std::string & _Text, std::string & _Error)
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
    _Error = core::PathToUtf8(m_FilePath.filename()) + " has an unsupported version.";
    return false;
  }

  const auto Snap = Root.find("snap");
  if (Snap == Root.end())
    return true;

  if (!Snap->is_object())
  {
    _Error = "'snap' must be an object.";
    return false;
  }

  return ReadSnap(*Snap, m_SnapSettings, _Error);
}

} // namespace editor
