#include <cassert>
#include <map>
#include <set>
#include <string>
#include <utility>

#include "../src/detail/JpegReplacement.h"

struct FatLikeFs {
  std::map<std::string, std::string> files;
  std::set<std::pair<std::string, std::string>> rejectedRenames;
  std::set<std::string> rejectedRemoves;

  bool exists(const std::string &path) const { return files.count(path) != 0; }
  bool remove(const std::string &path) {
    return !rejectedRemoves.count(path) && files.erase(path) != 0;
  }
  bool rename(const std::string &from, const std::string &to) {
    if (!exists(from) || exists(to) || rejectedRenames.count({from, to}))
      return false;
    files[to] = files.at(from);
    files.erase(from);
    return true;
  }
};

int main() {
  using NiusCam::detail::commitJpegTarget;
  using NiusCam::detail::jpegTargetOccupied;
  using NiusCam::detail::recoverJpegTarget;
  const std::string target = "/photo.jpg";
  const std::string part = target + ".part";
  const std::string backup = target + ".bak";
  using Files = std::map<std::string, std::string>;
  const Files staged{{target, "old JPEG"}, {part, "new JPEG"}};
  const Files onlyNew{{target, "new JPEG"}};
  const Files onlyOld{{target, "old JPEG"}};

  FatLikeFs empty;
  assert(!jpegTargetOccupied(empty, target, part, backup));
  for (const auto &occupiedPath : {target, part, backup}) {
    FatLikeFs existing{{{occupiedPath, "occupied"}}, {}, {}};
    assert(jpegTargetOccupied(existing, target, part, backup));
  }

  FatLikeFs fresh{{{part, "new JPEG"}}, {}, {}};
  assert(commitJpegTarget(fresh, target, part, backup));
  assert(fresh.files == onlyNew);

  FatLikeFs succeeds{staged, {}, {}};
  assert(commitJpegTarget(succeeds, target, part, backup));
  assert(succeeds.files == onlyNew);

  FatLikeFs renameOldFails{staged, {{target, backup}}, {}};
  assert(!commitJpegTarget(renameOldFails, target, part, backup));
  assert(renameOldFails.files == onlyOld);

  FatLikeFs renameNewFails{staged, {{part, target}}, {}};
  assert(!commitJpegTarget(renameNewFails, target, part, backup));
  assert(renameNewFails.files == onlyOld);

  FatLikeFs rollbackFails{staged, {{part, target}, {backup, target}}, {}};
  assert(!commitJpegTarget(rollbackFails, target, part, backup));
  assert(!rollbackFails.exists(target));
  assert(rollbackFails.files.at(backup) == "old JPEG");
  assert(rollbackFails.files.at(part) == "new JPEG");
  assert(!recoverJpegTarget(rollbackFails, target, backup));
  rollbackFails.rejectedRenames.clear();
  assert(recoverJpegTarget(rollbackFails, target, backup));
  assert(rollbackFails.files == staged);

  FatLikeFs cleanupFails{staged, {}, {backup}};
  assert(commitJpegTarget(cleanupFails, target, part, backup));
  assert(cleanupFails.files.at(target) == "new JPEG");
  assert(cleanupFails.files.at(backup) == "old JPEG");
  assert(!recoverJpegTarget(cleanupFails, target, backup));
  cleanupFails.rejectedRemoves.clear();
  assert(recoverJpegTarget(cleanupFails, target, backup));
  assert(cleanupFails.files == onlyNew);
}
