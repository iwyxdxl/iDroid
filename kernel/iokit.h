// SPDX-License-Identifier: GPL-3.0-or-later

// IOKit, as the kernel side of IOKitLib sees it: the registry (loaded from
// /System/Library/Caches/idroid/registry.bin, built by tools/fwprep/registry.go), matching,
// properties in binary and XML form, iterators and user-client connections.
#pragma once
#include "mig.h"

namespace idroid::iokit {

// Allocates the shared input queue before guest processes fork.
void init_input();

// Built-in panel geometry reported by IOMobileFramebufferShim and touch rim detection
// (defaults to iPhone14,7: 1170 x 2532 at 460 ppi; overridable with --panel WxH[@PPI]).
extern uint32_t g_panel_width;
extern uint32_t g_panel_height;
extern uint32_t g_panel_ppi;
extern int g_touch_rotate;  // degrees (0, 90, 180, 270) applied to touch-as-trackpad deltas

// Answers an IOKit MIG request (ids 2800..2899) sent to the main port or to an IOKit
// object. Returns false if the routine is not one handled here.
bool serve(mig::Kobj kind, const mig::Request& rq, mig::ReplySpec& out);

// devfs: is `name` ("disk0s1", or "rdisk0s1" for the raw device) the node of a disk in
// the registry (an IOMedia with that BSD name)? Gives its device number.
bool disk_node(const char* name, bool* raw, uint32_t* rdev);

// iokit_user_client_trap(connect, index, p1..p6): a[0] is the connection's name.
uint64_t user_client_trap(const uint64_t* a);

// Before the first fork: the latest device motion, which the process that takes the host's
// samples (backboardd) writes and the FastPath clients of every process (locationd) read.
void init();

// In a fork's child: the display's swaps are shown by a thread of the parent's.
void reset_after_fork();

// Allocate the built-in display state once, before the first guest fork.
void init_panel_power();

// The camera provider delivers at most 30 frames/s, but adjacent arrivals
// can straddle a display tick. Allow one early swap without shifting the
// schedule, so an already camera-paced viewfinder need not wait.
struct PreviewPacer {
  static constexpr uint64_t period = 1000000000ull / 30;
  uint64_t slot = 0;

  uint64_t wait_ns(uint64_t now, uint64_t preview, uint64_t touch) {
    if (!preview || now - preview >= 3 * period || now - touch < 750000000) {
      slot = 0;
      return 0;
    }
    slot = now > slot + 2 * period ? now - period : slot + period;
    return slot > now ? slot - now : 0;
  }
};

// Override the platform serial number (IOPlatformSerialNumber and DeviceTree serial-number)
// reported by IOKit. Empty or null keeps the registry's default.
void set_serial(const char* serial);

}  // namespace idroid::iokit
