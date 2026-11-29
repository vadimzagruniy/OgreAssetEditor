#pragma once

#include <memory>
#include <vector>

namespace editor
{

class CEditorSettings;
class ISnapProvider;
struct TTransformManipulation;

class CSnapService final
{
public: // Constructor/Destructor

  explicit CSnapService(std::shared_ptr<const CEditorSettings> _Settings);

  ~CSnapService();

  CSnapService(const CSnapService &) = delete;

  CSnapService & operator=(const CSnapService &) = delete;

public: // Interface

  void Register(std::shared_ptr<const ISnapProvider> _Provider, int _Priority);

  void Snap(TTransformManipulation & _Manipulation) const;

private: // Types

  struct TProviderEntry
  {
    std::shared_ptr<const ISnapProvider> Provider;
    int                                  Priority = 0;
  };

private: // Attributes

  std::shared_ptr<const CEditorSettings> m_Settings;
  std::vector<TProviderEntry>            m_Providers;
};

} // namespace editor
