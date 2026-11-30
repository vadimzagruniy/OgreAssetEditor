#pragma once

#include "editor/assets/AssetType.h"

#include <memory>

namespace editor
{

namespace core
{
class CLog;
} // namespace core

class CAssetDatabase;
class CEditorSettings;
class CProjectUserState;
class CSceneEditorController;
class CSceneNodeBindings;
class CSceneNodeTypes;
class CSnapService;

class CSceneAssetType final:
  public IAssetType
{
public: // Constructor

  CSceneAssetType(std::shared_ptr<CSceneEditorController> _Controller, std::shared_ptr<const CSceneNodeTypes> _NodeTypes, std::shared_ptr<const CSceneNodeBindings> _NodeBindings, std::shared_ptr<const CAssetDatabase> _Assets, std::shared_ptr<CEditorSettings> _Settings, std::shared_ptr<CProjectUserState> _UserState, std::shared_ptr<const CSnapService> _Snapping, std::shared_ptr<core::CLog> _Log);

public: // IAssetType

  const TAssetTypeInfo & GetInfo() const noexcept override;

  EAssetOpenResult OpenAsset(const TAssetRecord & _Asset, const std::string & _ResourceGroup, std::unique_ptr<CEditorWorkspace> & _Workspace, std::string & _Error) const override;

  bool CollectDependencies(const TAssetRecord & _Asset, std::vector<TAssetReference> & _DependencyRefs, std::string & _Error) const override;

  bool ReplaceDependency(const TAssetRecord & _Asset, const TAssetReference & _OldRef, const TAssetReference & _NewRef, bool & _IsChanged, std::string & _Error) const override;

private: // Attributes

  std::shared_ptr<CSceneEditorController>   m_Controller;
  std::shared_ptr<const CSceneNodeTypes>    m_NodeTypes;
  std::shared_ptr<const CSceneNodeBindings> m_NodeBindings;
  std::shared_ptr<const CAssetDatabase>     m_Assets;
  std::shared_ptr<CEditorSettings>          m_Settings;
  std::shared_ptr<CProjectUserState>        m_UserState;
  std::shared_ptr<const CSnapService>       m_Snapping;
  std::shared_ptr<core::CLog>               m_Log;
};

} // namespace editor
