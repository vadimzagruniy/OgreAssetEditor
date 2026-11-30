#include "SceneOutlinerFilter.h"
#include "modules/scene/model/SceneGraph.h"
#include "modules/scene/model/SceneNode.h"

namespace editor
{

//
// Constructor
//

CSceneOutlinerFilter::CSceneOutlinerFilter():
  m_MatchedNodes(),
  m_VisibleNodes(),
  m_GraphRevision(0),
  m_IsActive(false),
  m_IsValid(false)
{
  // Empty
}

//
// Interface
//

void CSceneOutlinerFilter::Invalidate() noexcept
{
  m_IsValid = false;
}

bool CSceneOutlinerFilter::IsActive() const noexcept
{
  return m_IsActive;
}

void CSceneOutlinerFilter::Update(const CSceneGraph & _Graph, const TMatcher & _Matcher)
{
  m_IsActive = static_cast<bool>(_Matcher);

  if (!m_IsActive || (m_IsValid && m_GraphRevision == _Graph.GetRevision()))
    return;

  m_MatchedNodes.clear();
  m_VisibleNodes.clear();

  for (const auto & Name : _Graph.GetNodeNames())
  {
    if (!_Matcher(Name))
      continue;

    m_MatchedNodes.insert(Name);
    AddWithAncestors(_Graph, Name);
  }

  m_GraphRevision = _Graph.GetRevision();
  m_IsValid       = true;
}

bool CSceneOutlinerFilter::IsVisible(const std::string & _Name) const
{
  return !m_IsActive || m_VisibleNodes.contains(_Name);
}

bool CSceneOutlinerFilter::IsMatch(const std::string & _Name) const
{
  return !m_IsActive || m_MatchedNodes.contains(_Name);
}

//
// Implementation
//

void CSceneOutlinerFilter::AddWithAncestors(const CSceneGraph & _Graph, const std::string & _Name)
{
  for (std::string Current = _Name; !Current.empty(); Current = _Graph.GetNode(Current).GetParentName())
  {
    if (!m_VisibleNodes.insert(Current).second)
      return;
  }
}

} // namespace editor
