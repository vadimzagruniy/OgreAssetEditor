#pragma once

#include "editor/utils/Json.h"

#include <cstdint>
#include <set>
#include <string>
#include <string_view>

namespace editor
{

class CSceneGraph;

class CSceneViewState final
{
public: // Constants

  static constexpr std::string_view UserStateSection = "scene";

public: // Constructor

  CSceneViewState();

public: // Interface

  std::uint64_t GetRevision() const noexcept;

  bool IsHidden(const std::string & _Name) const;

  bool IsLocked(const std::string & _Name) const;

  bool IsIsolating() const noexcept;

  const std::string & GetIsolatedNode() const noexcept;

  bool IsHiddenInView(const CSceneGraph & _Graph, const std::string & _Name) const;

  bool IsLockedInView(const CSceneGraph & _Graph, const std::string & _Name) const;

  bool IsPickable(const CSceneGraph & _Graph, const std::string & _Name) const;

  void SetHidden(const std::string & _Name, bool _IsHidden);

  void SetLocked(const std::string & _Name, bool _IsLocked);

  void ShowAll();

  void Isolate(const std::string & _Name);

  void ExitIsolation();

  void RenameNode(const std::string & _Name, const std::string & _NewName);

  void Read(const TJson & _Data, const CSceneGraph & _Graph);

  TJson Write(const CSceneGraph & _Graph) const;

private: // Implementation

  static bool HasSelfOrAncestor(const CSceneGraph & _Graph, const std::string & _Name, const std::set<std::string> & _Names);

  static void SetFlag(std::set<std::string> & _Names, const std::string & _Name, bool _IsSet, std::uint64_t & _Revision);

private: // Attributes

  std::set<std::string> m_HiddenNodes;
  std::set<std::string> m_LockedNodes;
  std::string           m_IsolatedNode;
  std::uint64_t         m_Revision;
};

} // namespace editor
