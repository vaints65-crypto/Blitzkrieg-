#include "GlobalStore.hpp"

#include <algorithm>

namespace blitz
{
using namespace geode::prelude;

namespace
{
  bool isValidProfileId(std::string const &id)
  {
    return !id.empty() &&
           id.find("..") == std::string::npos &&
           id.find('/') == std::string::npos &&
           id.find('\\') == std::string::npos;
  }
}

GlobalStore *GlobalStore::get()
{
  static GlobalStore instance;
  return &instance;
}

GlobalStore::GlobalStore()
{
  auto indexPath = getProfilesDir() / "index.json";

  if (asp::fs::exists(indexPath))
  {
    m_profiles = loadProfiles();
    return;
  }

  // Migration
  m_profiles = getSavedProfiles();

  m_profiles.erase(
      std::remove_if(
          m_profiles.begin(),
          m_profiles.end(),
          [](Profile const &profile)
          {
            return !isValidProfileId(profile.id);
          }),
      m_profiles.end());

  for (auto const &profile : m_profiles)
    saveProfile(profile);

  saveProfileIndex();
}

} // namespace blitz
