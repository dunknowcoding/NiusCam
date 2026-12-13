#pragma once

namespace NiusCam {
namespace detail {

// Reserve interrupted replacements when looking for a fresh sequence name.
template <typename Fs, typename Path>
bool jpegTargetOccupied(Fs &fs, const Path &target, const Path &temporary,
                        const Path &backup) {
  return fs.exists(target) || fs.exists(backup) || fs.exists(temporary);
}

// A filesystem such as FAT can refuse rename() when the destination exists.
// Keep the last accepted photo recoverable until the new one has its name.
template <typename Fs, typename Path>
bool recoverJpegTarget(Fs &fs, const Path &target, const Path &backup) {
  if (!fs.exists(backup))
    return true;
  if (fs.exists(target))
    return fs.remove(backup);
  return fs.rename(backup, target);
}

template <typename Fs, typename Path>
bool commitJpegTarget(Fs &fs, const Path &target, const Path &temporary,
                      const Path &backup) {
  const bool hadTarget = fs.exists(target);
  if (hadTarget && !fs.rename(target, backup)) {
    fs.remove(temporary);
    return false;
  }

  if (!fs.rename(temporary, target)) {
    // If restoring the old name also fails, leave both copies on disk. A
    // later save attempts to restore the backup before clearing .part.
    if (!hadTarget || fs.rename(backup, target))
      fs.remove(temporary);
    return false;
  }

  if (hadTarget)
    fs.remove(backup); // A leftover backup is recoverable on the next save.
  return true;
}

} // namespace detail
} // namespace NiusCam
