#pragma once
/**
 ******************************************************************************
 * Xenia : Xbox 360 Emulator Research Project                                 *
 ******************************************************************************
 * Copyright 2013 Ben Vanik. All rights reserved.                             *
 * Released under the BSD license - see LICENSE in the root for more details. *
 ******************************************************************************
 *
 * @modified    Tom Clay, 2026 - Adapted for ReXGlue runtime
 */

#include <atomic>
#include <memory>
#include <mutex>
#include <utility>
#include <vector>

#include <rex/input/device_assignment.h>
#include <rex/input/input.h>
#include <rex/input/input_driver.h>
#include <rex/input/state_merge.h>
#include <rex/system/interfaces/input.h>

namespace rex::ui {
class Window;
}

namespace rex::input {

class InputSystem : public system::IInputSystem {
 public:
  explicit InputSystem(rex::ui::Window* window);
  ~InputSystem() override;

  rex::ui::Window* window() const { return window_; }

  X_STATUS Setup() override;
  void Shutdown() override;

  void AddDriver(std::unique_ptr<InputDriver> driver);
  void AttachWindow(rex::ui::Window* window);
  void SetActiveCallback(std::function<bool()> callback);

  /// Replaces any previous assignment. Call before the guest starts polling.
  void SetDeviceAssignment(std::unique_ptr<DeviceAssignment> assignment);

  X_RESULT GetCapabilities(uint32_t user_index, uint32_t flags, X_INPUT_CAPABILITIES* out_caps);
  X_RESULT GetState(uint32_t user_index, X_INPUT_STATE* out_state);
  bool IsUserConnected(uint32_t user_index);  // hexic2-nx: a controller now, without a read (xam_guest_signin_on_connect)
  // gears-nx (2026-12-01, input_shared_until_coop): whether the assignment switches (false: another assignment);
  // one controller per player (true) or every controller as player 1 (false); and whether controller slot N has a
  // device whichever view the game sees.
  bool SwitchesForCoop() const;
  void SetPerSlotPlayers(bool on);
  bool PerSlotPlayers() const;
  bool IsSlotConnected(uint32_t user_index);
  // Whether controller slot N's device had a button down within the last `ms` milliseconds (the controller that
  // opened the game's sign-in screen).
  bool SlotPressedWithin(uint32_t user_index, int64_t ms);
  X_RESULT SetState(uint32_t user_index, X_INPUT_VIBRATION* vibration);
  X_RESULT GetKeystroke(uint32_t user_index, uint32_t flags, X_INPUT_KEYSTROKE* out_keystroke);

 private:
  /// Re-enumerates every driver and notifies the assignment when the set
  /// changed.
  void RefreshDevices();
  InputDriver* DriverForDevice(DeviceId id);
  const DeviceInfo* DeviceInfoFor(DeviceId id) const;

  rex::ui::Window* window_ = nullptr;

  std::vector<std::unique_ptr<InputDriver>> drivers_;

  std::unique_ptr<DeviceAssignment> assignment_;
  ActiveDeviceTracker active_devices_;
  // gears-nx (2026-12-01): when each device last had a button down, steady_clock milliseconds (GetState; under
  // devices_mutex_). See SlotPressedWithin.
  std::vector<std::pair<DeviceId, int64_t>> last_press_ms_;

  // Ordered by ordinal. Ordinals are never recycled, so unplugging pad one
  // does not renumber pad two.
  std::vector<DeviceInfo> devices_;
  std::vector<InputDriver*> device_owners_;

  // Fork addition: when the controllers were last enumerated, in steady_clock nanoseconds. RefreshDevices used
  // to be called on every GetState, SetState and GetCapabilities from the game (several per frame),
  // allocating memory and querying every driver each time. See RefreshDevices.
  std::atomic<int64_t> last_refresh_ns_{0};

  // sasrt-nx (2026-11-08; ported to rr6-nx and renut-ultimate the same day). A console crash: a double free inside
  // RefreshDevices, called from XamInputGetCapabilities. The game calls the controller functions from more than one
  // thread, and RefreshDevices rebuilds devices_ and device_owners_ (clear, then push_back) with no lock while
  // another thread reads or rebuilds them; its 50 ms check is a load then a store, so two threads can both pass it.
  // Every entry that refreshes or reads them holds this. Recursive, because those entries call one another
  // (GetState: RefreshDevices, DriverForDevice). Taken after the read hooks, never around them.
  mutable std::recursive_mutex devices_mutex_;
};

/// Create a default InputSystem with SDL + NOP drivers.
/// In tool mode, only the NOP driver is added.
std::unique_ptr<InputSystem> CreateDefaultInputSystem(bool tool_mode);

}  // namespace rex::input
