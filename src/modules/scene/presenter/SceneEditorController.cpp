#include "SceneEditorController.h"
#include "core/ActionQueue.h"
#include "editor/assets/AssetDatabase.h"
#include "editor/assets/AssetReference.h"
#include "editor/assets/AssetType.h"
#include "editor/assets/AssetTypeInfo.h"
#include "editor/assets/AssetTypeRegistry.h"
#include "modules/scene/SceneDocument.h"
#include "modules/scene/SceneSelection.h"
#include "modules/scene/SceneViewState.h"
#include "modules/scene/drop/ISceneDropHandler.h"
#include "modules/scene/drop/SceneDrop.h"
#include "modules/scene/drop/SceneDropHandlers.h"
#include "modules/scene/model/SceneGraph.h"
#include "modules/scene/model/SceneNode.h"
#include "modules/scene/model/SceneNodeSnapshot.h"
#include "modules/scene/model/SceneNodeTemplates.h"

#include <utility>

namespace editor
{

//
// Constructor
//

CSceneEditorController::CSceneEditorController(std::shared_ptr<core::CActionQueue> _ActionQueue, std::shared_ptr<CAssetTypeRegistry> _AssetTypes, std::shared_ptr<const CAssetDatabase> _Assets, std::shared_ptr<CSceneDropHandlers> _DropHandlers, std::shared_ptr<const CSceneNodeTemplates> _Templates):
  m_ActionQueue(std::move(_ActionQueue)),
  m_AssetTypes(std::move(_AssetTypes)),
  m_Assets(std::move(_Assets)),
  m_DropHandlers(std::move(_DropHandlers)),
  m_Templates(std::move(_Templates))
{
  // Empty
}

//
// ISceneEditorPresenter state
//

std::shared_ptr<const CSceneDocument> CSceneEditorController::GetDocument() const
{
  return m_Document.lock();
}

std::string CSceneEditorController::GetSelection() const
{
  const auto Selection = m_Selection.lock();
  return Selection ? Selection->GetNode() : std::string();
}

std::shared_ptr<const CSceneViewState> CSceneEditorController::GetViewState() const
{
  return m_ViewState.lock();
}

bool CSceneEditorController::CanPaste() const
{
  return !m_Clipboard.IsEmpty();
}

const std::vector<TSceneNodeTemplate> & CSceneEditorController::GetTemplates() const
{
  return m_Templates->GetTemplates();
}

std::optional<std::string> CSceneEditorController::GetDropHint(const std::filesystem::path & _AssetPath, const TSceneDropTarget & _Target) const
{
  const auto Document = m_Document.lock();
  const auto Drop     = MakeDrop(_AssetPath, _Target);
  if (!Document || !Drop)
    return std::nullopt;

  const auto Handler = m_DropHandlers->FindHandler(*Drop, *Document);
  if (!Handler)
    return std::nullopt;

  return Handler->GetDropHint(*Drop);
}

//
// ISceneEditorPresenter actions
//

void CSceneEditorController::Select(const std::string & _Name)
{
  if (const auto Selection = m_Selection.lock())
    Selection->Select(_Name);
}

void CSceneEditorController::SetHidden(const std::string & _Name, bool _IsHidden)
{
  if (const auto ViewState = m_ViewState.lock())
    ViewState->SetHidden(_Name, _IsHidden);
}

void CSceneEditorController::SetLocked(const std::string & _Name, bool _IsLocked)
{
  if (const auto ViewState = m_ViewState.lock())
    ViewState->SetLocked(_Name, _IsLocked);
}

void CSceneEditorController::ToggleIsolation(const std::string & _Name)
{
  const auto ViewState = m_ViewState.lock();
  if (!ViewState)
    return;

  if (ViewState->IsIsolating())
    ViewState->ExitIsolation();
  else
    ViewState->Isolate(_Name);
}

void CSceneEditorController::ShowAll()
{
  if (const auto ViewState = m_ViewState.lock())
    ViewState->ShowAll();
}

void CSceneEditorController::CreateFromTemplate(const std::string & _TemplateId, const TSceneDropTarget & _Target)
{
  auto Template = m_Templates->Find(_TemplateId);
  if (!Template)
    return;

  std::string ParentName;

  if (const auto * OutlinerTarget = std::get_if<TOutlinerDropTarget>(&_Target))
    ParentName = OutlinerTarget->ParentName;

  if (const auto * ViewportTarget = std::get_if<TViewportDropTarget>(&_Target))
    Template->Snapshot.Transform.Position = ViewportTarget->Position;

  Post([Template = std::move(*Template), ParentName](CSceneDocument & _Document)
  {
    _Document.CreateNode(ParentName, Template.BaseName, Template.Snapshot);
  });
}

void CSceneEditorController::DeleteNode(const std::string & _Name)
{
  Post([_Name](CSceneDocument & _Document)
  {
    _Document.DeleteNode(_Name);
  });
}

void CSceneEditorController::CopyNode(const std::string & _Name)
{
  const auto Document = m_Document.lock();
  if (Document && Document->GetGraph().HasNode(_Name))
    m_Clipboard.Store(Document->GetGraph().CaptureSubtree(_Name));
}

void CSceneEditorController::PasteNode(const std::string & _TargetName, bool _IsChild)
{
  const auto & Subtree = m_Clipboard.GetSubtree();
  if (!Subtree)
    return;

  Post([Subtree = *Subtree, _TargetName, _IsChild](CSceneDocument & _Document)
  {
    const auto & Graph = _Document.GetGraph();

    if (_TargetName.empty() || !Graph.HasNode(_TargetName))
      _Document.PasteSubtree(Subtree, {}, Graph.GetRootNodes().size());
    else
    if (_IsChild)
      _Document.PasteSubtree(Subtree, _TargetName, Graph.GetChildren(_TargetName).size());
    else
      _Document.PasteSubtree(Subtree, Graph.GetNode(_TargetName).GetParentName(), Graph.GetSiblingIndex(_TargetName) + 1);
  });
}

void CSceneEditorController::DuplicateNode(const std::string & _Name)
{
  Post([_Name](CSceneDocument & _Document)
  {
    _Document.DuplicateNode(_Name);
  });
}

void CSceneEditorController::MoveNode(const std::string & _Name, const std::string & _NewParentName)
{
  Post([_Name, _NewParentName](CSceneDocument & _Document)
  {
    _Document.MoveNode(_Name, _NewParentName);
  });
}

void CSceneEditorController::RenameNode(const std::string & _Name, const std::string & _NewName)
{
  Post([_Name, _NewName](CSceneDocument & _Document)
  {
    _Document.RenameNode(_Name, _NewName);
  });
}

void CSceneEditorController::DropAsset(const std::filesystem::path & _AssetPath, const TSceneDropTarget & _Target)
{
  auto Drop = MakeDrop(_AssetPath, _Target);
  if (!Drop)
    return;

  Post([DropHandlers = m_DropHandlers, Drop = std::move(*Drop)](CSceneDocument & _Document)
  {
    if (const auto Handler = DropHandlers->FindHandler(Drop, _Document))
      Handler->Drop(Drop, _Document);
  });
}

//
// Interface
//

void CSceneEditorController::SetDocument(const std::shared_ptr<CSceneDocument> & _Document, const std::shared_ptr<CSceneSelection> & _Selection, const std::shared_ptr<CSceneViewState> & _ViewState)
{
  m_Document  = _Document;
  m_Selection = _Selection;
  m_ViewState = _ViewState;
}

void CSceneEditorController::ResetDocument(const CSceneDocument & _Document)
{
  if (m_Document.lock().get() != &_Document)
    return;

  m_Document.reset();
  m_Selection.reset();
  m_ViewState.reset();
}

//
// Implementation
//

void CSceneEditorController::Post(std::function<void(CSceneDocument &)> _Action)
{
  m_ActionQueue->Post([Document = m_Document, Action = std::move(_Action)]
  {
    if (const auto LockedDocument = Document.lock())
      Action(*LockedDocument);
  });
}

std::optional<TSceneDrop> CSceneEditorController::MakeDrop(const std::filesystem::path & _AssetPath, const TSceneDropTarget & _Target) const
{
  const auto AssetType = m_AssetTypes->FindByExtension(_AssetPath.extension().string());

  TAssetReference AssetRef;
  if (!AssetType || !m_Assets->MakeReference(_AssetPath, AssetRef))
    return std::nullopt;

  return TSceneDrop{std::move(AssetRef), AssetType->GetInfo().Identifier, _Target};
}

} // namespace editor
