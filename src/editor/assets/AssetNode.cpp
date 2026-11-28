#include "editor/assets/AssetNode.h"

#include <algorithm>

namespace editor
{

bool TAssetNode::HasSubfolders() const
{
  return std::any_of(Children.begin(), Children.end(), [](const TAssetNode & _Child)
  {
    return _Child.IsDirectory;
  });
}

} // namespace editor
