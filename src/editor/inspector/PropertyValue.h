#pragma once

#include "editor/assets/AssetReference.h"

#include <OgreColourValue.h>
#include <OgreQuaternion.h>
#include <OgreVector.h>

#include <cstddef>
#include <string>
#include <variant>

namespace editor
{

using TPropertyValue = std::variant<std::monostate, bool, float, std::size_t, std::string, Ogre::Vector3, Ogre::Quaternion, Ogre::ColourValue, TAssetReference>;

template <class TField>
bool AssignPropertyValue(TField & _Field, const TPropertyValue & _Value);

//
// Template implementation
//

template <class TField>
bool AssignPropertyValue(TField & _Field, const TPropertyValue & _Value)
{
  const auto * Value = std::get_if<TField>(&_Value);
  if (!Value)
    return false;

  _Field = *Value;
  return true;
}

} // namespace editor
