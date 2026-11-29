#include "editor/viewport/snapping/SnapService.h"
#include "editor/settings/EditorSettings.h"
#include "editor/viewport/snapping/ISnapProvider.h"

#include <algorithm>
#include <utility>

namespace editor
{

//
// Constructor/Destructor
//

CSnapService::CSnapService(std::shared_ptr<const CEditorSettings> _Settings):
  m_Settings(std::move(_Settings))
{
  // Empty
}

CSnapService::~CSnapService() = default;

//
// Interface
//

void CSnapService::Register(std::shared_ptr<const ISnapProvider> _Provider, int _Priority)
{
  m_Providers.push_back({std::move(_Provider), _Priority});

  std::stable_sort(m_Providers.begin(), m_Providers.end(), [](const TProviderEntry & _Left, const TProviderEntry & _Right)
  {
    return _Left.Priority > _Right.Priority;
  });
}

void CSnapService::Snap(TTransformManipulation & _Manipulation) const
{
  const auto & Settings = m_Settings->GetSnapSettings();

  for (const auto & Entry : m_Providers)
  {
    if (Entry.Provider->Snap(Settings, _Manipulation))
      return;
  }
}

} // namespace editor
