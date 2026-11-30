#pragma once

#include "editor/utils/Json.h"

#include <memory>

namespace editor
{

class CAssetDatabase;
class CEditorWorkspace;
class CWorkspaceManager;

class CWorkspaceSession final
{
public: // Constructor

  CWorkspaceSession(std::shared_ptr<CWorkspaceManager> _WorkspaceManager, std::shared_ptr<const CAssetDatabase> _Assets);

public: // Interface

  TJson Capture() const;

  void Restore(const TJson & _Data);

private: // Implementation

  static TJson CaptureWorkspace(const CEditorWorkspace & _Workspace);

  void RestoreWorkspace(const TJson & _Workspace);

  bool OpenAsset(const TJson & _AssetId);

  void ActivateAsset(const TJson & _AssetId);

private: // Attributes

  std::shared_ptr<CWorkspaceManager>    m_WorkspaceManager;
  std::shared_ptr<const CAssetDatabase> m_Assets;
};

} // namespace editor
