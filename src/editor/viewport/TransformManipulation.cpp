#include "editor/viewport/TransformManipulation.h"

namespace editor
{

Ogre::Affine3 TTransformManipulation::MakeTransform() const
{
  switch (Mode)
  {
    case EGizmoMode::Translate:
      return Ogre::Affine3(StartPosition + Translation, StartOrientation, StartScale);

    case EGizmoMode::Rotate:
      return Ogre::Affine3(StartPosition, Ogre::Quaternion(Ogre::Radian(RotationAngle), RotationAxis) * StartOrientation, StartScale);

    case EGizmoMode::Scale:
      return Ogre::Affine3(StartPosition, StartOrientation, Scale);
  }

  return Ogre::Affine3(StartPosition, StartOrientation, StartScale);
}

} // namespace editor
