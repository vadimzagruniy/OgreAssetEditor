#pragma once

#include "editor/settings/RecentList.h"

#include <cstddef>
#include <memory>
#include <vector>

namespace editor
{

class CAssetDatabase;
class CProjectUserState;
class CWorkspaceManager;
struct TAssetRecord;

class CRecentAssets final
{
public: // Constructor/Destructor

  CRecentAssets(std::shared_ptr<CWorkspaceManager> _WorkspaceManager, std::shared_ptr<const CAssetDatabase> _Assets, std::shared_ptr<CProjectUserState> _UserState);

  ~CRecentAssets();

  CRecentAssets(const CRecentAssets &) = delete;

  CRecentAssets & operator=(const CRecentAssets &) = delete;

public: // Interface

  void Load();

  void SetRecording(bool _IsRecording) noexcept;

  std::vector<TAssetRecord> GetRecords() const;

private: // Events

  void OnAssetOpened(const TAssetRecord & _Asset);

private: // Attributes

  std::shared_ptr<CWorkspaceManager>    m_WorkspaceManager;
  std::shared_ptr<const CAssetDatabase> m_Assets;
  std::shared_ptr<CProjectUserState>    m_UserState;
  CRecentList                           m_List;
  std::size_t                           m_OpenedConnection;
  bool                                  m_IsRecording;
};

} // namespace editor
