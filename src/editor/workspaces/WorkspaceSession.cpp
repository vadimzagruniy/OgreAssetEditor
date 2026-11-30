#include "editor/workspaces/WorkspaceSession.h"
#include "editor/assets/AssetDatabase.h"
#include "editor/assets/AssetId.h"
#include "editor/assets/AssetRecord.h"
#include "editor/documents/AssetDocument.h"
#include "editor/workspaces/EditorWorkspace.h"
#include "editor/workspaces/WorkspaceManager.h"

#include <nlohmann/json.hpp>

#include <string>
#include <utility>

namespace editor
{

namespace
{

const std::string OpenKey   = "open";
const std::string ActiveKey = "active";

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
  TJson OpenIds = TJson::array();

  for (const auto & Workspace : m_WorkspaceManager->GetWorkspaces())
  {
    const auto & AssetId = Workspace->GetDocument().GetRecord().Id;
    if (AssetId.IsValid())
      OpenIds.push_back(AssetId.ToString());
  }

  TJson Data = TJson::object();
  if (OpenIds.empty())
    return Data;

  Data[OpenKey] = std::move(OpenIds);

  if (const auto * Active = m_WorkspaceManager->GetActive())
    Data[ActiveKey] = Active->GetDocument().GetRecord().Id.ToString();

  return Data;
}

void CWorkspaceSession::Restore(const TJson & _Data)
{
  const auto OpenIds = _Data.find(OpenKey);
  if (OpenIds == _Data.end() || !OpenIds->is_array())
    return;

  for (const auto & AssetId : *OpenIds)
    OpenAsset(AssetId);

  if (const auto Active = _Data.find(ActiveKey); Active != _Data.end())
    ActivateAsset(*Active);
}

//
// Implementation
//

void CWorkspaceSession::OpenAsset(const TJson & _AssetId)
{
  TAssetRecord Record;

  if (FindRecord(*m_Assets, _AssetId, Record))
    m_WorkspaceManager->OpenAsset(Record);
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
