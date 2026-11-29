#pragma once

#include <memory>

namespace editor
{

class CSceneDocument;
class CSceneSelection;
class CSnapService;
struct TTransformManipulation;

class CSceneTransformTool final
{
public: // Constructor

  CSceneTransformTool(std::shared_ptr<CSceneDocument> _Document, std::shared_ptr<const CSceneSelection> _Selection, std::shared_ptr<const CSnapService> _Snapping);

public: // Interface

  void Manipulate(TTransformManipulation _Manipulation);

  void Finish();

  void Cancel();

private: // Attributes

  std::shared_ptr<CSceneDocument>        m_Document;
  std::shared_ptr<const CSceneSelection> m_Selection;
  std::shared_ptr<const CSnapService>    m_Snapping;
};

} // namespace editor
