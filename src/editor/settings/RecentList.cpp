#include "editor/settings/RecentList.h"

#include <nlohmann/json.hpp>

#include <algorithm>

namespace editor
{

//
// Constructor
//

CRecentList::CRecentList(std::size_t _MaxCount):
  m_Items(),
  m_MaxCount(_MaxCount)
{
  // Empty
}

//
// Interface
//

void CRecentList::Add(const std::string & _Key)
{
  if (_Key.empty())
    return;

  Remove(_Key);
  m_Items.insert(m_Items.begin(), _Key);

  TrimToMaxCount();
}

void CRecentList::Remove(const std::string & _Key)
{
  std::erase(m_Items, _Key);
}

const std::vector<std::string> & CRecentList::GetItems() const noexcept
{
  return m_Items;
}

void CRecentList::Read(const TJson & _Data)
{
  m_Items.clear();

  if (!_Data.is_array())
    return;

  for (const auto & Item : _Data)
  {
    if (!Item.is_string())
      continue;

    const auto Key = Item.get<std::string>();
    if (!Key.empty() && std::find(m_Items.begin(), m_Items.end(), Key) == m_Items.end())
      m_Items.push_back(Key);
  }

  TrimToMaxCount();
}

TJson CRecentList::Write() const
{
  TJson Data = TJson::array();

  for (const auto & Key : m_Items)
    Data.push_back(Key);

  return Data;
}

//
// Implementation
//

void CRecentList::TrimToMaxCount()
{
  if (m_Items.size() > m_MaxCount)
    m_Items.resize(m_MaxCount);
}

} // namespace editor
