#pragma once

namespace editor
{

struct TSnapSettings;
struct TTransformManipulation;

class ISnapProvider
{
public: // Destructor

  virtual ~ISnapProvider();

public: // Interface

  virtual bool Snap(const TSnapSettings & _Settings, TTransformManipulation & _Manipulation) const = 0;
};

} // namespace editor
