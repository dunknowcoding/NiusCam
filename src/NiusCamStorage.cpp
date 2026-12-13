#ifdef NIUSCAM_STORAGE_IMPLEMENTATION

#include "NiusCamStorage.h"
#include "detail/JpegReplacement.h"

#include <SD.h>
#include <SD_MMC.h>
#include <SPI.h>

namespace NiusCam {

NIUSCAM_OPTIONAL_INLINE Storage::Storage()
    : fs_(nullptr), bus_(StorageBus::None) {}
NIUSCAM_OPTIONAL_INLINE Storage::~Storage() { end(); }

NIUSCAM_OPTIONAL_INLINE Result Storage::begin(uint32_t frequencyHz) {
  return begin(BoardProfiles::Default(), frequencyHz);
}

NIUSCAM_OPTIONAL_INLINE Result Storage::begin(const BoardProfile &board,
                                              uint32_t frequencyHz) {
  end();
  if (frequencyHz < 100000 || frequencyHz > 40000000)
    return Result(Error::InvalidArgument);
  const StoragePins &p = board.storage;
  if (p.bus == StorageBus::SdMmc1Bit) {
    if (p.clk < 0 || p.cmdOrMosi < 0 || p.data0OrMiso < 0)
      return Result(Error::InvalidArgument);
    if (!SD_MMC.setPins(p.clk, p.cmdOrMosi, p.data0OrMiso))
      return Result(Error::StorageFailed);
    if (!SD_MMC.begin("/sdcard", true, false, frequencyHz, 5)) {
      SD_MMC.end();
      delay(50);
      if (!SD_MMC.begin("/sdcard", true, false, min(frequencyHz, 4000000UL), 5))
        return Result(Error::StorageFailed);
    }
    fs_ = &SD_MMC;
    bus_ = p.bus;
    return Result();
  }
  if (p.bus == StorageBus::Spi) {
    if (p.clk < 0 || p.cmdOrMosi < 0 || p.data0OrMiso < 0 || p.cs < 0)
      return Result(Error::InvalidArgument);
    const uint32_t speeds[] = {frequencyHz, 4000000, 1000000};
    bool mounted = false;
    for (uint8_t attempt = 0; attempt < 3 && !mounted; ++attempt) {
      if (attempt > 0 && speeds[attempt] == speeds[attempt - 1])
        continue;
      SD.end();
      SPI.end();
      pinMode(p.cs, OUTPUT);
      digitalWrite(p.cs, HIGH);
      delay(10);
      SPI.begin(p.clk, p.data0OrMiso, p.cmdOrMosi, p.cs);
      mounted = SD.begin(p.cs, SPI, speeds[attempt], "/sd", 5, false);
      if (!mounted)
        delay(50);
    }
    if (!mounted) {
      SPI.end();
      return Result(Error::StorageFailed);
    }
    fs_ = &SD;
    bus_ = p.bus;
    return Result();
  }
  return Result(Error::Unsupported);
}

NIUSCAM_OPTIONAL_INLINE void Storage::end() {
  if (bus_ == StorageBus::SdMmc1Bit)
    SD_MMC.end();
  if (bus_ == StorageBus::Spi) {
    SD.end();
    SPI.end();
  }
  fs_ = nullptr;
  bus_ = StorageBus::None;
}

NIUSCAM_OPTIONAL_INLINE StorageInfo Storage::info() const {
  StorageInfo value = {fs_ != nullptr, 0, 0, 0, bus_};
  if (bus_ == StorageBus::SdMmc1Bit) {
    value.capacityBytes = SD_MMC.cardSize();
    value.usedBytes = SD_MMC.usedBytes();
  } else if (bus_ == StorageBus::Spi) {
    value.capacityBytes = SD.cardSize();
    value.usedBytes = SD.usedBytes();
  }
  value.freeBytes = value.capacityBytes > value.usedBytes
                        ? value.capacityBytes - value.usedBytes
                        : 0;
  return value;
}

NIUSCAM_OPTIONAL_INLINE Result Storage::ensureDirectory(const char *path) {
  if (!fs_ || !path || path[0] != '/')
    return Result(Error::InvalidArgument);
  if (fs_->exists(path))
    return Result();
  return fs_->mkdir(path) ? Result() : Result(Error::StorageFailed);
}

NIUSCAM_OPTIONAL_INLINE Result Storage::saveJpeg(const Frame &frame,
                                                 const char *path, bool atomic,
                                                 ProgressCallback progress,
                                                 void *context) {
  if (!fs_ || !frame || !path || path[0] != '/')
    return Result(Error::InvalidArgument);
  if (frame.nativeFormat() != PIXFORMAT_JPEG)
    return Result(Error::Unsupported);

  String target(path);
  String output = atomic ? target + ".part" : target;
  String backup;
  if (atomic) {
    backup = target + ".bak";
    // Do not move a directory out of the way to install a regular file.
    if (fs_->exists(target)) {
      File existing = fs_->open(target, FILE_READ);
      if (!existing || existing.isDirectory())
        return Result(Error::StorageFailed);
    }
    if (fs_->exists(backup)) {
      File existing = fs_->open(backup, FILE_READ);
      if (!existing || existing.isDirectory())
        return Result(Error::StorageFailed);
    }
    if (!detail::recoverJpegTarget(*fs_, target, backup))
      return Result(Error::StorageFailed);
  }
  if (fs_->exists(output) && !fs_->remove(output))
    return Result(Error::StorageFailed);
  File file = fs_->open(output, FILE_WRITE);
  if (!file)
    return Result(Error::StorageFailed);
  const uint32_t started = millis();
  size_t written = 0;
  const size_t chunkSize = 16384;
  while (written < frame.size()) {
    const size_t requested = min(chunkSize, frame.size() - written);
    const size_t chunkWritten = file.write(frame.data() + written, requested);
    if (chunkWritten != requested)
      break;
    written += chunkWritten;
    if (progress) {
      const uint32_t elapsed = millis() - started;
      const float rate = elapsed ? written * 1000.0f / elapsed : 0;
      TransferProgress update = {written, frame.size(), elapsed, rate,
                                 rate > 0 ? (frame.size() - written) / rate
                                          : 0};
      progress(update, context);
    }
    delay(0);
  }
  file.flush();
  file.close();
  if (written != frame.size()) {
    fs_->remove(output);
    return Result(Error::StorageFailed);
  }
  if (atomic && !detail::commitJpegTarget(*fs_, target, output, backup))
    return Result(Error::StorageFailed);
  return Result();
}

NIUSCAM_OPTIONAL_INLINE Result Storage::saveNextJpeg(const Frame &frame,
                                                     const char *directory,
                                                     const char *prefix,
                                                     uint32_t *sequence) {
  if (!directory || !prefix)
    return Result(Error::InvalidArgument);
  Result directoryResult = ensureDirectory(directory);
  if (!directoryResult)
    return directoryResult;
  uint32_t index = sequence ? *sequence : 0;
  char path[96];
  for (; index < 1000000UL; ++index) {
    const int length = snprintf(path, sizeof(path), "%s/%s%06lu.jpg", directory,
                                prefix, static_cast<unsigned long>(index));
    if (length <= 0 || static_cast<size_t>(length) >= sizeof(path))
      return Result(Error::InvalidArgument);
    const String target(path);
    const String part = target + ".part";
    const String backup = target + ".bak";
    if (!detail::jpegTargetOccupied(*fs_, target, part, backup))
      break;
  }
  if (index >= 1000000UL)
    return Result(Error::StorageFailed);
  Result result = saveJpeg(frame, path, true);
  if (result && sequence)
    *sequence = index + 1;
  return result;
}

NIUSCAM_OPTIONAL_INLINE Result Storage::recordJpegs(Camera &camera,
                                                    uint32_t count,
                                                    uint32_t intervalMs,
                                                    const char *directory,
                                                    uint32_t *saved) {
  if (!fs_ || !camera.isReady() || count == 0)
    return Result(Error::InvalidArgument);
  uint32_t completed = 0;
  uint32_t sequence = 0;
  uint32_t nextAt = millis();
  for (uint32_t i = 0; i < count; ++i) {
    const int32_t wait = static_cast<int32_t>(nextAt - millis());
    if (wait > 0)
      delay(static_cast<uint32_t>(wait));
    Frame frame = camera.capture();
    if (!frame) {
      if (saved)
        *saved = completed;
      return Result(Error::CaptureFailed);
    }
    Result result = saveNextJpeg(frame, directory, "IMG", &sequence);
    if (!result) {
      if (saved)
        *saved = completed;
      return result;
    }
    ++completed;
    nextAt += intervalMs;
  }
  if (saved)
    *saved = completed;
  return Result();
}

} // namespace NiusCam

#endif // NIUSCAM_STORAGE_IMPLEMENTATION
