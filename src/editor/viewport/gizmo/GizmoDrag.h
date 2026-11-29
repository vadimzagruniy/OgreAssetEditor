#pragma once

#include "editor/viewport/gizmo/GizmoHandle.h"
#include "editor/viewport/gizmo/GizmoSpace.h"

#include <OgreQuaternion.h>
#include <OgreVector.h>

#include <array>

namespace editor
{

struct TGizmoDrag
{
  EGizmoHandle                 Handle         = EGizmoHandle::None;
  EGizmoSpace                  Space          = EGizmoSpace::World;
  Ogre::Vector3                Position       = Ogre::Vector3::ZERO;
  Ogre::Quaternion             Orientation    = Ogre::Quaternion::IDENTITY;
  Ogre::Vector3                Scale          = Ogre::Vector3::UNIT_SCALE;
  std::array<Ogre::Vector3, 3> Axes           = {Ogre::Vector3::UNIT_X, Ogre::Vector3::UNIT_Y, Ogre::Vector3::UNIT_Z};
  std::array<bool, 3>          ActiveAxes     = {false, false, false};
  Ogre::Vector3                Axis           = Ogre::Vector3::UNIT_X;
  Ogre::Vector3                StartPoint     = Ogre::Vector3::ZERO;
  float                        StartParameter = 0.0f;
  float                        StartMouseX    = 0.0f;
  float                        PreviousAngle  = 0.0f;
  float                        Angle          = 0.0f;
  float                        AngleSign      = 1.0f;
  bool                         IsCanceled     = false;
};

} // namespace editor
