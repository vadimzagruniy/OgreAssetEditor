#pragma once

#include "editor/viewport/gizmo/GizmoMode.h"
#include "editor/viewport/gizmo/GizmoSpace.h"

#include <OgreMatrix4.h>
#include <OgreQuaternion.h>
#include <OgreRay.h>
#include <OgreVector.h>

#include <array>

namespace editor
{

struct TTransformManipulation
{
  EGizmoMode                   Mode             = EGizmoMode::Translate;
  EGizmoSpace                  Space            = EGizmoSpace::World;
  Ogre::Vector3                StartPosition    = Ogre::Vector3::ZERO;
  Ogre::Quaternion             StartOrientation = Ogre::Quaternion::IDENTITY;
  Ogre::Vector3                StartScale       = Ogre::Vector3::UNIT_SCALE;
  std::array<Ogre::Vector3, 3> Axes             = {Ogre::Vector3::UNIT_X, Ogre::Vector3::UNIT_Y, Ogre::Vector3::UNIT_Z};
  std::array<bool, 3>          ActiveAxes       = {false, false, false};
  Ogre::Vector3                Translation      = Ogre::Vector3::ZERO;
  float                        RotationAngle    = 0.0f;
  Ogre::Vector3                RotationAxis     = Ogre::Vector3::UNIT_Y;
  Ogre::Vector3                Scale            = Ogre::Vector3::UNIT_SCALE;
  Ogre::Ray                    MouseRay;

  Ogre::Affine3 MakeTransform() const;
};

} // namespace editor
