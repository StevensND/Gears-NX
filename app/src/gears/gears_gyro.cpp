// gears-nx (2026-11-21): gyro aiming, as in the Switch 2 remake of Ocarina of Time: while aiming (ZL) the view turns
// with the stick and with the controller's motion together, the motion straight onto the view's angles (no stick dead
// zone or curve): turning the controller 10 degrees turns the view 10 degrees times gears_gyro_sensitivity.
//
// The view: the local PlayerController's rotation, {Pitch, Yaw, Roll} at +0xD8 (UE3's Actor.Rotation, which
// PlayerController::UpdateRotation reads and adds the stick to every tick; 65536 = 360 degrees, Yaw growing to the
// right, Pitch up, kept in 0..65535). Found with gears_probe_controllers (2026-11-21, docs/gears-notes.md): the only
// controller of WorldInfo's list (+804, linked by +428) with the vtable 0x820AC758, whose +0xDC moved 22,000 a second
// of the stick held right and +0xD8 up and down with the stick; the others (AI) have 0x8209BF78.
//
// When: after each XamInputGetState of each player (the SDK's g_after_input_state), on the game's input thread, so the
// write never races the game's own update of the rotation; in split-screen each player's own controller turns that
// player's own view (2026-12-02). The motion: libnx's six-axis sensor of the player's controller (the console in
// handheld, the Pro Controller, the right Joy-Con of a pair, a single Joy-Con), its accumulated
// angles (revolutions) since the last call: the horizontal turn about the real vertical (the accelerometer's gravity),
// so the console can be held upright or tilted; the vertical one about the controller's own left-right axis.
#include <switch.h>

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>

#include <rex/cvar.h>
#include <rex/logging.h>
#include <rex/system/kernel_state.h>
#include <rex/system/xmemory.h>

#include "cpu/banjo_hot_common.h"

// gears-nx (2026-11-28, the user): off by default; the player turns it on in the game's controller menu (the Gyro row)
// or here
REXCVAR_DEFINE_STRING(gears_gyro_aiming, "off", "Gears/Input",
                      "Gyro aiming: \"aim\" (the view follows the controller's motion while ZL is held, with the "
                      "stick), \"always\" (whenever the player controls the view) or \"off\"")
    .allowed({"aim", "always", "off"});
REXCVAR_DEFINE_DOUBLE(gears_gyro_sensitivity, 1.0, "Gears/Input",
                      "Gyro aiming: view degrees for each degree the controller turns");
REXCVAR_DEFINE_BOOL(gears_gyro_invert_x, false, "Gears/Input", "Gyro aiming: the horizontal turn reversed");
REXCVAR_DEFINE_BOOL(gears_gyro_invert_y, false, "Gears/Input", "Gyro aiming: the vertical turn reversed");
REXCVAR_DEFINE_BOOL(gears_gyro_log, false, "Gears/Diagnostics",
                    "Gyro aiming: log the sensor's reading every 2 s (angles, steps, velocity, acceleration)");
REXCVAR_DEFINE_INT32(gears_gyro_test_spin, 0, "Gears/Diagnostics",
                     "Gyro aiming's test: this many rotation units (65536 = 360 degrees) added to the view's yaw at "
                     "each input poll, without the sensor")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);

namespace rex::kernel::xam {
extern void (*g_after_input_state)(uint32_t user, void *state);
}

namespace gears::probes {
uint32_t CurrentWorld();
uint8_t *GuestBase();
}  // namespace gears::probes

namespace {

constexpr uint32_t kPlayerControllerVtable = 0x820AC758;
constexpr uint32_t kRotationPitch = 0xD8, kRotationYaw = 0xDC;

uint32_t L32(uint8_t *base, uint32_t address) {
  uint32_t value;
  std::memcpy(&value, ::banjo::hot::Raw(base, address), 4);
  return __builtin_bswap32(value);
}

void S32(uint8_t *base, uint32_t address, uint32_t value) {
  value = __builtin_bswap32(value);
  std::memcpy(::banjo::hot::Raw(base, address), &value, 4);
  ::banjo::hot::Card(base, address, 4);
}

// gears-nx (2026-11-21, the user's crash on quitting): the world the fix-up last saw is freed as the game quits while
// the input poll still runs, and its list then led to an unmapped page (a read of guest 0x3FA623E6). Every pointer is
// checked first: aligned, its bytes on pages of a guest heap that can be read (written, for the rotation).
bool Accessible(uint32_t address, uint32_t bytes, bool write) {
  if (address < 0x10000 || (address & 3) != 0 || address > 0xFFFFFFFFu - bytes) return false;
  auto *kernel = rex::system::kernel_state();
  auto *memory = kernel ? kernel->memory() : nullptr;
  auto *heap = memory ? memory->LookupHeap(address) : nullptr;
  if (!heap) return false;
  const auto access = heap->QueryRangeAccess(address, address + bytes - 1);
  const auto need = write ? rex::memory::PageAccess::kReadWrite : rex::memory::PageAccess::kReadOnly;
  return (uint32_t(access) & uint32_t(need)) == uint32_t(need);
}

uint32_t Follow(uint8_t *base, uint32_t object, uint32_t offset) {
  return Accessible(object + offset, 4, false) ? L32(base, object + offset) : 0;
}

uint32_t FindPlayerController(uint8_t *base) {
  const uint32_t world = gears::probes::CurrentWorld();
  if (world == 0) return 0;
  uint32_t info = Follow(base, world, 80);
  if (info) info = Follow(base, info, 60);
  if (info) info = Follow(base, info, 0);
  if (!info) return 0;
  uint32_t count = 0;
  for (uint32_t c = Follow(base, info, 804); c != 0 && count < 64; c = Follow(base, c, 428), count++)
    if (Follow(base, c, 0) == kPlayerControllerVtable)
      return Accessible(c + kRotationPitch, 8, true) ? c : 0;
  return 0;
}

// gears-nx (2026-12-02, the user's split-screen check: player 1's gyro turned player 2's view): the local
// PlayerController of guest player `user`. UE3 puts each new controller at the head of the list, so the local ones come
// newest first: player 2's (spawned after player 1's, or when it joins) before player 1's. Player N is the Nth from the
// end.
uint32_t FindPlayerController(uint8_t *base, uint32_t user) {
  const uint32_t world = gears::probes::CurrentWorld();
  if (world == 0) return 0;
  uint32_t info = Follow(base, world, 80);
  if (info) info = Follow(base, info, 60);
  if (info) info = Follow(base, info, 0);
  if (!info) return 0;
  uint32_t local[4], found = 0, count = 0;
  for (uint32_t c = Follow(base, info, 804); c != 0 && count < 64; c = Follow(base, c, 428), count++)
    if (Follow(base, c, 0) == kPlayerControllerVtable && found < 4) local[found++] = c;
  if (user >= found) return 0;
  const uint32_t c = local[found - 1 - user];
  return Accessible(c + kRotationPitch, 8, true) ? c : 0;
}

// The sensor of the controller in use, started when it changes.
struct Sensor {
  HidNpadIdType id{};
  uint32_t style = 0;
  HidSixAxisSensorHandle handle{};
  float yaw_sign = 1.0f;
  bool started = false;
  bool have_last = false;
  HidVector last_angle{};
  uint64_t last_sample = 0;
};
// gears-nx (2026-12-02): one per guest player, each read from that player's own controller.
Sensor g_sensors[4];

}  // namespace

namespace rex::input::nx {
extern std::atomic<int> g_guest_player_slot[4];  // switch_input_driver.cpp: 0 the handheld, N npad NoN, -1 none
}

namespace {

bool PickSensor(uint32_t user) {
  struct Choice {
    HidNpadIdType id;
    HidNpadStyleTag style;
    int handles, use;
    float yaw_sign;  // the horizontal turn's sign from this sensor
  };
  // gears-nx (2026-11-21): the user's checks: handheld the right way; the right Joy-Con of a detached pair turned the
  // view the other way (left for right), so the Joy-Cons' horizontal sign is reversed. 2026-12-01 (players of 1.0.0,
  // then the user's check): the Pro Controller turned it the other way too (right for left), so reversed.
  static constexpr Choice kStyles[] = {
      {HidNpadIdType_Handheld, HidNpadStyleTag_NpadHandheld, 1, 0, 1.0f},
      {HidNpadIdType_No1, HidNpadStyleTag_NpadFullKey, 1, 0, -1.0f},
      {HidNpadIdType_No1, HidNpadStyleTag_NpadJoyDual, 2, 1, -1.0f},  // the right Joy-Con
      {HidNpadIdType_No1, HidNpadStyleTag_NpadJoyRight, 1, 0, -1.0f},
      {HidNpadIdType_No1, HidNpadStyleTag_NpadJoyLeft, 1, 0, -1.0f},
  };
  // The controller this player plays with; player 1 without one assigned yet: the handheld, else No1, as before.
  const int slot = rex::input::nx::g_guest_player_slot[user].load(std::memory_order_relaxed);
  if (slot < 0 && user != 0) return false;
  Sensor &sensor = g_sensors[user];
  for (const Choice &style : kStyles) {
    Choice c = style;
    if (slot > 0 && c.id != HidNpadIdType_Handheld) c.id = HidNpadIdType(HidNpadIdType_No1 + (slot - 1));
    else if (slot > 0 || (slot == 0 && c.id != HidNpadIdType_Handheld)) continue;
    if (!(hidGetNpadStyleSet(c.id) & c.style)) continue;
    if (sensor.started && sensor.id == c.id && sensor.style == uint32_t(c.style)) return true;
    if (sensor.started) hidStopSixAxisSensor(sensor.handle);
    HidSixAxisSensorHandle handles[2]{};
    sensor = Sensor{};
    if (R_FAILED(hidGetSixAxisSensorHandles(handles, c.handles, c.id, c.style)) ||
        R_FAILED(hidStartSixAxisSensor(handles[c.use])))
      return false;
    sensor.id = c.id;
    sensor.style = uint32_t(c.style);
    sensor.handle = handles[c.use];
    sensor.yaw_sign = c.yaw_sign;
    sensor.started = true;
    REXLOG_WARN("[gears gyro] player {}: sensor of npad {} style {:X} started", user + 1, int(c.id),
                uint32_t(c.style));
    return true;
  }
  return false;
}

float Wrap(float revolutions) { return revolutions - std::round(revolutions); }  // into [-0.5, 0.5]

// The controller's turn since the last call, in revolutions: (horizontal about gravity, vertical about its x axis).
bool ReadTurn(uint32_t user, float &yaw, float &pitch) {
  yaw = pitch = 0.0f;
  if (!PickSensor(user)) return false;
  Sensor &g_sensor = g_sensors[user];
  HidSixAxisSensorState state{};
  if (hidGetSixAxisSensorStates(g_sensor.handle, &state, 1) == 0) return false;
  if (!g_sensor.have_last || state.sampling_number == g_sensor.last_sample) {
    const bool first = !g_sensor.have_last;
    g_sensor.have_last = true;
    g_sensor.last_angle = state.angle;
    g_sensor.last_sample = state.sampling_number;
    return !first;
  }
  const float dx = Wrap(state.angle.x - g_sensor.last_angle.x);
  const float dy = Wrap(state.angle.y - g_sensor.last_angle.y);
  const float dz = Wrap(state.angle.z - g_sensor.last_angle.z);
  {  // gears_gyro_log: what the sensor gives, every 2 s
    static uint64_t last_log = 0;
    static uint32_t reads = 0;
    reads++;
    const uint64_t now = armGetSystemTick();
    if (REXCVAR_GET(gears_gyro_log) && now - last_log >= armNsToTicks(2'000'000'000ull)) {
      last_log = now;
      REXLOG_WARN("[gears gyro] {} reads; sample {} dt {}; angle {:.4f} {:.4f} {:.4f}; step {:.5f} {:.5f} {:.5f}; "
                  "velocity {:.4f} {:.4f} {:.4f}; accel {:.3f} {:.3f} {:.3f}",
                  reads, state.sampling_number, state.delta_time, state.angle.x, state.angle.y, state.angle.z, dx,
                  dy, dz, state.angular_velocity.x, state.angular_velocity.y, state.angular_velocity.z,
                  state.acceleration.x, state.acceleration.y, state.acceleration.z);
      reads = 0;
    }
  }
  g_sensor.last_angle = state.angle;
  g_sensor.last_sample = state.sampling_number;
  // Gravity (the accelerometer at rest reads the up direction); unknown in free fall: the controller's z then.
  const HidVector a = state.acceleration;
  const float len = std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z);
  if (len > 0.3f)
    yaw = (dx * a.x + dy * a.y + dz * a.z) / len;
  else
    yaw = dz;
  yaw *= g_sensor.yaw_sign;
  pitch = dx;
  return true;
}

}  // namespace

namespace gears::probes {
std::atomic<int> g_gyro_menu_mode{-1};  // -1: the toml's mode; 0 off, 1 on (the Gyro row)
}  // namespace gears::probes

namespace {
using gears::probes::g_gyro_menu_mode;

// gears-nx (2026-12-02, split-screen): every guest player's poll, each player's controller turning that player's view.
void AfterInputState(uint32_t user, void *state_ptr) {
  if (user >= 4) return;
  static const int32_t test_spin = REXCVAR_GET(gears_gyro_test_spin);
  // gears-nx (2026-11-23): the controller menu's Gyro row (gears_ue3_probe.cpp) overrides the toml's mode once set:
  // off, or on (the toml's mode, "aim" when the toml says "off").
  const int menu = g_gyro_menu_mode.load(std::memory_order_relaxed);
  const std::string &toml_mode = REXCVAR_GET(gears_gyro_aiming);
  static const std::string kOff = "off", kAim = "aim";
  const std::string &mode = menu < 0 ? toml_mode : menu == 0 ? kOff : toml_mode == "off" ? kAim : toml_mode;
  if (mode == "off" && (test_spin == 0 || user != 0)) return;
  uint8_t *const base = gears::probes::GuestBase();
  if (!base) return;

  float yaw_rev = 0.0f, pitch_rev = 0.0f;
  const bool turned = mode != "off" && ReadTurn(user, yaw_rev, pitch_rev);  // read every poll, so no turn piles up
  const auto *state = static_cast<const uint8_t *>(state_ptr);
  const bool aiming = state[6] != 0;  // X_INPUT_STATE: packet number (4), buttons (2), left trigger (ZL)
  const uint32_t pc = FindPlayerController(base, user);
  if (!pc) return;

  static float rests[4][2];  // each player's fractions of a unit left over (yaw, pitch)
  float &rest_yaw = rests[user][0], &rest_pitch = rests[user][1];
  float add_yaw = user == 0 ? float(test_spin) : 0.0f, add_pitch = 0.0f;
  if (turned && (mode == "always" || aiming)) {
    const float k = float(REXCVAR_GET(gears_gyro_sensitivity)) * 65536.0f;
    // A turn to the left (counter-clockwise from above, positive about up) turns the view left: yaw down.
    add_yaw += -yaw_rev * k * (REXCVAR_GET(gears_gyro_invert_x) ? -1.0f : 1.0f);
    add_pitch += pitch_rev * k * (REXCVAR_GET(gears_gyro_invert_y) ? -1.0f : 1.0f);
  }
  rest_yaw += add_yaw;
  rest_pitch += add_pitch;
  const int32_t dyaw = int32_t(rest_yaw), dpitch = int32_t(rest_pitch);
  rest_yaw -= float(dyaw);
  rest_pitch -= float(dpitch);
  if (dyaw != 0) S32(base, pc + kRotationYaw, L32(base, pc + kRotationYaw) + uint32_t(dyaw));
  if (dpitch != 0) S32(base, pc + kRotationPitch, (L32(base, pc + kRotationPitch) + uint32_t(dpitch)) & 0xFFFFu);
}

struct Install {
  Install() { rex::kernel::xam::g_after_input_state = &AfterInputState; }
} g_install;

}  // namespace

namespace renut::gpu {
extern std::atomic<bool> g_cinematic_now;  // render/surfaces.h: gears_cutscene_render_height
}

namespace gears::probes {

// gears-nx (2026-11-22, gears_cutscene_render_height): whether the game is in a cutscene, every frame (OnFrame). The
// local PlayerController's word at +0x2B8 (found with gears_probe_controllers in Trial by Fire, docs/gears-notes.md):
// 0 in play, 0x00020200 then 0x00030300 from the landing cutscene's first second to the frame Marcus can move (UE3's
// cinematic-mode flags: the player and HUD hidden; +0x1B0 bit 30 flips at the same frames).
// 2026-11-22 (the user: "the image goes blurry when I run"): the roadie run sets other bytes of the same word
// (0x00000001, 0x00010001, 0x03000001 in Martillo); only the cutscene sets its third byte (+0x2BA: 0x02, 0x03).
constexpr uint32_t kCinematicFlags = 0x2B8, kCinematicMask = 0x0000FF00u;
void UpdateCinematic() {
  uint8_t *const base = GuestBase();
  const uint32_t pc = base ? FindPlayerController(base) : 0;
  const bool cinematic = pc && Accessible(pc + kCinematicFlags, 4, false) &&
                         (L32(base, pc + kCinematicFlags) & kCinematicMask) != 0;
  renut::gpu::g_cinematic_now.store(cinematic, std::memory_order_relaxed);
}

}  // namespace gears::probes
