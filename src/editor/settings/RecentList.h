#pragma once

#include "editor/utils/Json.h"

#include <cstddef>
#include <string>
#include <vector>

namespace editor
{

class CRecentList final
{
public: // Constructor

  explicit CRecentList(std::size_t _MaxCount);

public: // Interface

  void Add(const std::string & _Key);

  void Remove(const std::string & _Key);

  const std::vector<std::string> & GetItems() const noexcept;

  void Read(const TJson & _Data);

  TJson Write() const;

private: // Implementation

  void TrimToMaxCount();

private: // Attributes

  std::vector<std::string> m_Items;
  std::size_t              m_MaxCount;
};

} // namespace editor
