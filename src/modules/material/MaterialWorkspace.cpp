#include "MaterialWorkspace.h"
#include "MaterialDocument.h"
#include "MaterialSelection.h"
#include "editor/render/PreviewScene.h"
#include "editor/render/PreviewShape.h"
#include "editor/render/RenderScene.h"
#include "editor/ui/elements/ComboBox.h"
#include "editor/ui/elements/Text.h"
#include "editor/viewport/Viewport.h"
#include "inspector/PassPropertySource.h"
#include "inspector/TextureUnitPropertySource.h"
#include "presenter/MaterialEditorController.h"
#include "views/MaterialOutlineWindow.h"

#include <imgui.h>

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace editor
{

namespace
{

struct TShapeOption
{
  EPreviewShape Shape;
  const char *  Label;
};

constexpr std::array<TShapeOption, 3> ShapeOptions{{
  {EPreviewShape::Sphere, "Sphere"},
  {EPreviewShape::Cube,   "Cube"  },
  {EPreviewShape::Plane,  "Plane" }
}};

const ImVec4 WarningColour(0.95f, 0.75f, 0.30f, 1.0f);

std::optional<std::size_t> FindShapeIndex(EPreviewShape _Shape)
{
  for (std::size_t OptionIndex = 0; OptionIndex < ShapeOptions.size(); ++OptionIndex)
  {
    if (ShapeOptions[OptionIndex].Shape == _Shape)
      return OptionIndex;
  }

  return std::nullopt;
}

} // namespace

//
// Constructor/Destructor
//

CMaterialWorkspace::CMaterialWorkspace(std::shared_ptr<CMaterialDocument> _Document, std::shared_ptr<CMaterialEditorController> _Controller):
  CEditorWorkspace(_Document),
  m_Document(std::move(_Document)),
  m_Selection(std::make_shared<CMaterialSelection>()),
  m_Controller(std::move(_Controller)),
  m_PassProperties(std::make_shared<CPassPropertySource>(m_Controller)),
  m_TextureUnitProperties(std::make_shared<CTextureUnitPropertySource>(m_Controller)),
  m_Preview(std::make_unique<CPreviewScene>()),
  m_Viewport(std::make_unique<CViewport>(m_Preview->GetRenderScene())),
  m_Shape(EPreviewShape::Sphere),
  m_PreviewMaterialIndex(-1),
  m_Toolbar(ui::ELayoutDirection::Row),
  m_ShapeCombo(m_Toolbar.Add(ui::CComboBox("Shape"))),
  m_WarningText(m_Toolbar.Add(ui::CText("Script uses inheritance, variables or imports: saving writes every material in full."))),
  m_ChangedConnection(0)
{
  if (m_Document->GetMaterialCount() > 0)
    m_Selection->Select(TMaterialNode{0});

  m_ChangedConnection = m_Document->GetChangedSignal().Connect([this](const TMaterialNode & _Node)
  {
    OnDocumentChanged(_Node);
  });

  m_Preview->SetShape(m_Shape);
  UpdatePreviewMaterial();
  SetupToolbar();
}

CMaterialWorkspace::~CMaterialWorkspace()
{
  m_Document->GetChangedSignal().Disconnect(m_ChangedConnection);
}

//
// CEditorWorkspace
//

std::vector<core::TTypeKey> CMaterialWorkspace::GetToolBoxes() const
{
  return {core::TypeOf<CMaterialOutlineWindow>()};
}

std::shared_ptr<IPropertySource> CMaterialWorkspace::GetInspected() const
{
  const TMaterialNode & Selection = m_Selection->GetNode();

  if (m_Document->GetPassState(Selection))
    return m_PassProperties;

  if (m_Document->GetTextureUnitState(Selection))
    return m_TextureUnitProperties;

  return nullptr;
}

void CMaterialWorkspace::OnActivated()
{
  m_Controller->SetDocument(m_Document, m_Selection);
  m_Preview->GetRenderScene().SetActive(true);
}

void CMaterialWorkspace::OnDeactivated()
{
  m_Document->CommitPreview();
  m_Controller->ResetDocument(*m_Document);
  m_Preview->GetRenderScene().SetActive(false);
}

void CMaterialWorkspace::OnGui()
{
  UpdatePreviewMaterial();

  DrawToolbar();
  m_Viewport->Draw("##MaterialViewport");
}

//
// Implementation
//

void CMaterialWorkspace::SetupToolbar()
{
  std::vector<std::string> ShapeLabels;
  ShapeLabels.reserve(ShapeOptions.size());

  for (const auto & Option : ShapeOptions)
    ShapeLabels.emplace_back(Option.Label);

  m_ShapeCombo.SetItems(std::move(ShapeLabels)).SetSelectedIndex(FindShapeIndex(m_Shape)).OnSelected([this](std::size_t _OptionIndex)
  {
    m_Shape = ShapeOptions[_OptionIndex].Shape;
    m_Preview->SetShape(m_Shape);
  });

  m_WarningText.SetColor(ImGuiCol_Text, WarningColour);
}

void CMaterialWorkspace::DrawToolbar()
{
  m_ShapeCombo.SetWidth(ImGui::GetFontSize() * 8.0f);
  m_WarningText.SetVisible(m_Document->HasExpandedFeatures());

  m_Toolbar.Draw();
}

void CMaterialWorkspace::UpdatePreviewMaterial()
{
  const int MaterialIndex = m_Selection->GetNode().MaterialIndex;
  if (MaterialIndex < 0 || MaterialIndex == m_PreviewMaterialIndex)
    return;

  m_PreviewMaterialIndex = MaterialIndex;
  m_Preview->SetMaterial(m_Document->GetWorkingCopy(static_cast<std::size_t>(MaterialIndex)));
}

//
// Events
//

void CMaterialWorkspace::OnDocumentChanged(const TMaterialNode & _Node)
{
  m_Selection->Select(_Node);
}

} // namespace editor
