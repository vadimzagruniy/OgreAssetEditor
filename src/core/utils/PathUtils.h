#pragma once

#include <filesystem>
#include <string>

namespace editor::core
{

std::string PathToUtf8(const std::filesystem::path & _Path);

bool IsSameOrInside(const std::filesystem::path & _Path, const std::filesystem::path & _Folder);

std::filesystem::path RebasePath(const std::filesystem::path & _Path, const std::filesystem::path & _OldFolder, const std::filesystem::path & _NewFolder);

std::string NormalizeExtension(std::string _Extension);

} // namespace editor::core
