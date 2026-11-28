#include "core/utils/StringUtils.h"

#include <algorithm>
#include <cctype>

namespace editor::core
{

std::string ToLower(std::string _Text)
{
  std::transform(_Text.begin(), _Text.end(), _Text.begin(), [](unsigned char _Character)
  {
    return static_cast<char>(std::tolower(_Character));
  });

  return _Text;
}

std::string ToUpper(std::string _Text)
{
  std::transform(_Text.begin(), _Text.end(), _Text.begin(), [](unsigned char _Character)
  {
    return static_cast<char>(std::toupper(_Character));
  });

  return _Text;
}

} // namespace editor::core
