#include "core/utils/FileUtils.h"
#include "core/utils/PathUtils.h"

#include <fstream>
#include <iterator>
#include <system_error>

namespace editor::core
{

namespace
{

bool WriteWholeFile(const std::filesystem::path & _Path, std::string_view _Content)
{
  std::ofstream File(_Path, std::ios::binary | std::ios::trunc);
  File.write(_Content.data(), static_cast<std::streamsize>(_Content.size()));
  File.close();

  return static_cast<bool>(File);
}

} // namespace

bool ReadFileText(const std::filesystem::path & _Path, std::string & _Text, std::string & _Error)
{
  std::ifstream File(_Path, std::ios::binary);
  if (!File)
  {
    _Error = "Cannot open " + PathToUtf8(_Path.filename());
    return false;
  }

  _Text.assign(std::istreambuf_iterator<char>(File), std::istreambuf_iterator<char>());

  return true;
}

bool WriteFileAtomic(const std::filesystem::path & _Path, std::string_view _Content, std::string & _Error)
{
  auto TempPath = _Path;
  TempPath += ".tmp";

  std::error_code ErrorCode;

  if (!WriteWholeFile(TempPath, _Content))
  {
    std::filesystem::remove(TempPath, ErrorCode);
    _Error = "Could not write " + PathToUtf8(_Path.filename());
    return false;
  }

  std::filesystem::rename(TempPath, _Path, ErrorCode);
  if (!ErrorCode)
    return true;

  _Error = "Could not replace " + PathToUtf8(_Path.filename()) + ": " + ErrorCode.message();

  std::filesystem::remove(TempPath, ErrorCode);

  return false;
}

std::filesystem::path MakeUniquePath(const std::filesystem::path & _Folder, const std::string & _Stem, const std::string & _Extension)
{
  std::error_code       ErrorCode;
  std::filesystem::path Candidate = _Folder / (_Stem + _Extension);

  for (int Index = 2; std::filesystem::exists(Candidate, ErrorCode); ++Index)
    Candidate = _Folder / (_Stem + " " + std::to_string(Index) + _Extension);

  return Candidate;
}

} // namespace editor::core
