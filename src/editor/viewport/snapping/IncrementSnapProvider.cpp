#include "editor/viewport/snapping/IncrementSnapProvider.h"
#include "editor/viewport/TransformManipulation.h"
#include "editor/viewport/snapping/SnapSettings.h"

#include <OgreMath.h>

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace editor
{

namespace
{

float RoundToStep(float _Value, float _Step)
{
  return std::round(_Value / _Step) * _Step;
}

} // namespace

//
// ISnapProvider
//

bool CIncrementSnapProvider::Snap(const TSnapSettings & _Settings, TTransformManipulation & _Manipulation) const
{
  if (!_Settings.IsEnabled)
    return false;

  switch (_Manipulation.Mode)
  {
    case EGizmoMode::Translate:
      SnapTranslation(_Settings.TranslateStep, _Manipulation);
      break;

    case EGizmoMode::Rotate:
      SnapRotation(_Settings.RotateStep, _Manipulation);
      break;

    case EGizmoMode::Scale:
      SnapScale(_Settings.ScaleStep, _Manipulation);
      break;
  }

  return true;
}

//
// Implementation
//

void CIncrementSnapProvider::SnapTranslation(float _Step, TTransformManipulation & _Manipulation) const
{
  if (_Step <= 0.0f)
    return;

  const bool          IsAbsolute = _Manipulation.Space == EGizmoSpace::World;
  const Ogre::Vector3 Base       = IsAbsolute ? _Manipulation.StartPosition : Ogre::Vector3::ZERO;
  Ogre::Vector3       Target     = Base + _Manipulation.Translation;

  for (std::size_t AxisIndex = 0; AxisIndex < _Manipulation.Axes.size(); ++AxisIndex)
  {
    if (!_Manipulation.ActiveAxes[AxisIndex])
      continue;

    const auto & Axis       = _Manipulation.Axes[AxisIndex];
    const float  Coordinate = Target.dotProduct(Axis);

    Target += Axis * (RoundToStep(Coordinate, _Step) - Coordinate);
  }

  _Manipulation.Translation = Target - Base;
}

void CIncrementSnapProvider::SnapRotation(float _StepDegrees, TTransformManipulation & _Manipulation) const
{
  if (_StepDegrees <= 0.0f)
    return;

  const float StepRadians = Ogre::Degree(_StepDegrees).valueRadians();

  _Manipulation.RotationAngle = RoundToStep(_Manipulation.RotationAngle, StepRadians);
}

void CIncrementSnapProvider::SnapScale(float _Step, TTransformManipulation & _Manipulation) const
{
  if (_Step <= 0.0f)
    return;

  for (std::size_t AxisIndex = 0; AxisIndex < _Manipulation.ActiveAxes.size(); ++AxisIndex)
  {
    if (_Manipulation.ActiveAxes[AxisIndex])
      _Manipulation.Scale[AxisIndex] = std::max(RoundToStep(_Manipulation.Scale[AxisIndex], _Step), _Step);
  }
}

} // namespace editor
