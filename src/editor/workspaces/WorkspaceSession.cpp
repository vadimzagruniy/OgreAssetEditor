#include "editor/workspaces/WorkspaceSession.h"
#include "editor/assets/AssetDatabase.h"
#include "editor/assets/AssetId.h"
#include "editor/assets/AssetRecord.h"
#include "editor/documents/AssetDocument.h"
#include "editor/workspaces/EditorWorkspace.h"
#include "editor/workspaces/IAttachedEditor.h"
#include "editor/workspaces/WorkspaceManager.h"

#include <nlohmann/json.hpp>

#include <string>
#include <utility>

namespace editor
{

namespace
{

const std::string OpenKey     = "open";
const std::string ActiveKey   = "active";
const std::string IdKey       = "id";
const std::string AttachedKey = "attached";

bool FindRecord(const CAssetDatabase & _Assets, const TJson & _AssetId, TAssetRecord & _Record)
{
  TAssetId AssetId;

  return _AssetId.is_string() && TAssetId::FromString(_AssetId.get<std::string>(), AssetId) && _Assets.FindById(AssetId, _Record);
}

} // namespace

//
// Constructor
//

CWorkspaceSession::CWorkspaceSession(std::shared_ptr<CWorkspaceManager> _WorkspaceManager, std::shared_ptr<const CAssetDatabase> _Assets):
  m_WorkspaceManager(std::move(_WorkspaceManager)),
  m_Assets(std::move(_Assets))
{
  // Empty
}

//
// Interface
//

TJson CWorkspaceSession::Capture() const
{
  TJson Workspaces = TJson::array();

  for (const auto & Workspace : m_WorkspaceManager->GetWorkspaces())
  {
    if (Workspace->GetDocument().GetRecord().Id.IsValid())
      Workspaces.push_back(CaptureWorkspace(*Workspace));
  }

  TJson Data = TJson::object();
  if (Workspaces.empty())
    return Data;

  Data[OpenKey] = std::move(Workspaces);

  if (const auto * Active = m_WorkspaceManager->GetActive())
    Data[ActiveKey] = Active->GetDocument().GetRecord().Id.ToString();

  return Data;
}

void CWorkspaceSession::Restore(const TJson & _Data)
{
  const auto Workspaces = _Data.find(OpenKey);
  if (Workspaces == _Data.end() || !Workspaces->is_array())
    return;

  for (const auto & Workspace : *Workspaces)
    RestoreWorkspace(Workspace);

  if (const auto Active = _Data.find(ActiveKey); Active != _Data.end())
    ActivateAsset(*Active);
}

//
// Implementation
//

TJson CWorkspaceSession::CaptureWorkspace(const CEditorWorkspace & _Workspace)
{
  TJson Data = TJson::object();
  Data[IdKey] = _Workspace.GetDocument().GetRecord().Id.ToString();

  TJson AttachedIds = TJson::array();

  for (const auto & Editor : _Workspace.GetAttachedEditors())
  {
    const auto & AssetId = Editor->GetDocument().GetRecord().Id;
    if (AssetId.IsValid())
      AttachedIds.push_back(AssetId.ToString());
  }

  if (!AttachedIds.empty())
    Data[AttachedKey] = std::move(AttachedIds);

  return Data;
}

void CWorkspaceSession::RestoreWorkspace(const TJson & _Workspace)
{
  if (!_Workspace.is_object())
    return;

  const auto AssetId = _Workspace.find(IdKey);
  if (AssetId == _Workspace.end())
    return;

  if (!OpenAsset(*AssetId))
    return;

  const auto AttachedIds = _Workspace.find(AttachedKey);
  if (AttachedIds == _Workspace.end() || !AttachedIds->is_array())
    return;

  for (const auto & AttachedId : *AttachedIds)
    OpenAsset(AttachedId);
}

bool CWorkspaceSession::OpenAsset(const TJson & _AssetId)
{
  TAssetRecord Record;

  return FindRecord(*m_Assets, _AssetId, Record) && m_WorkspaceManager->OpenAsset(Record);
}

void CWorkspaceSession::ActivateAsset(const TJson & _AssetId)
{
  TAssetRecord Record;
  if (!FindRecord(*m_Assets, _AssetId, Record))
    return;

  if (const auto Index = m_WorkspaceManager->FindWorkspace(Record.AbsolutePath))
    m_WorkspaceManager->SetActive(*Index);
}

} // namespace editor
