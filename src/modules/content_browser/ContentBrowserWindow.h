#pragma once

#include "editor/ui/DockedWindow.h"

#include <memory>

namespace editor
{

namespace ui
{
class CWindowManager;
struct TToolBoxDesc;
} // namespace ui

class CContentBrowserController;
class CContentToolbarView;
class CFolderTreeView;
class CNavigationBarView;
class CAssetListView;
class CAssetGridView;
class CDeleteConfirmationView;
class CAssetReferencesView;
class CCreateAssetView;

class CContentBrowserWindow final:
  public ui::CDockedWindow
{
public: // Constructor/Destructor

  CContentBrowserWindow(const ui::TToolBoxDesc & _Desc, std::shared_ptr<CContentBrowserController> _Controller, ui::CWindowManager & _WindowManager);

  ~CContentBrowserWindow() override;

private: // CWindow

  void OnGui() override;

private: // CDockedWindow

  void OnSearchChanged() override;

private: // Attributes

  std::shared_ptr<CContentBrowserController> m_Controller;
  std::unique_ptr<CContentToolbarView>       m_ToolbarView;
  std::unique_ptr<CFolderTreeView>           m_FolderTreeView;
  std::unique_ptr<CNavigationBarView>        m_NavigationBarView;
  std::unique_ptr<CAssetListView>            m_AssetListView;
  std::unique_ptr<CAssetGridView>            m_AssetGridView;
  std::unique_ptr<CDeleteConfirmationView>   m_DeleteConfirmationView;
  std::unique_ptr<CAssetReferencesView>      m_ReferencesView;
  std::unique_ptr<CCreateAssetView>          m_CreateAssetView;
  float                                      m_SplitRatio;
};

} // namespace editor
