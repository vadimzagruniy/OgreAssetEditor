#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace editor::core
{

bool ReadFileText(const std::filesystem::path & _Path, std::string & _Text, std::string & _Error);

bool WriteFileAtomic(const std::filesystem::path & _Path, std::string_view _Content, std::string & _Error);

std::filesystem::path MakeUniquePath(const std::filesystem::path & _Folder, const std::string & _Stem, const std::string & _Extension);

} // namespace editor::core
