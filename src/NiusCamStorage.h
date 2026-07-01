#pragma once

#include "NiusCam.h"

#include <FS.h>

namespace NiusCam {

struct StorageInfo {
  bool mounted;
  uint64_t capacityBytes;
  uint64_t usedBytes;
  uint64_t freeBytes;
  StorageBus bus;
};

struct TransferProgress {
  size_t completedBytes;
  size_t totalBytes;
  uint32_t elapsedMs;
  float bytesPerSecond;
  float etaSeconds;
};

typedef void (*ProgressCallback)(const TransferProgress &progress,
                                 void *context);

class Storage {
public:
  Storage();
  ~Storage();
  Storage(const Storage &) = delete;
  Storage &operator=(const Storage &) = delete;

  Result begin(uint32_t frequencyHz = 10000000);
  Result begin(const BoardProfile &board, uint32_t frequencyHz = 10000000);
  void end();
  bool mounted() const { return fs_ != nullptr; }
  StorageInfo info() const;
  Result saveJpeg(const Frame &frame, const char *path, bool atomic = true,
                  ProgressCallback progress = nullptr, void *context = nullptr);
  Result saveNextJpeg(const Frame &frame, const char *directory = "/niuscam",
                      const char *prefix = "IMG", uint32_t *sequence = nullptr);
  Result recordJpegs(Camera &camera, uint32_t count, uint32_t intervalMs,
                     const char *directory = "/niuscam",
                     uint32_t *saved = nullptr);
  fs::FS *native() { return fs_; }

private:
  Result ensureDirectory(const char *path);
  fs::FS *fs_;
  StorageBus bus_;
};

} // namespace NiusCam

#define NIUSCAM_STORAGE_IMPLEMENTATION
#define NIUSCAM_OPTIONAL_INLINE inline
#include "NiusCamStorage.cpp"
#undef NIUSCAM_OPTIONAL_INLINE
#undef NIUSCAM_STORAGE_IMPLEMENTATION
