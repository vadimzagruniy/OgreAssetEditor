#include "SceneWorkspace.h"
#include "SceneChange.h"
#include "SceneDocument.h"
#include "SceneSelection.h"
#include "SceneTemplatePayload.h"
#include "SceneViewState.h"
#include "animation/SceneAnimationHost.h"
#include "core/EditorService.h"
#include "editor/assets/AssetPayload.h"
#include "editor/assets/AssetRecord.h"
#include "editor/render/RenderScene.h"
#include "editor/settings/EditorSettings.h"
#include "editor/settings/ProjectUserState.h"
#include "editor/ui/DragPayload.h"
#include "editor/ui/DropPayload.h"
#include "editor/ui/elements/CheckBox.h"
#include "editor/ui/elements/ComboBox.h"
#include "editor/viewport/gizmo/TransformGizmo.h"
#include "editor/viewport/TransformManipulation.h"
#include "editor/viewport/Viewport.h"
#include "editor/viewport/ViewportFrame.h"
#include "inspector/SceneNodePropertySource.h"
#include "model/nodes/LightNode.h"
#include "presenter/SceneEditorController.h"
#include "render/SceneSync.h"
#include "tools/SceneTransformTool.h"
#include "views/SceneObjectsWindow.h"
#include "views/SceneOutlinerWindow.h"
#include "views/SceneViewportIcons.h"

#include <OgreCamera.h>
#include <OgrePlane.h>
#include <OgreRay.h>
#include <imgui.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace editor
{

namespace
{

constexpr std::array<const char *, 3> ModeLabels{"Move", "Rotate", "Scale"};
constexpr std::array<const char *, 2> SpaceLabels{"World", "Local"};

constexpr std::array<float, 7> TranslateSteps{0.1f, 0.5f, 1.0f, 5.0f, 10.0f, 50.0f, 100.0f};
constexpr std::array<float, 5> RotateSteps{5.0f, 15.0f, 30.0f, 45.0f, 90.0f};
constexpr std::array<float, 5> ScaleSteps{0.01f, 0.1f, 0.25f, 0.5f, 1.0f};

constexpr float ComboWidthScale     = 6.0f;
constexpr float StepComboWidthScale = 4.0f;

template <std::size_t TCount>
std::vector<std::string> MakeStepLabels(const std::array<float, TCount> & _Steps, const char * _Suffix)
{
  std::vector<std::string> Labels;

  for (const float Step : _Steps)
  {
    char Label[32];
    std::snprintf(Label, sizeof(Label), "%g%s", Step, _Suffix);
    Labels.emplace_back(Label);
  }

  return Labels;
}

template <std::size_t TCount>
std::optional<std::size_t> FindStepIndex(const std::array<float, TCount> & _Steps, float _Step)
{
  for (std::size_t StepIndex = 0; StepIndex < TCount; ++StepIndex)
  {
    if (std::abs(_Steps[StepIndex] - _Step) <= _Steps[StepIndex] * 1e-4f)
      return StepIndex;
  }

  return std::nullopt;
}

bool IsMouseInFrame(const TViewportFrame & _Frame)
{
  return ImGui::IsMouseHoveringRect(_Frame.Origin, ImVec2(_Frame.Origin.x + _Frame.Size.x, _Frame.Origin.y + _Frame.Size.y));
}

} // namespace

//
// Constructor/Destructor
//

CSceneWorkspace::CSceneWorkspace(std::shared_ptr<CSceneDocument> _Document, std::shared_ptr<CSceneEditorController> _Controller, std::string _ResourceGroup, std::shared_ptr<const CSceneNodeBindings> _NodeBindings, std::shared_ptr<const CAssetDatabase> _Assets, std::shared_ptr<CEditorSettings> _Settings, std::shared_ptr<CProjectUserState> _UserState, std::shared_ptr<const CSnapService> _Snapping, std::shared_ptr<core::CLog> _Log):
  CEditorWorkspace(_Document),
  m_Document(std::move(_Document)),
  m_Selection(std::make_shared<CSceneSelection>()),
  m_ViewState(std::make_shared<CSceneViewState>()),
  m_Controller(std::move(_Controller)),
  m_Settings(std::move(_Settings)),
  m_UserState(std::move(_UserState)),
  m_NodeProperties(std::make_shared<CSceneNodePropertySource>(m_Document, m_Selection)),
  m_RenderScene(std::make_unique<CRenderScene>()),
  m_Sync(std::make_unique<CSceneSync>(*m_RenderScene, std::move(_Assets), std::move(_ResourceGroup), std::move(_NodeBindings), std::move(_Log))),
  m_Viewport(std::make_unique<CViewport>(*m_RenderScene)),
  m_Gizmo(std::make_unique<CTransformGizmo>(*m_RenderScene)),
  m_TransformTool(std::make_unique<CSceneTransformTool>(m_Document, m_Selection, std::move(_Snapping))),
  m_Icons(std::make_unique<CSceneViewportIcons>(*m_RenderScene)),
  m_AnimationHost(std::make_shared<CSceneAnimationHost>(m_Document, m_Selection, *m_Sync)),
  m_Toolbar(ui::ELayoutDirection::Row),
  m_ModeCombo(m_Toolbar.Add(ui::CComboBox("Tool"))),
  m_SpaceCombo(m_Toolbar.Add(ui::CComboBox("Space"))),
  m_SnapCheckBox(m_Toolbar.Add(ui::CCheckBox("Snap"))),
  m_TranslateStepCombo(m_Toolbar.Add(ui::CComboBox("Step"))),
  m_RotateStepCombo(m_Toolbar.Add(ui::CComboBox("Angle"))),
  m_ScaleStepCombo(m_Toolbar.Add(ui::CComboBox("Scale"))),
  m_ChangedConnection(0)
{
  GetServices().Register<ISceneAnimationHost>(m_AnimationHost);

  LoadViewState();

  m_Sync->Update(*m_Document, *m_ViewState);
  m_RenderScene->MarkContentReplaced();
  UpdateHeadlight();

  m_ChangedConnection = m_Document->GetChangedSignal().Connect([this](const TSceneChange & _Change)
  {
    OnDocumentChanged(_Change);
  });

  SetupViewport();
  SetupToolbar();
}

CSceneWorkspace::~CSceneWorkspace()
{
  m_Document->GetChangedSignal().Disconnect(m_ChangedConnection);

  SaveViewState();
}

//
// CEditorWorkspace
//

std::vector<core::TTypeKey> CSceneWorkspace::GetToolBoxes() const
{
  return {core::TypeOf<CSceneOutlinerWindow>(), core::TypeOf<CSceneObjectsWindow>()};
}

std::shared_ptr<IPropertySource> CSceneWorkspace::GetInspected() const
{
  if (m_Selection->GetNode().empty())
    return nullptr;

  return m_NodeProperties;
}

void CSceneWorkspace::OnActivated()
{
  m_Controller->SetDocument(m_Document, m_Selection, m_ViewState);
  m_RenderScene->SetActive(true);
}

void CSceneWorkspace::OnDeactivated()
{
  m_Document->CommitPreview();
  m_Controller->ResetDocument(*m_Document);
  m_RenderScene->SetActive(false);
}

void CSceneWorkspace::OnGui()
{
  if (m_Sync->Update(*m_Document, *m_ViewState))
  {
    m_RenderScene->MarkContentChanged();
    UpdateHeadlight();
  }

  m_AnimationHost->ApplyPreview();

  m_Sync->SetHighlightedNode(IsSelectionVisible() ? m_Selection->GetNode() : std::string());

  HandleShortcuts();
  HandleEditShortcuts();
  HandleViewShortcuts();
  DrawToolbar();

  m_Viewport->SetGridStep(m_Settings->GetSnapSettings().TranslateStep);
  m_Viewport->Draw("##SceneViewport");
}

//
// Implementation
//

void CSceneWorkspace::SetupViewport()
{
  m_Viewport->OnPick([this](const Ogre::Ray & _Ray)
  {
    m_Selection->Select(m_Sync->Pick(_Ray, [this](const std::string & _Name)
    {
      return m_ViewState->IsPickable(m_Document->GetGraph(), _Name);
    }));
  });

  m_Viewport->OnOverlay([this](const TViewportFrame & _Frame)
  {
    return DrawOverlay(_Frame);
  });

  m_Gizmo->OnDrag([this](const TTransformManipulation & _Manipulation)
  {
    m_TransformTool->Manipulate(_Manipulation);
  });

  m_Gizmo->OnDragFinished([this]
  {
    m_TransformTool->Finish();
  });

  m_Gizmo->OnDragCanceled([this]
  {
    m_TransformTool->Cancel();
  });
}

void CSceneWorkspace::SetupToolbar()
{
  m_ModeCombo.SetItems(std::vector<std::string>(ModeLabels.begin(), ModeLabels.end())).SetTooltip("Move (W), Rotate (E), Scale (R)").OnSelected([this](std::size_t _ModeIndex)
  {
    m_Gizmo->SetMode(static_cast<EGizmoMode>(_ModeIndex));
  });

  m_SpaceCombo.SetItems(std::vector<std::string>(SpaceLabels.begin(), SpaceLabels.end())).OnSelected([this](std::size_t _SpaceIndex)
  {
    m_Gizmo->SetSpace(static_cast<EGizmoSpace>(_SpaceIndex));
  });

  SetupSnapToolbar();
}

void CSceneWorkspace::SetupSnapToolbar()
{
  m_SnapCheckBox.SetTooltip("Snap moves, rotations and scales to the steps").OnToggled([this](bool _IsChecked)
  {
    auto Settings = m_Settings->GetSnapSettings();
    Settings.IsEnabled = _IsChecked;
    m_Settings->SetSnapSettings(Settings);
  });

  m_TranslateStepCombo.SetItems(MakeStepLabels(TranslateSteps, "")).SetTooltip("Move step and grid size").OnSelected([this](std::size_t _StepIndex)
  {
    auto Settings = m_Settings->GetSnapSettings();
    Settings.TranslateStep = TranslateSteps[_StepIndex];
    m_Settings->SetSnapSettings(Settings);
  });

  m_RotateStepCombo.SetItems(MakeStepLabels(RotateSteps, " deg")).SetTooltip("Rotation step").OnSelected([this](std::size_t _StepIndex)
  {
    auto Settings = m_Settings->GetSnapSettings();
    Settings.RotateStep = RotateSteps[_StepIndex];
    m_Settings->SetSnapSettings(Settings);
  });

  m_ScaleStepCombo.SetItems(MakeStepLabels(ScaleSteps, "")).SetTooltip("Scale step").OnSelected([this](std::size_t _StepIndex)
  {
    auto Settings = m_Settings->GetSnapSettings();
    Settings.ScaleStep = ScaleSteps[_StepIndex];
    m_Settings->SetSnapSettings(Settings);
  });
}

void CSceneWorkspace::DrawToolbar()
{
  const float ComboWidth = ImGui::GetFontSize() * ComboWidthScale;

  m_ModeCombo.SetWidth(ComboWidth);
  m_ModeCombo.SetSelectedIndex(static_cast<std::size_t>(m_Gizmo->GetMode()));

  m_SpaceCombo.SetWidth(ComboWidth);
  m_SpaceCombo.SetSelectedIndex(static_cast<std::size_t>(m_Gizmo->GetSpace()));

  DrawSnapToolbar();

  m_Toolbar.Draw();
}

void CSceneWorkspace::DrawSnapToolbar()
{
  const auto & Settings  = m_Settings->GetSnapSettings();
  const auto   Mode      = m_Gizmo->GetMode();
  const float  StepWidth = ImGui::GetFontSize() * StepComboWidthScale;

  m_SnapCheckBox.SetChecked(Settings.IsEnabled);

  m_TranslateStepCombo.SetWidth(StepWidth).SetVisible(Mode == EGizmoMode::Translate);
  m_TranslateStepCombo.SetSelectedIndex(FindStepIndex(TranslateSteps, Settings.TranslateStep));

  m_RotateStepCombo.SetWidth(StepWidth).SetVisible(Mode == EGizmoMode::Rotate);
  m_RotateStepCombo.SetSelectedIndex(FindStepIndex(RotateSteps, Settings.RotateStep));

  m_ScaleStepCombo.SetWidth(StepWidth).SetVisible(Mode == EGizmoMode::Scale);
  m_ScaleStepCombo.SetSelectedIndex(FindStepIndex(ScaleSteps, Settings.ScaleStep));
}

void CSceneWorkspace::HandleShortcuts()
{
  const ImGuiIO & InputState = ImGui::GetIO();
  if (!ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows) || InputState.WantTextInput || InputState.KeyCtrl || ImGui::IsMouseDown(ImGuiMouseButton_Right))
    return;

  if (ImGui::IsKeyPressed(ImGuiKey_W, false))
    m_Gizmo->SetMode(EGizmoMode::Translate);

  if (ImGui::IsKeyPressed(ImGuiKey_E, false))
    m_Gizmo->SetMode(EGizmoMode::Rotate);

  if (ImGui::IsKeyPressed(ImGuiKey_R, false))
    m_Gizmo->SetMode(EGizmoMode::Scale);
}

void CSceneWorkspace::HandleEditShortcuts()
{
  const std::string & Selection = m_Selection->GetNode();

  if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_V))
    m_Controller->PasteNode(Selection, false);

  if (Selection.empty())
    return;

  if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_C))
    m_Controller->CopyNode(Selection);

  if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_D))
    m_Controller->DuplicateNode(Selection);

  if (ImGui::Shortcut(ImGuiKey_Delete))
    m_Controller->DeleteNode(Selection);
}

void CSceneWorkspace::HandleViewShortcuts()
{
  const std::string & Selection = m_Selection->GetNode();

  if (ImGui::Shortcut(ImGuiMod_Alt | ImGuiKey_H))
    m_Controller->ShowAll();

  if (ImGui::Shortcut(ImGuiMod_Shift | ImGuiKey_H))
    m_Controller->ToggleIsolation(Selection);

  if (!Selection.empty() && ImGui::Shortcut(ImGuiKey_H))
    m_Controller->SetHidden(Selection, !m_ViewState->IsHidden(Selection));
}

bool CSceneWorkspace::DrawOverlay(const TViewportFrame & _Frame)
{
  HandleAssetDrop(_Frame);
  HandleTemplateDrop(_Frame);

  const std::string HoveredIcon = m_Icons->Draw(_Frame, m_Document->GetGraph(), *m_ViewState, m_Selection->GetNode());

  if (DrawGizmo(_Frame))
    return true;

  if (HoveredIcon.empty() || !_Frame.Input.IsClicked)
    return false;

  m_Selection->Select(HoveredIcon);
  return true;
}

void CSceneWorkspace::HandleAssetDrop(const TViewportFrame & _Frame)
{
  const auto AssetPath = GetAssetPayload().Peek();
  if (!AssetPath || !IsMouseInFrame(_Frame))
    return;

  const TViewportDropTarget Target{FindDropPosition(_Frame)};

  const auto Hint = m_Controller->GetDropHint(*AssetPath, Target);
  if (!Hint || !ImGui::BeginDragDropTarget())
    return;

  if (const auto Payload = GetAssetPayload().AcceptBeforeDelivery())
  {
    ImGui::SetTooltip("%s", Hint->c_str());

    if (Payload->IsDelivered)
      m_Controller->DropAsset(Payload->Data, Target);
  }

  ImGui::EndDragDropTarget();
}

void CSceneWorkspace::HandleTemplateDrop(const TViewportFrame & _Frame)
{
  if (!GetTemplatePayload().Peek() || !IsMouseInFrame(_Frame) || !ImGui::BeginDragDropTarget())
    return;

  if (const auto Payload = GetTemplatePayload().AcceptBeforeDelivery(); Payload && Payload->IsDelivered)
    m_Controller->CreateFromTemplate(Payload->Data, TViewportDropTarget{FindDropPosition(_Frame)});

  ImGui::EndDragDropTarget();
}

Ogre::Vector3 CSceneWorkspace::FindDropPosition(const TViewportFrame & _Frame) const
{
  const ImVec2    Mouse = ImGui::GetIO().MousePos;
  const Ogre::Ray Ray   = m_RenderScene->GetViewportRay((Mouse.x - _Frame.Origin.x) / _Frame.Size.x, (Mouse.y - _Frame.Origin.y) / _Frame.Size.y);

  const auto IsVisible = [this](const std::string & _Name)
  {
    return !m_ViewState->IsHiddenInView(m_Document->GetGraph(), _Name);
  };

  if (const auto Distance = m_Sync->PickDistance(Ray, IsVisible))
    return Ray.getPoint(*Distance);

  const auto GroundHit = Ray.intersects(Ogre::Plane(Ogre::Vector3::UNIT_Y, 0.0f));
  if (GroundHit.first)
    return Ray.getPoint(GroundHit.second);

  return Ray.getPoint(std::max(-Ray.getOrigin().dotProduct(Ray.getDirection()), 0.0f));
}

bool CSceneWorkspace::DrawGizmo(const TViewportFrame & _Frame)
{
  if (!IsSelectionVisible())
    return false;

  const std::string & Selection = m_Selection->GetNode();

  return m_Gizmo->Draw(_Frame, m_Document->GetGraph().GetWorldTransform(Selection));
}

void CSceneWorkspace::UpdateHeadlight()
{
  m_RenderScene->SetHeadlightEnabled(!m_Document->GetGraph().HasNodeOfType(CLightNode::TypeId));
}

void CSceneWorkspace::LoadViewState()
{
  const auto & AssetId = m_Document->GetRecord().Id;
  if (!AssetId.IsValid())
    return;

  const auto Section = m_UserState->GetSection(std::string(CSceneViewState::UserStateSection));
  const auto Data    = Section.find(AssetId.ToString());

  if (Data != Section.end())
    m_ViewState->Read(*Data, m_Document->GetGraph());
}

void CSceneWorkspace::SaveViewState() const
{
  const auto & AssetId = m_Document->GetRecord().Id;
  if (!AssetId.IsValid())
    return;

  const std::string SectionName(CSceneViewState::UserStateSection);
  const auto        Data = m_ViewState->Write(m_Document->GetGraph());

  auto Section = m_UserState->GetSection(SectionName);

  if (Data.empty())
    Section.erase(AssetId.ToString());
  else
    Section[AssetId.ToString()] = Data;

  m_UserState->SetSection(SectionName, Section);
}

bool CSceneWorkspace::IsSelectionVisible() const
{
  const std::string & Selection = m_Selection->GetNode();

  return !Selection.empty() && !m_ViewState->IsHiddenInView(m_Document->GetGraph(), Selection);
}

//
// Events
//

void CSceneWorkspace::OnDocumentChanged(const TSceneChange & _Change)
{
  switch (_Change.Kind)
  {
    case ESceneChangeKind::Added:
    case ESceneChangeKind::Changed:
      m_Selection->Select(_Change.Name);
      break;

    case ESceneChangeKind::Renamed:
      if (m_Selection->GetNode() == _Change.Name)
        m_Selection->Select(_Change.NewName);

      m_ViewState->RenameNode(_Change.Name, _Change.NewName);
      break;

    case ESceneChangeKind::Removed:
      if (!m_Document->GetGraph().HasNode(m_Selection->GetNode()))
        m_Selection->Clear();

      if (m_ViewState->IsIsolating() && !m_Document->GetGraph().HasNode(m_ViewState->GetIsolatedNode()))
        m_ViewState->ExitIsolation();
      break;

    case ESceneChangeKind::AnimationsChanged:
      break;
  }
}

} // namespace editor
