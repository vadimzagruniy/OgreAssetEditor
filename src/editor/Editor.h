#pragma once

#include <filesystem>
#include <functional>
#include <memory>
#include <string>

namespace editor
{

namespace core
{
class CActionQueue;
class CEditorService;
class CLog;
} // namespace core

namespace ui
{
class CWindowManager;
} // namespace ui

class CAssetDatabase;
class CAssetDependencyIndex;
class CAssetFactoryRegistry;
class CAssetManager;
class CAssetTypeRegistry;
class CEditorSettings;
class CEditorUserState;
class CModulesManager;
class CProject;
class CProjectUserState;
class CRecentAssets;
class CSnapService;
class CWorkspaceController;
class CWorkspaceManager;
class CWorkspaceSession;
class CWorkspaceWindow;

class CEditor
{
public: // Constructor/Destructor

  explicit CEditor(std::filesystem::path _ProjectPath);

  ~CEditor();

public: // Interface

  bool Initialize(std::string & _Error);

  void Shutdown() noexcept;

  void Tick(float _DeltaTime);

  void Draw();

  void SetQuitCallback(std::function<void()> _Callback);

  void RequestQuit();

  void HandleWindowClose();

public: // Services

  std::shared_ptr<CAssetManager> GetAssetManager() const noexcept;

  std::shared_ptr<core::CLog> GetLog() const noexcept;

private: // Implementation

  bool OpenProject(std::string & _Error);

  void LoadUserFiles();

  void SaveUserFiles() noexcept;

  void RememberProject();

  void RestoreSession();

  void SaveSession();

  void DrawMainMenu();

  void DrawRecentMenu();

  void DrawEditMenu();

  void ShowProjectSettings();

  void HandleShortcuts();

  void DrawDockSpace();

  void BuildDefaultLayout(unsigned int _DockSpaceId);

private: // Attributes

  std::filesystem::path                  m_ProjectPath;
  std::shared_ptr<core::CLog>            m_Log;
  std::shared_ptr<core::CActionQueue>    m_ActionQueue;
  std::shared_ptr<CAssetTypeRegistry>    m_AssetTypes;
  std::shared_ptr<CAssetFactoryRegistry> m_AssetFactories;
  std::shared_ptr<CAssetDatabase>        m_AssetDatabase;
  std::shared_ptr<CAssetDependencyIndex> m_AssetDependencies;
  std::shared_ptr<CAssetManager>         m_AssetManager;
  std::shared_ptr<CProject>              m_Project;
  std::shared_ptr<CEditorSettings>       m_Settings;
  std::shared_ptr<CEditorUserState>      m_EditorState;
  std::shared_ptr<CProjectUserState>     m_UserState;
  std::shared_ptr<CSnapService>          m_SnapService;
  std::shared_ptr<CWorkspaceManager>     m_WorkspaceManager;
  std::shared_ptr<ui::CWindowManager>    m_WindowManager;
  std::shared_ptr<CWorkspaceController>  m_WorkspaceController;
  std::unique_ptr<CWorkspaceWindow>      m_WorkspaceWindow;
  std::unique_ptr<CWorkspaceSession>     m_WorkspaceSession;
  std::unique_ptr<CRecentAssets>         m_RecentAssets;
  std::unique_ptr<core::CEditorService>  m_Services;
  std::unique_ptr<CModulesManager>       m_Modules;
  std::function<void()>                  m_QuitCallback;
  bool                                   m_IsLayoutChecked;
  bool                                   m_ResetLayoutRequested;
  bool                                   m_IsSessionRestorePending;
};

} // namespace editor
