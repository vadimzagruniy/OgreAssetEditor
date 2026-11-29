#include "modules/scene/tools/SceneTransformTool.h"
#include "editor/viewport/TransformManipulation.h"
#include "editor/viewport/snapping/SnapService.h"
#include "modules/scene/SceneDocument.h"
#include "modules/scene/SceneSelection.h"

#include <utility>

namespace editor
{

//
// Constructor
//

CSceneTransformTool::CSceneTransformTool(std::shared_ptr<CSceneDocument> _Document, std::shared_ptr<const CSceneSelection> _Selection, std::shared_ptr<const CSnapService> _Snapping):
  m_Document(std::move(_Document)),
  m_Selection(std::move(_Selection)),
  m_Snapping(std::move(_Snapping))
{
  // Empty
}

//
// Interface
//

void CSceneTransformTool::Manipulate(TTransformManipulation _Manipulation)
{
  const std::string & NodeName = m_Selection->GetNode();
  if (NodeName.empty())
    return;

  m_Snapping->Snap(_Manipulation);
  m_Document->PreviewWorldTransform(NodeName, _Manipulation.MakeTransform());
}

void CSceneTransformTool::Finish()
{
  m_Document->CommitPreview();
}

void CSceneTransformTool::Cancel()
{
  m_Document->CancelPreview();
}

} // namespace editor
