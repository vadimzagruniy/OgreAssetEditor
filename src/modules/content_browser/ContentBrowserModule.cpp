#include "ContentBrowserModule.h"
#include "ContentBrowserWindow.h"
#include "MissingReferencesWindow.h"
#include "core/ActionQueue.h"
#include "core/EditorService.h"
#include "core/Log.h"
#include "editor/assets/AssetDatabase.h"
#include "editor/assets/AssetDependencyIndex.h"
#include "editor/assets/AssetFactoryRegistry.h"
#include "editor/assets/AssetManager.h"
#include "editor/assets/AssetTypeRegistry.h"
#include "editor/modules/ModuleInfo.h"
#include "editor/modules/ModuleRegistry.h"
#include "editor/ui/ToolBoxDesc.h"
#include "editor/ui/WindowManager.h"
#include "editor/workspaces/WorkspaceManager.h"
#include "presenter/ContentBrowserController.h"

namespace editor
{

//
// IModule
//

const TModuleInfo & CContentBrowserModule::GetInfo() const noexcept
{
  static const TModuleInfo Info{"ContentBrowser", {}};
  return Info;
}

bool CContentBrowserModule::Startup(core::CEditorService & _Services, std::string & _Error)
{
  auto WindowManager    = _Services.GetService<ui::CWindowManager>();
  auto AssetManager     = _Services.GetService<CAssetManager>();
  auto WorkspaceManager = _Services.GetService<CWorkspaceManager>();
  auto AssetTypes       = _Services.GetService<CAssetTypeRegistry>();
  auto AssetFactories   = _Services.GetService<CAssetFactoryRegistry>();
  auto EditorLog        = _Services.GetService<core::CLog>();
  auto ActionQueue      = _Services.GetService<core::CActionQueue>();
  auto AssetDatabase    = _Services.GetService<CAssetDatabase>();
  auto Dependencies     = _Services.GetService<CAssetDependencyIndex>();

  if (!WindowManager || !AssetManager || !WorkspaceManager || !AssetTypes || !AssetFactories || !EditorLog || !ActionQueue || !AssetDatabase || !Dependencies)
  {
    _Error = "Content Browser module requires the window manager, asset manager, workspace manager, asset type registry, asset factory registry, asset database, asset dependency index, log and action queue services.";
    return false;
  }

  auto Controller = std::make_shared<CContentBrowserController>(AssetManager, std::move(AssetTypes), std::move(AssetFactories), AssetDatabase, Dependencies, WorkspaceManager, EditorLog, ActionQueue);

  m_WindowManager = std::move(WindowManager);

  const ui::TToolBoxDesc Desc{GetInfo().Name, "Content", true, ui::EDockSlot::Left, 0, true};
  m_WindowManager->RegisterToolBox(Desc, std::make_shared<CContentBrowserWindow>(Desc, std::move(Controller), *m_WindowManager));

  const ui::TToolBoxDesc MissingDesc{GetInfo().Name, "Missing References", false, ui::EDockSlot::Bottom, 2};
  m_WindowManager->RegisterToolBox(MissingDesc, std::make_shared<CMissingReferencesWindow>(MissingDesc, std::move(AssetManager), std::move(AssetDatabase), std::move(Dependencies), std::move(WorkspaceManager), std::move(ActionQueue), std::move(EditorLog), *m_WindowManager));

  return true;
}

void CContentBrowserModule::Shutdown() noexcept
{
  if (m_WindowManager)
    m_WindowManager->UnregisterModuleToolBoxes(GetInfo().Name);
}

IMPLEMENT_MODULE(CContentBrowserModule, "ContentBrowser")

} // namespace editor
