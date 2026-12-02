# Gyro aiming in Gears of War (gears-nx)

This document covers the whole process of adding **gyro aiming** to the port and a **"Gyro" option in the game's own
controller menu**: what was done, how each piece of the engine was found, what went wrong along the way, and why the
final solution is the way it is.

- Gyro aiming: `app/src/gears/gears_gyro.cpp` (2026-11-21).
- The menu's "Giroscopio" row: `app/src/gears/gears_ue3_probe.cpp` (2026-11-22/23, test builds U5 to U45).
- The PC release's UE3 package reader: `tools/ue3_package.py`.
- More detailed technical notes: `docs/gears-notes.md` (sections from 2026-11-21 to 2026-11-23).

---

## 1. Gyro aiming

### What it does

While aiming (ZL), the view turns with the stick and also with the controller's motion, as in the Switch 2 remake of
Ocarina of Time. The controller's turn goes straight onto the view's angles, with no dead zone or curve: turning the
controller 10 degrees turns the view 10 degrees (times the sensitivity).

### Settings (`gears.toml`, top-level)

| Setting | Values | What it does |
|---|---|---|
| `gears_gyro_aiming` | `"off"` (default), `"aim"`, `"always"` | Only while aiming, whenever the player controls the view, or never |
| `gears_gyro_sensitivity` | `1.0` | View degrees for each degree the controller turns |
| `gears_gyro_invert_x` / `gears_gyro_invert_y` | `false` | Reverses the horizontal or vertical turn |
| `gears_gyro_log` | `false` | Diagnostics: logs the sensor's reading every 2 s |
| `gears_gyro_test_spin` | `0` | Diagnostics: turns the view without the sensor, to test the write |

### How the player's view was found

The view is the local PlayerController's rotation, `{Pitch, Yaw, Roll}` at `+0xD8` (UE3's `Actor.Rotation`, which
`PlayerController::UpdateRotation` reads and adds the stick to every tick; 65536 = 360 degrees).

It was found with the `gears_probe_controllers` probe: among the controllers in WorldInfo's list (`+804`, linked by
`+428`), the player's is the only one with the vtable `0x820AC758` (the AI's have `0x8209BF78`). With the stick held
right, its `+0xDC` (Yaw) moved about 22,000 units a second, and `+0xD8` (Pitch) moved with the stick up and down.

### When it is written

Right after each `XamInputGetState` of each player (the SDK's `g_after_input_state` hook), on the game's own input
thread. That way the write never races the game's own update of the rotation.

In split-screen each player's controller turns that player's own view. UE3 puts each new controller at the head of
WorldInfo's list, so the local PlayerControllers come newest first: player N's is the Nth from the end. The controller
each player holds comes from the Switch input driver (`g_guest_player_slot`: the handheld or npad NoN of each guest
player, set when the input system assigns the devices).

### The sensor

- libnx's six-axis sensor of each player's controller: the console in handheld mode, the Pro Controller, the right
  Joy-Con of a pair, or a single Joy-Con. Player 1 with no controller assigned yet uses the handheld, else npad No1.
  When the controller changes, the old sensor is stopped and the new one started.
- The sensor's **accumulated angles** are read, and the difference since the last reading is used.
- **Horizontal turn:** about the real vertical, the gravity the accelerometer gives. So the console can be held
  upright or tilted. **Vertical turn:** about the controller's own left-right axis.
- The leftover fractions of a unit are kept for the next reading, so slow motion is not lost.

### Problems found

- **Joy-Cons reversed:** with a detached pair of Joy-Cons, the view turned left when turning right. The Joy-Cons'
  horizontal sign is the opposite of the console's (commit `d18b92ef`).
- **Crash on quitting the game:** on quitting, the world is freed while the input poll still runs, and the controller
  list led to an unmapped page. Since then every pointer is checked before it is read (commit `bdef2e28`).
- **Pro Controller reversed** (players of 1.0.0): the Pro Controller turned the view the other way too, so its
  horizontal sign is reversed like the Joy-Cons'. The menu's "Gyro: invert horizontal" row reverses it per player's
  taste.
- **Split-screen** (the user's check of 1.0.1): player 1's gyro turned player 2's view, and player 2's did nothing.
  Only player 1's poll read a sensor, and it wrote the first local PlayerController of the list, which is player 2's.
  Now every player reads their own controller and turns their own view.

---

## 2. The "Gyro" option in the controller menu

### The goal

A new row, "GIROSCOPIO", in "Configuración del mando Xbox 360", below "Gatillos" (Triggers). It has to behave like one
of the game's own rows: look, navigation, description, the glow when selected, saved in the profile, no crashes, from
the pause menu too, and no FPS drops. The change must apply **in real time**.

On by default with `gears_menu_gyro_row = true` (top-level in `gears.toml`). With `false` the row does not show.

### Prior research

- **Repositories reviewed:** COGBox (the TU5 addresses of the engine's tables and the `FEngineLoop::Tick` hook come
  from it), SomeoneIsWorking/gears1, GearsRecomp and pcrecomp.
- **The PC release (Gears Of War Redux):** `tools/ue3_package.py` was written, a reader for the PC's UE3 packages
  (version 497, licensee 13), to see how the menu's rows are built: each row is a `UIOptionButton` whose `DataSource`
  markup names a profile setting, with a `UILabel` on its left.
- **The 360's native table:** 1,155 native functions extracted from the image (`out/pc_ref/natives_tu5.txt`), which
  gave `StaticConstructObject`, `InsertChild` and `RebuildNavigationLinks`, among others.

### UE3's object system on the console

- **Tables:** the name table is at `0x82FED4F0` and the object table at `0x82FDD1C4`.
- **Each object's fields:** `+0x28` Outer (owner), `+0x2C` name, `+0x34` class, `+0x38` archetype.
- **The open menu is not the package's:** every time it opens, the game makes a Transient copy of
  `GOWMenus_FrontEnd.ControllerSettings`. So the row has to be added to each copy, every time the menu opens.

### How the row is built

1. **A setting of its own in the profile:** Id 7001, with the values "Desactivado" (off) and "Activado" (on), and its
   data provider. Without it, the row would show and change the vibration.
2. **The label:** a copy of `lblVibration` with the text "GIROSCOPIO", docked below `lblTriggers`, inside
   `buttonPanels`.
3. **The value:** a copy of `butVibration` whose `DataSource` names our setting, docked to the label.
4. **Navigation:** linked between "Gatillos" and "Invertir eje Y", and the scene's navigation links rebuilt.
5. **The shadow box:** its bottom edge is docked to our label, so that it covers the new row too.
6. **Description and glow:** the copy shares the template's event sequences that do them, so they never ran for it.
   They are done by hand: when the row gets the focus, the description is written ("Active o desactive el apuntado
   con el giroscopio del mando.") and the label's state that lights the glow is activated.

### Real time and saving

- Every frame, the text the row shows is read. When the user changes it, the gyro follows at once
  (`g_gyro_menu_mode`, read by `gears_gyro.cpp`) and the profile's value is updated.
- After a second with no change, it is saved to `gears.toml` (`gears_gyro_aiming`). The wait avoids writing to the SD
  card on every press.
- The line is written **before the first `[...]` table**. At first it was appended at the end of the file, where it
  fell inside `[input_p2]` and the game did not read it as the top-level setting (fixed in U45).

---

## 3. Problems and solutions, in order

### Building and looks (U5 to U30)

| Problem | Cause | Solution |
|---|---|---|
| The hook did not run | `direct_calls.py` turned the calls into direct ones, which skipped the hook | `py tools/direct_calls.py --redo` after adding each hook |
| `InsertChild` returned -1 | The copy came with an owner (`+0x118`, `+0x11C`) | Clear those fields before inserting |
| Misaligned, no interaction | The docks pointed to the package's template | Redirect them to the open menu's widgets |
| The option vanished after saving | The game replaces the profile object when saving | Add the setting again to the new profile |
| The description did not change | The copy shares the template's sequence | Write the description by hand when the row gets the focus |
| No glow when selected | The glow is the label's background, which a state turns on | Activate the label's state with the focus |
| The gyro kept turning itself on and off, with FPS drops | The toml was rewritten some 750 times | A single source of the value, saved after one stable second |

### The crashes (U31 to U39)

This was the hardest problem: intermittent crashes, sometimes on reopening the menu and sometimes a few seconds after
closing it. They all happened inside UE3's garbage collector (`sub_82443D48` / `sub_822BB3D0`), reading memory
already freed. The key was in `rex_crash.log` and in the guest registers of the dump.

1. **U33, copies of the template's subobjects:** no effect. The log showed 0 references redirected.
2. **U34, mixed menus:** on reopening, the previous copy of the menu stayed in memory until the collector ran, and the
   code took the row from one menu and the label from another. Since then every piece is paired by its scene
   (`OwnerScene`, `+0x11C`). This also explained part of the row's late appearance.
3. **U35, searching all memory for the row's address:** a mistake. It cleared level data and styles that matched by
   chance, and caused FPS drops. Dropped.
4. **U36, new event sequences:** no effect. There was nothing to replace where it looked.
5. **U37, clearing the package's references to the closed menu:** all of the closed menu's objects are gathered, and
   any pointer to them from `GOWMenus_FrontEnd`'s objects is cleared. An exact match, with no false positives. Not
   enough on its own.
6. **U38, the root cause:** when the menu closes, the engine **marks** all its objects and the collector purges them
   even while something references them. Our row and label did not get that mark, because the engine did not make
   them. The template's events (`EnteredStateEvent` and `LeftStateEvent`, field `+E8`) kept the row alive while its
   panel was purged, and on the next pass the collector went from the row to the freed panel. Solution: give the
   row, the label and their subobjects the new flags that closing sets on the same menu's original `butVibration`.
   With this the game lasted more than three minutes.
7. **U39, the order:** marked first, the engine purged the row before the references were cleared. Now, in the
   closing frame, the references are cleared first and the flags copied after. It has not crashed since U39 (145
   openings in a single log without a crash).

### Showing at once (U40 to U43)

The row showed a few frames after the rest of the menu, and it looked like an add-on.

- **Cause:** the code did not notice the opening and looked for it every 6 frames, scanning the whole object table.
  The delay varied between 1 and 7 frames, depending on the moment.
- **U40 to U42, a `StaticConstructObject` hook comparing with the template:** it never fired. The game opens the menu
  by **duplicating** the template, and each object is built from its class's generic archetype, not from the template.
- **U41, regression:** turning off the detailed log also dropped the two insertions, which were written inside the
  log lines themselves. Fixed in U42.
- **U43, detection by name:** the copy keeps the names, so a newly built Transient `butVibration` means the menu is
  opening. The row is built at the end of that frame and shows with the menu from the start (in the user's videos,
  39 openings of 40).

### Making it permanent (U44 and U45)

- The test option `gears_menu_gyro_row_test` became `gears_menu_gyro_row`, on by default.
- The description hook, which never ended up building a row, was removed.
- The log lines for each opening and closing moved to a detail level that is off (`kRowDetail`). Errors are still
  always logged.
- The toml line is written in its place, before the first table.

---

## 4. Lessons

- **Always read the crash logs:** `logs/rex/rex_crash.log` and the guest registers in the game's log gave the clue at
  every step. Symbolize with the same build's `.elf`: `aarch64-none-elf-addr2line -f -C -e U3x.elf <offset>`.
- **Measure before assuming:** the delay was measured frame by frame in the user's videos with `ffmpeg`, which showed
  that the hook was not firing.
- **Do not search all memory for numbers:** compare only against exact lists of live objects.
- **Nothing with side effects inside a log line:** if the log is turned off, the work goes with it.
- **Copies of UE3 objects:** what the engine makes gets its flags and its life cycle. What we make has to be fitted in
  by hand: owner, scene, purge flags and references from the package.
- **Check that a build finished without errors before uploading the NRO.**

## 5. Reference builds

- `out/nro_buenas/20261123_fila_giroscopio_U39_sin_cuelgues`: the first without crashes.
- `out/nro_buenas/20261123_fila_giroscopio_U43_al_momento`: the row shows with the menu.
- `out/switch_runs/menu_giro/U5` to `U45`: every test build (with its `.elf` from U31 on).
