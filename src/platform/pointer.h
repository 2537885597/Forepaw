#pragma once

#ifndef OEMRESOURCE
#define OEMRESOURCE
#endif
#include <windows.h>

#include <vector>

namespace fp {

// Replaces the standard system cursors with a custom 32-bit alpha cursor rendered
// from the cat pose, and can restore the user's original cursors at any time.
class PointerManager {
 public:
  PointerManager() = default;
  ~PointerManager();

  // Snapshots the user's current system cursors so they can be restored.
  bool Init();

  // Builds an HCURSOR from premultiplied BGRA pixels (top-down, w*h*4 bytes) and
  // installs it for the common system cursor roles.
  bool ApplyFromSurface(const void* pixels, int w, int h, int hotX, int hotY);

  // Restores saved cursors (falls back to the Windows default cursor scheme).
  void Restore();

  bool replaced() const { return replaced_; }
  bool initialized() const { return inited_; }

 private:
  struct Saved {
    DWORD id;
    HCURSOR handle;
  };
  std::vector<Saved> saved_;
  bool inited_ = false;
  bool replaced_ = false;
};

// Resets all system cursors to the current Windows cursor scheme.
void RestoreSystemCursorsDefaults();

}  // namespace fp