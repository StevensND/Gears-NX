#pragma once
/**
 * @file        rex/input/device_assignment.h
 * @brief       Policy assigning physical input devices to guest user indices.
 *
 * @copyright   Copyright (c) 2026 Tom Clay <tomc@tctechstuff.com>
 *              All rights reserved.
 *
 * @license     BSD 3-Clause License
 *              See LICENSE file in the project root for full license text.
 */

#include <atomic>
#include <cstdint>
#include <vector>

#include <rex/input/device.h>

namespace rex::input {

class DeviceAssignment {
 public:
  virtual ~DeviceAssignment() = default;

  /// Devices arrive sorted by ordinal.
  virtual void OnDevicesChanged(const std::vector<DeviceInfo>& devices) = 0;

  /// An empty result means the guest sees X_ERROR_DEVICE_NOT_CONNECTED.
  virtual void DevicesForUser(uint32_t user_index, std::vector<DeviceId>& out) const = 0;
};

/// Device ordinal N feeds guest user N. Synthetic devices feed user 0.
class SlotAssignment final : public DeviceAssignment {
 public:
  void OnDevicesChanged(const std::vector<DeviceInfo>& devices) override;
  void DevicesForUser(uint32_t user_index, std::vector<DeviceId>& out) const override;

 private:
  std::vector<std::vector<DeviceId>> users_ = std::vector<std::vector<DeviceId>>(kMaxGuestUsers);
};

/// Every device feeds guest user 0. Users 1 and up report not connected. For
/// single-player titles that only ever poll user 0.
class SharedAssignment final : public DeviceAssignment {
 public:
  void OnDevicesChanged(const std::vector<DeviceInfo>& devices) override;
  void DevicesForUser(uint32_t user_index, std::vector<DeviceId>& out) const override;

 private:
  std::vector<DeviceId> user0_;
};

/// gears-nx (2026-12-01, input_shared_until_coop): SharedAssignment until the game asks for more than one player
/// (XamShowSigninUI with two or more panes), then SlotAssignment; back to shared when it asks for one again. Both views
/// are kept up to date, so the switch is one atomic flag (no assignment replaced while a game thread reads).
class SharedUntilCoopAssignment final : public DeviceAssignment {
 public:
  void OnDevicesChanged(const std::vector<DeviceInfo>& devices) override {
    shared_.OnDevicesChanged(devices);
    slots_.OnDevicesChanged(devices);
  }
  /// Shared: user 0 gets every device, and users 1-3 their own slot's too, so the game still sees controller 2 press
  /// Y to sign in for split-screen (B18, users 1-3 not connected: the second controller could never sign in).
  /// InputSystem::GetState passes them only that Y while shared. They are not signed in, so the single-player campaign
  /// still sees one profile.
  void DevicesForUser(uint32_t user_index, std::vector<DeviceId>& out) const override {
    if (per_slot_.load(std::memory_order_acquire) || user_index != 0)
      slots_.DevicesForUser(user_index, out);
    else
      shared_.DevicesForUser(user_index, out);
  }
  void SetPerSlot(bool on) { per_slot_.store(on, std::memory_order_release); }
  bool per_slot() const { return per_slot_.load(std::memory_order_acquire); }
  /// Whether controller slot N has a device, whichever view the game sees now.
  bool SlotHasDevice(uint32_t user_index) const {
    std::vector<DeviceId> ids;
    slots_.DevicesForUser(user_index, ids);
    return !ids.empty();
  }
  /// Controller slot N's devices, whichever view the game sees now.
  void SlotDevices(uint32_t user_index, std::vector<DeviceId>& out) const { slots_.DevicesForUser(user_index, out); }

 private:
  SharedAssignment shared_;
  SlotAssignment slots_;
  std::atomic<bool> per_slot_{false};
};

}  // namespace rex::input
