#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <unordered_set>

namespace editor
{

class CSceneGraph;

class CSceneOutlinerFilter final
{
public: // Types

  using TMatcher = std::function<bool(const std::string &)>;

public: // Constructor

  CSceneOutlinerFilter();

public: // Interface

  void Invalidate() noexcept;

  bool IsActive() const noexcept;

  void Update(const CSceneGraph & _Graph, const TMatcher & _Matcher);

  bool IsVisible(const std::string & _Name) const;

  bool IsMatch(const std::string & _Name) const;

private: // Implementation

  void AddWithAncestors(const CSceneGraph & _Graph, const std::string & _Name);

private: // Attributes

  std::unordered_set<std::string> m_MatchedNodes;
  std::unordered_set<std::string> m_VisibleNodes;
  std::uint64_t                   m_GraphRevision;
  bool                            m_IsActive;
  bool                            m_IsValid;
};

} // namespace editor
