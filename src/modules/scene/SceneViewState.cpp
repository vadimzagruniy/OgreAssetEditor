#include "SceneViewState.h"
#include "model/SceneGraph.h"
#include "model/SceneNode.h"

#include <nlohmann/json.hpp>

namespace editor
{

namespace
{

const std::string HiddenKey = "hidden";
const std::string LockedKey = "locked";

void ReadNames(const TJson & _Data, const std::string & _Key, const CSceneGraph & _Graph, std::set<std::string> & _Names)
{
  const auto Field = _Data.find(_Key);
  if (Field == _Data.end() || !Field->is_array())
    return;

  for (const auto & Item : *Field)
  {
    if (Item.is_string() && _Graph.HasNode(Item.get<std::string>()))
      _Names.insert(Item.get<std::string>());
  }
}

void WriteNames(TJson & _Data, const std::string & _Key, const CSceneGraph & _Graph, const std::set<std::string> & _Names)
{
  TJson Items = TJson::array();

  for (const auto & Name : _Names)
  {
    if (_Graph.HasNode(Name))
      Items.push_back(Name);
  }

  if (!Items.empty())
    _Data[_Key] = std::move(Items);
}

} // namespace

//
// Constructor
//

CSceneViewState::CSceneViewState():
  m_HiddenNodes(),
  m_LockedNodes(),
  m_IsolatedNode(),
  m_Revision(0)
{
  // Empty
}

//
// Interface
//

std::uint64_t CSceneViewState::GetRevision() const noexcept
{
  return m_Revision;
}

bool CSceneViewState::IsHidden(const std::string & _Name) const
{
  return m_HiddenNodes.contains(_Name);
}

bool CSceneViewState::IsLocked(const std::string & _Name) const
{
  return m_LockedNodes.contains(_Name);
}

bool CSceneViewState::IsIsolating() const noexcept
{
  return !m_IsolatedNode.empty();
}

const std::string & CSceneViewState::GetIsolatedNode() const noexcept
{
  return m_IsolatedNode;
}

bool CSceneViewState::IsHiddenInView(const CSceneGraph & _Graph, const std::string & _Name) const
{
  if (IsIsolating() && !_Graph.IsSameOrDescendant(_Name, m_IsolatedNode))
    return true;

  return HasSelfOrAncestor(_Graph, _Name, m_HiddenNodes);
}

bool CSceneViewState::IsLockedInView(const CSceneGraph & _Graph, const std::string & _Name) const
{
  return HasSelfOrAncestor(_Graph, _Name, m_LockedNodes);
}

bool CSceneViewState::IsPickable(const CSceneGraph & _Graph, const std::string & _Name) const
{
  return !IsHiddenInView(_Graph, _Name) && !IsLockedInView(_Graph, _Name);
}

void CSceneViewState::SetHidden(const std::string & _Name, bool _IsHidden)
{
  SetFlag(m_HiddenNodes, _Name, _IsHidden, m_Revision);
}

void CSceneViewState::SetLocked(const std::string & _Name, bool _IsLocked)
{
  SetFlag(m_LockedNodes, _Name, _IsLocked, m_Revision);
}

void CSceneViewState::ShowAll()
{
  if (m_HiddenNodes.empty() && !IsIsolating())
    return;

  m_HiddenNodes.clear();
  m_IsolatedNode.clear();
  ++m_Revision;
}

void CSceneViewState::Isolate(const std::string & _Name)
{
  if (_Name.empty() || m_IsolatedNode == _Name)
    return;

  m_IsolatedNode = _Name;
  ++m_Revision;
}

void CSceneViewState::ExitIsolation()
{
  if (!IsIsolating())
    return;

  m_IsolatedNode.clear();
  ++m_Revision;
}

void CSceneViewState::RenameNode(const std::string & _Name, const std::string & _NewName)
{
  if (m_HiddenNodes.erase(_Name) > 0)
    m_HiddenNodes.insert(_NewName);

  if (m_LockedNodes.erase(_Name) > 0)
    m_LockedNodes.insert(_NewName);

  if (m_IsolatedNode == _Name)
    m_IsolatedNode = _NewName;

  ++m_Revision;
}

void CSceneViewState::Read(const TJson & _Data, const CSceneGraph & _Graph)
{
  m_HiddenNodes.clear();
  m_LockedNodes.clear();
  m_IsolatedNode.clear();
  ++m_Revision;

  if (!_Data.is_object())
    return;

  ReadNames(_Data, HiddenKey, _Graph, m_HiddenNodes);
  ReadNames(_Data, LockedKey, _Graph, m_LockedNodes);
}

TJson CSceneViewState::Write(const CSceneGraph & _Graph) const
{
  TJson Data = TJson::object();

  WriteNames(Data, HiddenKey, _Graph, m_HiddenNodes);
  WriteNames(Data, LockedKey, _Graph, m_LockedNodes);

  return Data;
}

//
// Implementation
//

bool CSceneViewState::HasSelfOrAncestor(const CSceneGraph & _Graph, const std::string & _Name, const std::set<std::string> & _Names)
{
  if (_Names.empty() || !_Graph.HasNode(_Name))
    return false;

  for (std::string Current = _Name; !Current.empty(); Current = _Graph.GetNode(Current).GetParentName())
  {
    if (_Names.contains(Current))
      return true;
  }

  return false;
}

void CSceneViewState::SetFlag(std::set<std::string> & _Names, const std::string & _Name, bool _IsSet, std::uint64_t & _Revision)
{
  const bool IsChanged = _IsSet ? _Names.insert(_Name).second : _Names.erase(_Name) > 0;
  if (IsChanged)
    ++_Revision;
}

} // namespace editor
