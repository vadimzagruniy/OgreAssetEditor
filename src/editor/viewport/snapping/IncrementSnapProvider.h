#pragma once

#include "editor/viewport/snapping/ISnapProvider.h"

namespace editor
{

class CIncrementSnapProvider final:
  public ISnapProvider
{
public: // ISnapProvider

  bool Snap(const TSnapSettings & _Settings, TTransformManipulation & _Manipulation) const override;

private: // Implementation

  void SnapTranslation(float _Step, TTransformManipulation & _Manipulation) const;

  void SnapRotation(float _StepDegrees, TTransformManipulation & _Manipulation) const;

  void SnapScale(float _Step, TTransformManipulation & _Manipulation) const;
};

} // namespace editor
