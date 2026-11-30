#include "Editor.h"
#include "core/ActionQueue.h"
#include "core/EditorService.h"
#include "core/Log.h"
#include "core/utils/PathUtils.h"
#include "editor/assets/AssetDatabase.h"
#include "editor/assets/AssetDependencyIndex.h"
#include "editor/assets/AssetFactoryRegistry.h"
#include "editor/assets/AssetManager.h"
#include "editor/assets/AssetRecord.h"
#include "editor/assets/AssetTypeRegistry.h"
#include "editor/modules/ModulesManager.h"
#include "editor/project/Project.h"
#include "editor/project/ProjectSettingsWindow.h"
#include "editor/settings/EditorSettings.h"
#include "editor/settings/EditorUserState.h"
#include "editor/settings/ProjectUserState.h"
#include "editor/settings/RecentList.h"
#include "editor/ui/dock_layout/DockLayoutBuilder.h"
#include "editor/ui/dock_layout/DockLayoutDesc.h"
#include "editor/ui/dock_layout/DockSlot.h"
#include "editor/ui/ToolBoxDesc.h"
#include "editor/ui/WindowManager.h"
#include "editor/viewport/snapping/IncrementSnapProvider.h"
#include "editor/viewport/snapping/SnapService.h"
#include "editor/workspaces/RecentAssets.h"
#include "editor/workspaces/WorkspaceController.h"
#include "editor/workspaces/WorkspaceManager.h"
#include "editor/workspaces/WorkspaceSession.h"
#include "editor/workspaces/WorkspaceWindow.h"
#include "platform/Shell.h"

#include <imgui.h>

#include <utility>

namespace editor
{

namespace
{

constexpr const char * SettingsFileName          = "EditorSettings.json";
constexpr const char * EditorStateFileName       = "EditorState.json";
constexpr const char * SessionSectionName        = "workspaces";
constexpr const char * RecentProjectsSectionName = "recentProjects";
constexpr std::size_t  MaxRecentProjects         = 10;

} // namespace

//
// Constructor/Destructor
//

CEditor::CEditor(std::filesystem::path _ProjectPath):
  m_ProjectPath(std::move(_ProjectPath)),
  m_Log(std::make_shared<core::CLog>()),
  m_ActionQueue(std::make_shared<core::CActionQueue>()),
  m_AssetTypes(std::make_shared<CAssetTypeRegistry>()),
  m_AssetFactories(std::make_shared<CAssetFactoryRegistry>()),
  m_AssetDatabase(std::make_shared<CAssetDatabase>()),
  m_AssetDependencies(std::make_shared<CAssetDependencyIndex>(m_AssetDatabase, m_AssetTypes, m_Log)),
  m_AssetManager(std::make_shared<CAssetManager>(m_AssetTypes, m_AssetFactories, m_AssetDatabase, m_AssetDependencies, m_Log)),
  m_Project(std::make_shared<CProject>()),
  m_Settings(std::make_shared<CEditorSettings>()),
  m_EditorState(std::make_shared<CEditorUserState>()),
  m_UserState(std::make_shared<CProjectUserState>()),
  m_SnapService(std::make_shared<CSnapService>(m_Settings)),
  m_WorkspaceManager(std::make_shared<CWorkspaceManager>(m_AssetTypes, m_Log)),
  m_WindowManager(std::make_shared<ui::CWindowManager>()),
  m_WorkspaceController(std::make_shared<CWorkspaceController>(m_WorkspaceManager, m_WindowManager, m_Log)),
  m_WorkspaceWindow(std::make_unique<CWorkspaceWindow>(*m_WorkspaceManager, *m_WorkspaceController)),
  m_WorkspaceSession(std::make_unique<CWorkspaceSession>(m_WorkspaceManager, m_AssetDatabase)),
  m_RecentAssets(std::make_unique<CRecentAssets>(m_WorkspaceManager, m_AssetDatabase, m_UserState)),
  m_Services(std::make_unique<core::CEditorService>()),
  m_Modules(std::make_unique<CModulesManager>()),
  m_IsLayoutChecked(false),
  m_ResetLayoutRequested(false),
  m_IsSessionRestorePending(true)
{
  m_AssetManager->GetRemovedSignal().Connect([this](const std::filesystem::path & _Path)
  {
    m_WorkspaceManager->CloseAssets(_Path);
  });

  m_AssetManager->GetRenamedSignal().Connect([this](const std::filesystem::path & _OldPath, const std::filesystem::path & _NewPath)
  {
    m_WorkspaceManager->RelocateAssets(_OldPath, _NewPath, m_AssetManager->GetAssetsRoot());
  });

  m_Services->Register(m_Project);
  m_Services->Register(m_AssetManager);
  m_Services->Register(m_AssetDatabase);
  m_Services->Register(m_AssetDependencies);
  m_Services->Register(m_Settings);
  m_Services->Register(m_EditorState);
  m_Services->Register(m_UserState);
  m_Services->Register(m_SnapService);

  m_SnapService->Register(std::make_shared<CIncrementSnapProvider>(), 0);

  const ui::TToolBoxDesc ProjectSettingsDesc{"Editor", "Project Settings", false, ui::EDockSlot::Right, 1};
  m_WindowManager->RegisterToolBox(ProjectSettingsDesc, std::make_shared<CProjectSettingsWindow>(ProjectSettingsDesc, m_Project, m_Log));

  m_Services->Register(m_AssetTypes);
  m_Services->Register(m_AssetFactories);
  m_Services->Register(m_WorkspaceManager);
  m_Services->Register(m_WorkspaceController);
  m_Services->Register(m_WindowManager);
  m_Services->Register(m_Log);
  m_Services->Register(m_ActionQueue);
}

CEditor::~CEditor() = default;

//
// Interface
//

bool CEditor::Initialize(std::string & _Error)
{
  if (!OpenProject(_Error))
  {
    m_Log->Write(core::ELogLevel::Error, _Error);
    return false;
  }

  LoadUserFiles();
  RememberProject();

  std::string UserStateError;
  if (!m_UserState->Load(m_Project->GetUserStatePath(), UserStateError))
    m_Log->Write(core::ELogLevel::Warning, "Project user state is reset: " + UserStateError);

  m_RecentAssets->Load();

  if (!m_Modules->Startup(*m_Services, _Error))
  {
    m_Log->Write(core::ELogLevel::Error, _Error);
    return false;
  }

  return true;
}

void CEditor::Shutdown() noexcept
{
  SaveSession();

  m_WorkspaceManager->CloseAll();
  m_Modules->Shutdown();

  std::string UserStateError;
  if (!m_UserState->Save(UserStateError))
    m_Log->Write(core::ELogLevel::Error, "Cannot save project user state: " + UserStateError);

  SaveUserFiles();
}

void CEditor::Tick(float _DeltaTime)
{
  RestoreSession();

  m_Modules->Tick(_DeltaTime);
  m_WorkspaceManager->Tick(_DeltaTime);
}

void CEditor::Draw()
{
  HandleShortcuts();

  DrawMainMenu();
  DrawDockSpace();

  m_WorkspaceWindow->Draw();
  m_WindowManager->Draw();

  m_ActionQueue->Apply();
}

void CEditor::SetQuitCallback(std::function<void()> _Callback)
{
  m_QuitCallback = std::move(_Callback);
}

void CEditor::RequestQuit()
{
  m_WorkspaceController->ConfirmUnsavedChanges(m_QuitCallback);
}

void CEditor::HandleWindowClose()
{
  if (ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel))
    return;

  RequestQuit();
}

//
// Services
//

std::shared_ptr<CAssetManager> CEditor::GetAssetManager() const noexcept
{
  return m_AssetManager;
}

std::shared_ptr<core::CLog> CEditor::GetLog() const noexcept
{
  return m_Log;
}

//
// Implementation
//

bool CEditor::OpenProject(std::string & _Error)
{
  if (!m_Project->Open(m_ProjectPath, _Error))
    return false;

  if (!m_AssetManager->OpenProject(m_Project->GetRootPath()))
  {
    _Error = m_AssetManager->GetLastError();
    return false;
  }

  return true;
}

void CEditor::LoadUserFiles()
{
  std::filesystem::path UserFolder;
  std::string           Error;

  if (!platform::FindUserSettingsFolder(UserFolder, Error))
  {
    m_Log->Write(core::ELogLevel::Warning, "Editor settings and state are not saved: " + Error);
    return;
  }

  if (!m_Settings->Load(UserFolder / SettingsFileName, Error))
    m_Log->Write(core::ELogLevel::Warning, "Editor settings are reset: " + Error);

  if (!m_EditorState->Load(UserFolder / EditorStateFileName, Error))
    m_Log->Write(core::ELogLevel::Warning, "Editor state is reset: " + Error);
}

void CEditor::SaveUserFiles() noexcept
{
  std::string Error;
  if (!m_Settings->Save(Error))
    m_Log->Write(core::ELogLevel::Error, "Cannot save editor settings: " + Error);

  if (!m_EditorState->Save(Error))
    m_Log->Write(core::ELogLevel::Error, "Cannot save editor state: " + Error);
}

void CEditor::RememberProject()
{
  CRecentList RecentProjects(MaxRecentProjects);
  RecentProjects.Read(m_EditorState->GetSection(RecentProjectsSectionName));
  RecentProjects.Add(core::PathToUtf8(m_Project->GetFilePath()));

  m_EditorState->SetSection(RecentProjectsSectionName, RecentProjects.Write());
}

void CEditor::RestoreSession()
{
  if (!m_IsSessionRestorePending)
    return;

  m_IsSessionRestorePending = false;

  m_RecentAssets->SetRecording(false);
  m_WorkspaceSession->Restore(m_UserState->GetSection(SessionSectionName));
  m_RecentAssets->SetRecording(true);
}

void CEditor::SaveSession()
{
  if (!m_IsSessionRestorePending)
    m_UserState->SetSection(SessionSectionName, m_WorkspaceSession->Capture());
}

void CEditor::DrawMainMenu()
{
  if (!ImGui::BeginMainMenuBar())
    return;

  if (ImGui::BeginMenu("File"))
  {
    DrawRecentMenu();

    ImGui::Separator();

    if (ImGui::MenuItem("Save", "Ctrl+S", false, m_WorkspaceController->CanSaveActive()))
      m_WorkspaceController->SaveActive();

    if (ImGui::MenuItem("Refresh Assets", "F5"))
      m_AssetManager->Refresh();

    if (ImGui::MenuItem("Close Active Asset"))
      m_WorkspaceController->RequestCloseActive();

    ImGui::Separator();

    if (ImGui::MenuItem("Exit", "Esc"))
      RequestQuit();

    ImGui::EndMenu();
  }

  DrawEditMenu();

  if (ImGui::BeginMenu("Window"))
  {
    m_WindowManager->DrawMenuItems();

    ImGui::Separator();

    if (ImGui::MenuItem("Reset Layout"))
      m_ResetLayoutRequested = true;

    ImGui::EndMenu();
  }

  ImGui::EndMainMenuBar();
}

void CEditor::DrawRecentMenu()
{
  const auto Records = m_RecentAssets->GetRecords();

  if (!ImGui::BeginMenu("Open Recent", !Records.empty()))
    return;

  for (const auto & Record : Records)
  {
    if (ImGui::MenuItem(core::PathToUtf8(Record.RelativePath.filename()).c_str()))
      m_WorkspaceManager->OpenAsset(Record);

    ImGui::SetItemTooltip("%s", core::PathToUtf8(Record.RelativePath).c_str());
  }

  ImGui::EndMenu();
}

void CEditor::DrawEditMenu()
{
  if (!ImGui::BeginMenu("Edit"))
    return;

  const auto UndoName = m_WorkspaceController->GetUndoName();
  const auto RedoName = m_WorkspaceController->GetRedoName();

  if (ImGui::MenuItem(UndoName.empty() ? "Undo" : ("Undo " + UndoName).c_str(), "Ctrl+Z", false, !UndoName.empty()))
    m_WorkspaceController->UndoActive();

  if (ImGui::MenuItem(RedoName.empty() ? "Redo" : ("Redo " + RedoName).c_str(), "Ctrl+Y", false, !RedoName.empty()))
    m_WorkspaceController->RedoActive();

  ImGui::Separator();

  if (ImGui::MenuItem("Project Settings..."))
    ShowProjectSettings();

  ImGui::EndMenu();
}

void CEditor::ShowProjectSettings()
{
  const auto Window = m_WindowManager->GetToolBox(core::TypeOf<CProjectSettingsWindow>());
  if (!Window)
    return;

  Window->SetVisible(true);
  Window->RequestFocus();
}

void CEditor::HandleShortcuts()
{
  if (ImGui::Shortcut(ImGuiKey_F5, ImGuiInputFlags_RouteGlobal))
    m_AssetManager->Refresh();

  const bool IsPopupOpen = ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);

  if (!IsPopupOpen && !ImGui::GetIO().WantTextInput && ImGui::Shortcut(ImGuiKey_Escape, ImGuiInputFlags_RouteGlobal))
    RequestQuit();

  if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_S, ImGuiInputFlags_RouteGlobal))
    m_WorkspaceController->SaveActive();

  if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_Z, ImGuiInputFlags_RouteGlobal))
    m_WorkspaceController->UndoActive();

  if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_Y, ImGuiInputFlags_RouteGlobal) || ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_Z, ImGuiInputFlags_RouteGlobal))
    m_WorkspaceController->RedoActive();
}

void CEditor::DrawDockSpace()
{
  const ImGuiID DockSpaceId = ImGui::GetID("EditorDockSpace");
  const ImVec2  WorkSize    = ImGui::GetMainViewport()->WorkSize;

  // OGRE reports the viewport size to ImGui only after the first rendered frame.
  const bool HasViewportSize = WorkSize.x > 0.0f && WorkSize.y > 0.0f;

  if (HasViewportSize && !m_IsLayoutChecked)
  {
    m_IsLayoutChecked = true;

    if (!ui::CDockLayoutBuilder::HasLayout(DockSpaceId))
      m_ResetLayoutRequested = true;
  }

  if (HasViewportSize && m_ResetLayoutRequested)
  {
    m_ResetLayoutRequested = false;
    BuildDefaultLayout(DockSpaceId);
  }

  ImGui::DockSpaceOverViewport(DockSpaceId, nullptr, ImGuiDockNodeFlags_PassthruCentralNode);
}

void CEditor::BuildDefaultLayout(unsigned int _DockSpaceId)
{
  const ui::TDockLayoutDesc LayoutDesc
  {
    .LeftWidth        = 0.20f,
    .RightWidth       = 0.22f,
    .BottomHeight     = 0.25f,
    .SideBottomHeight = 0.50f
  };

  ui::CDockLayoutBuilder Builder(LayoutDesc);
  Builder.DockWindow(m_WorkspaceWindow->GetLabel(), ui::EDockSlot::Center);

  m_WindowManager->AddDefaultDocking(Builder);

  Builder.Build(_DockSpaceId);
}

} // namespace editor
