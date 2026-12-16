#include "BackupStore.hpp"

#include <algorithm>
#include <filesystem>
#include <fmt/chrono.h>
#include <asp/fs/fs.hpp>

#include "../GlobalStore.hpp"
#include "../../events/ProfilesChangedEvent.hpp"
#include "../../utils/getOr.hpp"
#include "../../utils/backgroundWriter.hpp"

namespace blitz
{
using namespace geode::prelude;

namespace
{
  const char *META_FILE = "meta.json";
  const char *PROFILES_FOLDER = "profiles";

  asp::fs::Path getProfilesDir()
  {
    return Mod::get()->getSaveDir() / "profiles";
  }

  std::string toString(asp::fs::PathView path)
  {
    return path.string();
  }

  // Copies the files of a folder, not its subfolders
  geode::Result<> copyFiles(asp::fs::Path const &from, asp::fs::Path const &to)
  {
    if (auto result = asp::fs::createDirAll(to); result.isErr())
      return geode::Err(fmt::format("Failed to create {}: {}", toString(to), result.unwrapErr().message()));

    auto entries = asp::fs::iterDir(from);

    if (entries.isErr())
      return geode::Err(fmt::format("Failed to read {}: {}", toString(from), entries.unwrapErr().message()));

    for (auto const &entry : entries.unwrap())
    {
      if (entry.isErr())
        return geode::Err(fmt::format(
            "Failed to inspect an entry in {}: {}",
            toString(from), entry.unwrapErr().message()));

      if (!entry.unwrap().isFile())
        continue;

      auto const &path = entry.unwrap().path;
      const auto name = path.filename();

      if (!name)
        return geode::Err(fmt::format(
            "Failed to read a file name in {}", toString(from)));

      // asp::fs::copy replaces an existing file
      if (auto result = asp::fs::copy(path, to / *name); result.isErr())
        return geode::Err(fmt::format("Failed to copy {}: {}", toString(*name), result.unwrapErr().message()));
    }

    return geode::Ok();
  }

  std::uintmax_t getFolderSize(asp::fs::Path const &path)
  {
    std::uintmax_t size = 0;

    auto entries = asp::fs::iterDirRecursive(path);

    if (entries.isErr())
      return size;

    for (auto const &entry : entries.unwrap())
    {
      if (entry.isErr() || !entry.unwrap().isFile())
        continue;

      if (auto fileSize = asp::fs::fileSize(entry.unwrap().path); fileSize.isOk())
        size += fileSize.unwrap();
    }

    return size;
  }

  bool isEmptyDir(asp::fs::Path const &path)
  {
    auto entries = asp::fs::iterDir(path);

    if (entries.isErr())
      return true;

    for (auto const &entry : entries.unwrap())
    {
      if (entry.isOk())
        return false;
    }

    return true;
  }

  // Backup ids are folder names made by create(), nothing else is touched
  bool isValidId(std::string const &id)
  {
    return !id.empty() &&
           id.find("..") == std::string::npos &&
           id.find('/') == std::string::npos &&
           id.find('\\') == std::string::npos;
  }
}

const char *getBackupReasonName(BackupReason reason)
{
  switch (reason)
  {
  case BackupReason::Manual:
    return "Manual";
  case BackupReason::BeforeDelete:
    return "Before delete";
  case BackupReason::BeforeImport:
    return "Before import";
  case BackupReason::BeforeStartposChange:
    return "Before start pos change";
  case BackupReason::BeforeRestore:
    return "Before restore";
  default:
    return "Automatic";
  }
}

BackupStore *BackupStore::get()
{
  static BackupStore instance;
  return &instance;
}

asp::fs::Path BackupStore::getDir() const
{
  return Mod::get()->getSaveDir() / "backups";
}

// ! --- Create --- !

geode::Result<BackupInfo> BackupStore::create(BackupReason reason, std::string const &note)
{
  const auto profilesDir = getProfilesDir();

  // The backup copies the files as they were last saved
  backgroundWriter::flush();

  if (!asp::fs::exists(profilesDir) || isEmptyDir(profilesDir))
    return geode::Err("There are no profiles to back up");

  // ! --- A free folder name, two backups can land in one second --- !
  const auto now = std::time(nullptr);
  const auto baseId = fmt::format("{:%Y%m%d-%H%M%S}", geode::localtime(now));

  std::string id = baseId;

  for (int i = 2; asp::fs::exists(getDir() / id); ++i)
    id = fmt::format("{}-{}", baseId, i);

  const auto path = getDir() / id;

  if (auto result = copyFiles(profilesDir, path / PROFILES_FOLDER); result.isErr())
  {
    (void)asp::fs::removeDirAll(path, false);
    return geode::Err(result.unwrapErr());
  }

  // ! --- Meta --- !
  BackupInfo info;
  info.id = id;
  info.path = path;
  info.createdAt = now;
  info.reason = reason;
  info.note = note;

  for (auto const &profile : GlobalStore::get()->getProfiles())
    info.profileNames.push_back(profile.profileName);

  auto names = matjson::Value::array();

  for (auto const &name : info.profileNames)
    names.push(name);

  auto meta = matjson::Value::object();
  meta["createdAt"] = info.createdAt;
  meta["reason"] = static_cast<int>(reason);
  meta["reasonName"] = getBackupReasonName(reason);
  meta["note"] = note;
  meta["profileNames"] = names;

  if (auto result = file::writeStringSafe(path / META_FILE, meta.dump()); result.isErr())
    log::warn("Failed to write backup meta {}: {}", id, result.unwrapErr());

  info.size = getFolderSize(path);

  log::info("Profiles backed up to {} ({})", id, getBackupReasonName(reason));

  rotate();

  return geode::Ok(info);
}

void BackupStore::createAutomaticIfDue()
{
  if (!Mod::get()->getSettingValue<bool>("auto-backups"))
    return;

  const auto intervalHours = Mod::get()->getSettingValue<int64_t>("backups-interval");
  std::time_t lastAutomatic = 0;

  for (auto const &backup : list())
  {
    if (backup.reason == BackupReason::Automatic)
    {
      lastAutomatic = backup.createdAt;
      break;
    }
  }

  if (lastAutomatic > 0 && std::time(nullptr) - lastAutomatic < intervalHours * 60 * 60)
    return;

  if (auto result = create(BackupReason::Automatic); result.isErr())
    log::info("Automatic backup skipped: {}", result.unwrapErr());
}

// ! --- List --- !

std::vector<BackupInfo> BackupStore::list() const
{
  std::vector<BackupInfo> backups;

  auto entries = asp::fs::iterDir(getDir());

  if (entries.isErr())
    return backups;

  for (auto const &entry : entries.unwrap())
  {
    if (entry.isErr() || !entry.unwrap().isDir())
      continue;

    const auto name = entry.unwrap().path.filename();

    if (!name)
      continue;

    BackupInfo info;
    info.path = entry.unwrap().path;
    info.id = toString(*name);

    if (auto meta = file::readJson(info.path / META_FILE); meta.isOk())
    {
      auto json = meta.unwrap();

      info.createdAt = getOr<std::time_t>(json, "createdAt", 0);
      info.reason = static_cast<BackupReason>(getOr<int>(json, "reason", 0));
      info.note = getOr<std::string>(json, "note", "");
      info.profileNames = getOr<std::vector<std::string>>(json, "profileNames", {});
    }

    // A folder without meta still shows up, dated by the folder itself
    if (info.createdAt <= 0)
    {
      if (auto meta = asp::fs::metadata(info.path); meta.isOk() && meta.unwrap().modifiedAt)
        info.createdAt = meta.unwrap().modifiedAt->to_time_t();
    }

    info.size = getFolderSize(info.path);
    backups.push_back(std::move(info));
  }

  std::sort(backups.begin(), backups.end(), [](BackupInfo const &a, BackupInfo const &b)
            { return a.createdAt != b.createdAt ? a.createdAt > b.createdAt : a.id > b.id; });

  return backups;
}

// ! --- Restore and remove --- !

geode::Result<> BackupStore::restore(std::string const &id)
{
  if (!isValidId(id))
    return geode::Err("Invalid backup");

  backgroundWriter::flush();

  const auto source = getDir() / id / PROFILES_FOLDER;

  if (!asp::fs::exists(source))
    return geode::Err("The backup has no profiles folder");

  // Build and validate the replacement before touching the current profiles.
  const auto profilesDir = getProfilesDir();
  const auto parent = profilesDir.parent();
  if (!parent)
    return geode::Err("Failed to locate the profiles directory parent");

  const auto parentDir = *parent;
  const auto stagingDir = parentDir / "profiles.restore-tmp";
  const auto previousDir = parentDir / "profiles.restore-old";

  if (asp::fs::exists(stagingDir))
    (void)asp::fs::removeDirAll(stagingDir, false);
  if (asp::fs::exists(previousDir))
    return geode::Err("A previous restore backup already exists; refusing to overwrite it");

  if (auto result = copyFiles(source, stagingDir); result.isErr())
  {
    (void)asp::fs::removeDirAll(stagingDir, false);
    return result;
  }

  // Validate the index's type and every referenced profile before replacing anything.
  auto indexJson = file::readJson(stagingDir / "index.json");
  if (indexJson.isErr())
  {
    (void)asp::fs::removeDirAll(stagingDir, false);
    return geode::Err("The backup is incomplete: profile index is missing or invalid");
  }

  auto profileIds = indexJson.unwrap().as<std::vector<std::string>>();
  if (profileIds.isErr())
  {
    (void)asp::fs::removeDirAll(stagingDir, false);
    return geode::Err("The backup is incomplete: profile index has an invalid format");
  }

  if (profileIds.unwrap().empty())
  {
    (void)asp::fs::removeDirAll(stagingDir, false);
    return geode::Err("The backup contains no profiles");
  }

  for (auto const &profileId : profileIds.unwrap())
  {
    if (!isValidId(profileId))
    {
      (void)asp::fs::removeDirAll(stagingDir, false);
      return geode::Err("The backup contains an invalid profile ID");
    }

    auto profileJson = file::readJson(stagingDir / fmt::format("{}.json", profileId));
    if (profileJson.isErr())
    {
      (void)asp::fs::removeDirAll(stagingDir, false);
      return geode::Err(fmt::format("The backup is missing profile {}", profileId));
    }

    auto profile = profileJson.unwrap().as<Profile>();
    if (profile.isErr() || profile.unwrap().id != profileId)
    {
      (void)asp::fs::removeDirAll(stagingDir, false);
      return geode::Err(fmt::format("The backup contains an invalid profile {}", profileId));
    }
  }

  // ! The current state can be brought back too
  if (auto result = create(BackupReason::BeforeRestore, id); result.isErr())
    log::info("No backup before restore: {}", result.unwrapErr());

  // Rename the old directory out of the way, then install the prepared copy.
  // If installation fails, put the old directory back.
  std::error_code ec;
  const bool hadProfiles = asp::fs::exists(profilesDir);

  if (hadProfiles)
  {
    std::filesystem::rename(std::filesystem::path(profilesDir.string()), std::filesystem::path(previousDir.string()), ec);
    if (ec)
    {
      (void)asp::fs::removeDirAll(stagingDir, false);
      return geode::Err(fmt::format("Failed to preserve current profiles: {}", ec.message()));
    }
  }

  ec.clear();
  std::filesystem::rename(std::filesystem::path(stagingDir.string()), std::filesystem::path(profilesDir.string()), ec);

  if (ec)
  {
    if (hadProfiles)
    {
      std::error_code rollbackError;
      std::filesystem::rename(std::filesystem::path(previousDir.string()), std::filesystem::path(profilesDir.string()), rollbackError);
      if (rollbackError)
        return geode::Err(fmt::format(
            "Failed to install restored profiles ({}); rollback also failed ({})",
            ec.message(), rollbackError.message()));
    }

    (void)asp::fs::removeDirAll(stagingDir, false);
    return geode::Err(fmt::format("Failed to install restored profiles: {}", ec.message()));
  }

  if (hadProfiles)
    (void)asp::fs::removeDirAll(previousDir, false);

  GlobalStore::get()->reloadProfiles();
  ProfilesChangedEvent().send();

  return geode::Ok();
}

geode::Result<> BackupStore::remove(std::string const &id)
{
  if (!isValidId(id))
    return geode::Err("Invalid backup");

  if (auto result = asp::fs::removeDirAll(getDir() / id, false); result.isErr())
    return geode::Err(fmt::format("Failed to delete the backup: {}", result.unwrapErr().message()));

  return geode::Ok();
}

void BackupStore::rotate()
{
  const auto keep = std::max<int64_t>(1, Mod::get()->getSettingValue<int64_t>("backups-keep"));
  int64_t automatic = 0;

  for (auto const &backup : list())
  {
    if (backup.reason != BackupReason::Automatic)
      continue;

    if (++automatic > keep)
      (void)remove(backup.id);
  }
}

} // namespace blitz
