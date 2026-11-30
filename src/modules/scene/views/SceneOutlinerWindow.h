#pragma once

#include "editor/ui/DockedWindow.h"
#include "editor/ui/elements/IconToggle.h"
#include "modules/scene/views/SceneOutlinerFilter.h"

#include <array>
#include <memory>
#include <string>
#include <vector>

namespace editor
{

namespace ui
{
class CComboBox;
struct TToolBoxDesc;
} // namespace ui

class CSceneDocument;
class CSceneGraph;
class CSceneViewState;
class ISceneEditorPresenter;

class CSceneOutlinerWindow final:
  public ui::CDockedWindow
{
public: // Constructor

  CSceneOutlinerWindow(const ui::TToolBoxDesc & _Desc, std::shared_ptr<ISceneEditorPresenter> _Presenter);

private: // CWindow

  void OnGui() override;

private: // CDockedWindow

  void OnSearchChanged() override;

private: // Implementation

  void SetupTypeFilter();

  void UpdateFilter(const std::shared_ptr<const CSceneDocument> & _Document);

  bool MatchesFilter(const CSceneGraph & _Graph, const std::string & _Name) const;

  void UpdateTypeItems(const CSceneDocument & _Document);

  bool HasVisibleChildren(const CSceneDocument & _Document, const std::string & _Name) const;

  void DrawIsolationBar(const CSceneViewState & _ViewState);

  void DrawNode(const CSceneDocument & _Document, const CSceneViewState & _ViewState, const std::string & _Name);

  void DrawViewToggles(const CSceneDocument & _Document, const CSceneViewState & _ViewState, const std::string & _Name);

  void DrawRenameField(const CSceneDocument & _Document);

  void DrawNodeContextMenu(const std::string & _Name);

  void DrawViewMenuItems(const std::string & _Name);

  void DrawCreateMenu(const char * _Label, const std::string & _ParentName) const;

  void DrawEmptySpace(const CSceneDocument & _Document);

  void AcceptDrop(const CSceneDocument & _Document, const std::string & _ParentName) const;

  void HandleShortcuts();

  void HandleViewShortcuts(const std::string & _Selection);

  float GetGutterWidth() const;

  void BeginRename(const std::string & _Name);

private: // Attributes

  std::shared_ptr<ISceneEditorPresenter> m_Presenter;
  std::string                            m_RenamingNode;
  std::array<char, 256>                  m_RenameBuffer;
  std::string                            m_RenameError;
  bool                                   m_IsRenameFocusPending;
  std::string                            m_LastSelection;
  bool                                   m_IsRevealPending;
  float                                  m_GutterX;
  ui::CIconToggle                        m_VisibilityToggle;
  ui::CIconToggle                        m_LockToggle;
  ui::CComboBox &                        m_TypeCombo;
  std::vector<std::string>               m_TypeIds;
  std::string                            m_TypeId;
  CSceneOutlinerFilter                   m_Filter;
  std::weak_ptr<const CSceneDocument>    m_FilteredDocument;
};

} // namespace editor
