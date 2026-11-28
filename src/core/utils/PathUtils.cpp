#include "core/utils/PathUtils.h"
#include "core/utils/StringUtils.h"

#include <algorithm>
#include <cassert>
#include <iterator>
#include <utility>

namespace editor::core
{

std::string PathToUtf8(const std::filesystem::path & _Path)
{
  const auto Utf8 = _Path.u8string();
  return std::string(Utf8.begin(), Utf8.end());
}

bool IsSameOrInside(const std::filesystem::path & _Path, const std::filesystem::path & _Folder)
{
  const auto FolderDistance = std::distance(_Folder.begin(), _Folder.end());
  const auto PathDistance   = std::distance(_Path.begin(), _Path.end());

  if (FolderDistance > PathDistance)
    return false;

  return std::equal(_Folder.begin(), _Folder.end(), _Path.begin());
}

std::filesystem::path RebasePath(const std::filesystem::path & _Path, const std::filesystem::path & _OldFolder, const std::filesystem::path & _NewFolder)
{
  assert(IsSameOrInside(_Path, _OldFolder));

  auto PathElement = _Path.begin();
  std::advance(PathElement, std::distance(_OldFolder.begin(), _OldFolder.end()));

  std::filesystem::path Result = _NewFolder;

  for (; PathElement != _Path.end(); ++PathElement)
    Result /= *PathElement;

  return Result;
}

std::string NormalizeExtension(std::string _Extension)
{
  if (!_Extension.empty() && _Extension.front() != '.')
    _Extension.insert(_Extension.begin(), '.');

  return ToLower(std::move(_Extension));
}

} // namespace editor::core
