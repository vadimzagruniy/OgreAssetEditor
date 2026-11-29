#pragma once

namespace editor
{

struct TSnapSettings
{
  bool  IsEnabled     = false;
  float TranslateStep = 1.0f;
  float RotateStep    = 15.0f;
  float ScaleStep     = 0.1f;
};

} // namespace editor
