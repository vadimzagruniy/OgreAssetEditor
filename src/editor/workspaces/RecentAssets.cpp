#include "editor/workspaces/RecentAssets.h"
#include "editor/assets/AssetDatabase.h"
#include "editor/assets/AssetId.h"
#include "editor/assets/AssetRecord.h"
#include "editor/settings/ProjectUserState.h"
#include "editor/workspaces/WorkspaceManager.h"

#include <string>
#include <utility>

namespace editor
{

namespace
{

constexpr std::size_t  MaxRecentAssets = 10;
constexpr const char * SectionName     = "recentAssets";

} // namespace

//
// Constructor/Destructor
//

CRecentAssets::CRecentAssets(std::shared_ptr<CWorkspaceManager> _WorkspaceManager, std::shared_ptr<const CAssetDatabase> _Assets, std::shared_ptr<CProjectUserState> _UserState):
  m_WorkspaceManager(std::move(_WorkspaceManager)),
  m_Assets(std::move(_Assets)),
  m_UserState(std::move(_UserState)),
  m_List(MaxRecentAssets),
  m_OpenedConnection(0),
  m_IsRecording(true)
{
  m_OpenedConnection = m_WorkspaceManager->GetOpenedSignal().Connect([this](const TAssetRecord & _Asset)
  {
    OnAssetOpened(_Asset);
  });
}

CRecentAssets::~CRecentAssets()
{
  m_WorkspaceManager->GetOpenedSignal().Disconnect(m_OpenedConnection);
}

//
// Interface
//

void CRecentAssets::Load()
{
  m_List.Read(m_UserState->GetSection(SectionName));
}

void CRecentAssets::SetRecording(bool _IsRecording) noexcept
{
  m_IsRecording = _IsRecording;
}

std::vector<TAssetRecord> CRecentAssets::GetRecords() const
{
  std::vector<TAssetRecord> Records;

  for (const auto & Key : m_List.GetItems())
  {
    TAssetId     AssetId;
    TAssetRecord Record;

    if (TAssetId::FromString(Key, AssetId) && m_Assets->FindById(AssetId, Record))
      Records.push_back(std::move(Record));
  }

  return Records;
}

//
// Events
//

void CRecentAssets::OnAssetOpened(const TAssetRecord & _Asset)
{
  if (!m_IsRecording || !_Asset.Id.IsValid())
    return;

  m_List.Add(_Asset.Id.ToString());
  m_UserState->SetSection(SectionName, m_List.Write());
}

} // namespace editor
