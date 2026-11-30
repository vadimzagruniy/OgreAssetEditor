#include "SceneOutlinerWindow.h"
#include "editor/assets/AssetPayload.h"
#include "editor/ui/DragPayload.h"
#include "editor/ui/DropPayload.h"
#include "editor/ui/elements/ComboBox.h"
#include "editor/ui/elements/ToggleGlyph.h"
#include "editor/ui/ToolBoxDesc.h"
#include "modules/scene/model/SceneGraph.h"
#include "modules/scene/model/SceneNode.h"
#include "modules/scene/model/SceneNodeTypes.h"
#include "modules/scene/presenter/ISceneEditorPresenter.h"
#include "modules/scene/SceneDocument.h"
#include "modules/scene/SceneTemplatePayload.h"
#include "modules/scene/SceneViewState.h"

#include <imgui.h>
#include <imgui_internal.h>

#include <algorithm>
#include <optional>
#include <utility>

namespace editor
{

namespace
{

const ui::CDragPayload & GetNodePayload()
{
  static const ui::CDragPayload Payload("SCENE_NODE");
  return Payload;
}

constexpr ImGuiTreeNodeFlags NodeFlags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick | ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_SpanAvailWidth;

const ImVec4 ErrorColour(0.95f, 0.40f, 0.35f, 1.0f);

constexpr float ToggleSpacing       = 2.0f;
constexpr float TypeComboWidthScale = 7.0f;

} // namespace

//
// Constructor
//

CSceneOutlinerWindow::CSceneOutlinerWindow(const ui::TToolBoxDesc & _Desc, std::shared_ptr<ISceneEditorPresenter> _Presenter):
  CDockedWindow(_Desc.Title, "SceneOutliner", _Desc.Visible),
  m_Presenter(std::move(_Presenter)),
  m_RenameBuffer{},
  m_IsRenameFocusPending(false),
  m_IsRevealPending(false),
  m_GutterX(0.0f),
  m_VisibilityToggle("##Visibility", ui::EToggleGlyph::Eye),
  m_LockToggle("##Lock", ui::EToggleGlyph::Lock),
  m_TypeCombo(GetSearchBar().Add(ui::CComboBox("##Type"))),
  m_TypeIds(),
  m_TypeId(),
  m_Filter(),
  m_FilteredDocument()
{
  EnableSearch("Search");
  SetupTypeFilter();
}

//
// CWindow
//

void CSceneOutlinerWindow::OnGui()
{
  const auto Document  = m_Presenter->GetDocument();
  const auto ViewState = m_Presenter->GetViewState();
  if (!Document || !ViewState)
  {
    ImGui::TextUnformatted("No scene is open");
    return;
  }

  const std::string Selection = m_Presenter->GetSelection();
  m_IsRevealPending = Selection != m_LastSelection;
  m_LastSelection   = Selection;

  UpdateFilter(Document);
  DrawIsolationBar(*ViewState);

  m_GutterX = ImGui::GetCursorPosX();
  ImGui::Indent(GetGutterWidth());

  for (const auto & Name : Document->GetGraph().GetRootNodes())
    DrawNode(*Document, *ViewState, Name);

  ImGui::Unindent(GetGutterWidth());

  if (m_Filter.IsActive() && !HasVisibleChildren(*Document, {}))
    ImGui::TextDisabled("No matching nodes");

  if (!m_RenameError.empty())
    ImGui::TextColored(ErrorColour, "%s", m_RenameError.c_str());

  DrawEmptySpace(*Document);
  HandleShortcuts();
}

//
// CDockedWindow
//

void CSceneOutlinerWindow::OnSearchChanged()
{
  m_Filter.Invalidate();
}

//
// Implementation
//

void CSceneOutlinerWindow::SetupTypeFilter()
{
  m_TypeCombo.SetTooltip("Node type").OnSelected([this](std::size_t _TypeIndex)
  {
    m_TypeId = m_TypeIds[_TypeIndex];
    m_Filter.Invalidate();
  });
}

void CSceneOutlinerWindow::UpdateFilter(const std::shared_ptr<const CSceneDocument> & _Document)
{
  if (m_FilteredDocument.lock() != _Document)
  {
    m_FilteredDocument = _Document;
    m_Filter.Invalidate();
  }

  UpdateTypeItems(*_Document);
  m_TypeCombo.SetWidth(ImGui::GetFontSize() * TypeComboWidthScale);

  const auto & Graph = _Document->GetGraph();

  if (!IsSearchActive() && m_TypeId.empty())
  {
    m_Filter.Update(Graph, {});
    return;
  }

  m_Filter.Update(Graph, [this, &Graph](const std::string & _Name)
  {
    return MatchesFilter(Graph, _Name);
  });
}

bool CSceneOutlinerWindow::MatchesFilter(const CSceneGraph & _Graph, const std::string & _Name) const
{
  if (!m_TypeId.empty() && _Graph.GetNode(_Name).GetTypeId() != m_TypeId)
    return false;

  return MatchesSearch(_Name);
}

void CSceneOutlinerWindow::UpdateTypeItems(const CSceneDocument & _Document)
{
  if (!m_TypeIds.empty())
    return;

  std::vector<std::string> Labels{"All Types"};
  m_TypeIds.emplace_back();

  for (const auto & TypeInfo : _Document.GetGraph().GetNodeTypes().GetTypes())
  {
    Labels.push_back(TypeInfo.Label);
    m_TypeIds.push_back(TypeInfo.TypeId);
  }

  m_TypeCombo.SetItems(std::move(Labels)).SetSelectedIndex(0);
}

bool CSceneOutlinerWindow::HasVisibleChildren(const CSceneDocument & _Document, const std::string & _Name) const
{
  const auto & Graph    = _Document.GetGraph();
  const auto & Children = _Name.empty() ? Graph.GetRootNodes() : Graph.GetChildren(_Name);

  return std::any_of(Children.begin(), Children.end(), [this](const std::string & _ChildName)
  {
    return m_Filter.IsVisible(_ChildName);
  });
}

void CSceneOutlinerWindow::DrawIsolationBar(const CSceneViewState & _ViewState)
{
  if (!_ViewState.IsIsolating())
    return;

  ImGui::TextDisabled("Isolated: %s", _ViewState.GetIsolatedNode().c_str());
  ImGui::SameLine();

  if (ImGui::SmallButton("Exit"))
    m_Presenter->ToggleIsolation(_ViewState.GetIsolatedNode());

  ImGui::Separator();
}

void CSceneOutlinerWindow::DrawNode(const CSceneDocument & _Document, const CSceneViewState & _ViewState, const std::string & _Name)
{
  if (!m_Filter.IsVisible(_Name))
    return;

  const auto & Node = _Document.GetGraph().GetNode(_Name);

  ImGuiTreeNodeFlags Flags = NodeFlags;
  if (!HasVisibleChildren(_Document, _Name))
    Flags |= ImGuiTreeNodeFlags_Leaf;

  if (m_Presenter->GetSelection() == _Name)
    Flags |= ImGuiTreeNodeFlags_Selected;

  ImGui::PushID(_Name.c_str());

  DrawViewToggles(_Document, _ViewState, _Name);

  const bool IsSelectionInside = m_IsRevealPending && m_LastSelection != _Name && _Document.GetGraph().IsSameOrDescendant(m_LastSelection, _Name);
  if (IsSelectionInside || m_Filter.IsActive())
    ImGui::SetNextItemOpen(true);

  const bool IsDimmed = _ViewState.IsHiddenInView(_Document.GetGraph(), _Name) || !m_Filter.IsMatch(_Name);
  if (IsDimmed)
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));

  const bool IsRenaming = m_RenamingNode == _Name;
  const bool IsOpen     = ImGui::TreeNodeEx("##Node", Flags, "%s", IsRenaming ? "" : _Name.c_str());

  if (IsDimmed)
    ImGui::PopStyleColor();

  if (m_IsRevealPending && m_LastSelection == _Name)
    ImGui::ScrollToItem(ImGuiScrollFlags_KeepVisibleEdgeY);

  if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen())
    m_Presenter->Select(_Name);

  if (ImGui::BeginDragDropSource())
  {
    GetNodePayload().Set(_Name);
    ImGui::TextUnformatted(_Name.c_str());
    ImGui::EndDragDropSource();
  }

  AcceptDrop(_Document, _Name);
  DrawNodeContextMenu(_Name);

  if (IsRenaming)
  {
    ImGui::SameLine();
    DrawRenameField(_Document);
  }

  if (IsOpen)
  {
    for (const auto & ChildName : Node.GetChildren())
      DrawNode(_Document, _ViewState, ChildName);

    ImGui::TreePop();
  }

  ImGui::PopID();
}

void CSceneOutlinerWindow::DrawViewToggles(const CSceneDocument & _Document, const CSceneViewState & _ViewState, const std::string & _Name)
{
  const auto & Graph             = _Document.GetGraph();
  const float  RowX              = ImGui::GetCursorPosX();
  const bool   IsHidden          = _ViewState.IsHidden(_Name);
  const bool   IsLocked          = _ViewState.IsLocked(_Name);
  const bool   IsHiddenInherited = !IsHidden && _ViewState.IsHiddenInView(Graph, _Name);
  const bool   IsLockedInherited = !IsLocked && _ViewState.IsLockedInView(Graph, _Name);

  ImGui::SetCursorPosX(m_GutterX);

  m_VisibilityToggle.SetChecked(IsHidden).SetInherited(IsHiddenInherited).SetTooltip(IsHidden ? "Show (H)" : "Hide (H)").OnToggled([this, &_Name](bool _IsChecked)
  {
    m_Presenter->SetHidden(_Name, _IsChecked);
  });

  m_VisibilityToggle.Draw();
  ImGui::SameLine(0.0f, ToggleSpacing);

  m_LockToggle.SetChecked(IsLocked).SetInherited(IsLockedInherited).SetTooltip(IsLocked ? "Unlock" : "Lock: not selectable in the viewport").OnToggled([this, &_Name](bool _IsChecked)
  {
    m_Presenter->SetLocked(_Name, _IsChecked);
  });

  m_LockToggle.Draw();
  ImGui::SameLine();
  ImGui::SetCursorPosX(RowX);
}

void CSceneOutlinerWindow::DrawRenameField(const CSceneDocument & _Document)
{
  if (m_IsRenameFocusPending)
    ImGui::SetKeyboardFocusHere();

  ImGui::SetNextItemWidth(-1.0f);

  const ImGuiInputTextFlags InputFlags = ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll;

  if (ImGui::InputText("##Rename", m_RenameBuffer.data(), m_RenameBuffer.size(), InputFlags))
  {
    const std::string NewName = m_RenameBuffer.data();

    if (!_Document.CanRename(m_RenamingNode, NewName, m_RenameError))
    {
      m_IsRenameFocusPending = true;
      return;
    }

    m_Presenter->RenameNode(m_RenamingNode, NewName);
    m_RenamingNode.clear();
    m_RenameError.clear();
    return;
  }

  if (!m_IsRenameFocusPending && !ImGui::IsItemActive())
  {
    m_RenamingNode.clear();
    m_RenameError.clear();
  }

  m_IsRenameFocusPending = false;
}

void CSceneOutlinerWindow::DrawNodeContextMenu(const std::string & _Name)
{
  if (!ImGui::BeginPopupContextItem("##NodeMenu"))
    return;

  DrawCreateMenu("Create Child", _Name);

  ImGui::Separator();

  if (ImGui::MenuItem("Copy", "Ctrl+C"))
    m_Presenter->CopyNode(_Name);

  if (ImGui::MenuItem("Paste", "Ctrl+V", false, m_Presenter->CanPaste()))
    m_Presenter->PasteNode(_Name, false);

  if (ImGui::MenuItem("Paste as Child", nullptr, false, m_Presenter->CanPaste()))
    m_Presenter->PasteNode(_Name, true);

  if (ImGui::MenuItem("Duplicate", "Ctrl+D"))
    m_Presenter->DuplicateNode(_Name);

  ImGui::Separator();

  if (ImGui::MenuItem("Rename", "F2"))
    BeginRename(_Name);

  if (ImGui::MenuItem("Delete", "Del"))
    m_Presenter->DeleteNode(_Name);

  ImGui::Separator();

  DrawViewMenuItems(_Name);

  ImGui::EndPopup();
}

void CSceneOutlinerWindow::DrawViewMenuItems(const std::string & _Name)
{
  const auto ViewState = m_Presenter->GetViewState();
  if (!ViewState)
    return;

  const bool IsHidden = ViewState->IsHidden(_Name);
  const bool IsLocked = ViewState->IsLocked(_Name);

  if (ImGui::MenuItem(IsHidden ? "Show" : "Hide", "H"))
    m_Presenter->SetHidden(_Name, !IsHidden);

  if (ImGui::MenuItem(IsLocked ? "Unlock" : "Lock"))
    m_Presenter->SetLocked(_Name, !IsLocked);

  if (ImGui::MenuItem(ViewState->IsIsolating() ? "Exit Isolation" : "Isolate", "Shift+H"))
    m_Presenter->ToggleIsolation(_Name);

  if (ImGui::MenuItem("Show All", "Alt+H"))
    m_Presenter->ShowAll();
}

void CSceneOutlinerWindow::DrawCreateMenu(const char * _Label, const std::string & _ParentName) const
{
  if (!ImGui::BeginMenu(_Label))
    return;

  std::string Category;

  for (const auto & Template : m_Presenter->GetTemplates())
  {
    if (Template.Category != Category)
    {
      if (!Category.empty())
        ImGui::Separator();

      Category = Template.Category;
    }

    if (ImGui::MenuItem(Template.Label.c_str()))
      m_Presenter->CreateFromTemplate(Template.Identifier, TOutlinerDropTarget{_ParentName});
  }

  ImGui::EndMenu();
}

void CSceneOutlinerWindow::DrawEmptySpace(const CSceneDocument & _Document)
{
  const ImVec2 Available = ImGui::GetContentRegionAvail();
  ImGui::Dummy(ImVec2(Available.x, std::max(Available.y, ImGui::GetFrameHeight())));

  AcceptDrop(_Document, {});

  if (!ImGui::BeginPopupContextWindow("##EmptySpaceMenu", ImGuiPopupFlags_MouseButtonRight | ImGuiPopupFlags_NoOpenOverItems))
    return;

  DrawCreateMenu("Create", {});

  if (ImGui::MenuItem("Paste", "Ctrl+V", false, m_Presenter->CanPaste()))
    m_Presenter->PasteNode({}, false);

  ImGui::EndPopup();
}

void CSceneOutlinerWindow::AcceptDrop(const CSceneDocument & _Document, const std::string & _ParentName) const
{
  const auto                AssetPath = GetAssetPayload().Peek();
  const TOutlinerDropTarget DropTarget{_ParentName};

  std::optional<std::string> AssetHint;
  if (AssetPath)
  {
    AssetHint = m_Presenter->GetDropHint(*AssetPath, DropTarget);
    if (!AssetHint)
      return;
  }

  if (!ImGui::BeginDragDropTarget())
    return;

  if (const auto Name = GetNodePayload().Accept(); Name && _Document.CanMove(*Name, _ParentName))
    m_Presenter->MoveNode(*Name, _ParentName);

  if (const auto TemplateId = GetTemplatePayload().Accept())
    m_Presenter->CreateFromTemplate(*TemplateId, DropTarget);

  if (const auto Payload = GetAssetPayload().AcceptBeforeDelivery(); Payload && AssetHint)
  {
    ImGui::SetTooltip("%s", AssetHint->c_str());

    if (Payload->IsDelivered)
      m_Presenter->DropAsset(Payload->Data, DropTarget);
  }

  ImGui::EndDragDropTarget();
}

void CSceneOutlinerWindow::HandleShortcuts()
{
  if (!m_RenamingNode.empty() || !ImGui::IsWindowFocused())
    return;

  const std::string Selection = m_Presenter->GetSelection();

  if (ImGui::GetIO().WantTextInput)
    return;

  if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_V))
    m_Presenter->PasteNode(Selection, false);

  HandleViewShortcuts(Selection);

  if (Selection.empty())
    return;

  if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_C))
    m_Presenter->CopyNode(Selection);

  if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_D))
    m_Presenter->DuplicateNode(Selection);

  if (ImGui::IsKeyPressed(ImGuiKey_Delete, false))
    m_Presenter->DeleteNode(Selection);

  if (ImGui::IsKeyPressed(ImGuiKey_F2, false))
    BeginRename(Selection);
}

void CSceneOutlinerWindow::HandleViewShortcuts(const std::string & _Selection)
{
  const auto ViewState = m_Presenter->GetViewState();
  if (!ViewState)
    return;

  if (ImGui::Shortcut(ImGuiMod_Alt | ImGuiKey_H))
    m_Presenter->ShowAll();

  if (ImGui::Shortcut(ImGuiMod_Shift | ImGuiKey_H))
    m_Presenter->ToggleIsolation(_Selection);

  if (!_Selection.empty() && ImGui::Shortcut(ImGuiKey_H))
    m_Presenter->SetHidden(_Selection, !ViewState->IsHidden(_Selection));
}

float CSceneOutlinerWindow::GetGutterWidth() const
{
  return m_VisibilityToggle.CalcDesiredSize().x + m_LockToggle.CalcDesiredSize().x + ToggleSpacing * 2.0f;
}

void CSceneOutlinerWindow::BeginRename(const std::string & _Name)
{
  m_RenamingNode = _Name;
  m_RenameError.clear();
  m_IsRenameFocusPending = true;

  const auto Length = std::min(_Name.size(), m_RenameBuffer.size() - 1);
  std::copy_n(_Name.begin(), Length, m_RenameBuffer.begin());
  m_RenameBuffer[Length] = '\0';
}

} // namespace editor
