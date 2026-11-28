# gears-nx notes (Gears of War, Xbox 360, title 4D5307D5)

The port's own findings and decisions, newest at the end of each section. The base is renut_nx_ultimate_base at
efe4cfb99b1a79b3f6e8903e36f4cddbc2747c54 (a copy of its files, no history: commit cea6316a). Started 2026-11-19.

## The game

| | |
|---|---|
| Disc | Gears of War (World) (En,Fr,De,Es,It,Zh,Ko), XGD2, `default.xex` 0.0.0.1, media 76E9DF5B, disc 1 of 1 |
| Title update | TU 5: package `TU_16L61UL_0000004000000.0000000000181` (LIVE, content type 000B0000, "Gears of War Title Update #5"), its `default.xexp` patches 0.0.0.1 -> 0.0.5.1; SHA-1 db2ef2fb5f53304be94dc679cca5498433a8e61c |
| XDK | 2.0.3529, every static library of the disc's `default.xex` (XGRAPHC, XAPILIB, D3DX9, XBOXKRNL, XNET, XMEDIA, XONLINE, XMP, LIBCMT, XHV, D3D9LTCG, XAUDLTCG, X3DAUDL) - the same as Viva Pinata (renut-nx's docs/xdk-versions.md). The TU5's XDK is to be read from the patched image |
| Image | base 0x82000000, entry 0x82612BF0 (disc), 13,500,416 bytes (disc), AES + LZX |
| Engine | Unreal Engine 3 (2006): WarGame/CookedXenon/*.xxx packages, Movies/*.bik |

Extracted outside the repository (never committed): the disc with `tools/extract_iso.py` into `D:\gears-nx\game`
(6.3 GB), the TU5 with `tools/stfs_extract.py` into `D:\gears-nx\update` (default.xexp, DLC_Annex*.xxx,
WarAnnexMenus.xxx, WarfareGameAnnex.xxx, the .ini and localised text files). `default.xexp` is copied next to
`default.xex` in the game folder: the runtime's loader applies a sibling `<xex>p` (sdk/src/system/user_module.cpp), and the
code generator loads the image through the same loader (sdk/src/codegen/codegen_context.cpp), so the generated code is
TU5's. `app/assets` is a junction to `D:\gears-nx\game`.

## References (read-only)

- **COGBox** (github Shagg88/COGBox, MIT, read 2026-11-19): a PC port of all four Gears games on ReXGlue 0.10 with its own
  D3D12 / Vulkan renderer. Gears1-Native recompiles the same TU5 image. Taken from it so far: the 4,439 function starts
  of `config/renut_funcs.toml` (credited there). Noted for later (its game_patches.cpp / gow1_manifest.toml, TU5
  addresses): Xenia Canary's "Black Shading Fix" (predicated tiling off: GUseTilingCode = FALSE, GTilingMode = 4; the
  disc build's 0x82BB6BBB / 0x82BB6B53, the TU5 image's data block 0x3E0BE0 higher), on by default there because it
  fixes most dynamic-lighting artifacts; a boot race (sub_8243F3B8 locks (this->+8)+4 while this->+8 is still 0, a
  wait after the load at 0x8243F3D8); Gears 2's GPU wait fixes (mid-asm hooks at 0x82241A98 and 0x825BA71C); the
  present interval chosen at 0x82250DEC; motion blur (sub_82548E18) and the gaussian blur (sub_82998DE8) as options.
- **rr6-nx** (github ChanseyIsTheBest/rr6-nx): Ridge Racer 6 at XDK 2.0.2135 on this base (older than ours).
- **deadpool-nx** (github BanhMi93P/deadpool-nx): Deadpool, Unreal Engine 3, on this base; its shaders come from the
  `.xxx` packages (13,307) with a prebuilt DKSH cache; its UE3 renderer pieces come from app/src/me (Mass Effect).
- vivapinata-nx (the same XDK as Gears) is not public and not available here.

## Build on this PC

- `tools/pc_env.bat`: VS 2022 Community (MSVC 14.43, its CMake 3.30 and Ninja), LLVM 22.1.8 in `C:\Program Files\LLVM`,
  Python 3.10 (xxhash 4.0.2, Pillow 10.2). `tools/cfg_host.bat` / `build_host.bat` build this repository's SDK in
  `out/host`; the generator lands in `sdk/out/win-amd64/rexglue.exe`.
- The base did not build from a clean copy: FFmpeg's `config.h`, `libavutil/avconfig.h` and `libavutil/ffversion.h`
  are made by FFmpeg's configure and dropped by its .gitignore. Added (force-added to git): the selector as
  rexglue-sdk's with deadpool-nx's Switch case, little-endian avconfig, rexglue-sdk's version string.

## Codegen options

The base's keys that need no per-game audit are on (app/renut_config.toml). The register "diet" keys
(non_volatile_as_local, elide_lr_stores, non_argument_as_local) and setjmp / longjmp wait for this game's own audit.

## Code generation

- First codegen (2026-11-19, 27 s, 439 files; the patched TU5 image in out/renut_image.bin, 17,760,256 bytes): 20
  "Unresolved conditional branch" at 0x824BE4xx and 0x82C3DExx. Cause: 50 of COGBox's "lisaddi" function starts are
  switch jump tables (right after a bctr whose lis r12 / addi r12 builds exactly that address; their first words are
  nearby code addresses). Declared as functions they split the real function and orphaned its cases. Removed (listed in
  config/renut_funcs.toml's header); the second codegen has no unresolved branch. 4,389 entries left.
- sub_825EDB10 (0x825EDB10-0x82643A60, 88,019 instructions, a ~50 KB stack frame) is one real function: a single
  prologue, no blr before its end, four calls; it fills its frame byte by byte (`stbx r31,r1,r12` at consecutive
  offsets), an unrolled table initialisation. The generator's "exceeds max_file_size_bytes" note only means it gets a
  5 MB file of its own.

## Renut's renderer at Gears' addresses (in progress)

The base's D3D hooks are at Katamari's addresses (XDK 2.0.5632): 363 hook sites, 9 of which are the exact start of a
Gears function (8 `BANJO_RENUT_HOOK` in state.cpp / resource.cpp, widescreen.cpp's `BANJO_RENUT_HOOK_RAW(sub_82A27180)`).
Every one of them is off while `GEARS_RENUT_HOOKS` is 0 (they compile, nothing is registered); the PC build starts
with Renut off (`tools/build_pc.bat`, RENUT=OFF: the SDK's emulated GPU) for the first boot. `REX_HOOK` defines the
generated function's symbol itself, so a hook at another game's address silently replaces whatever Gears function sits
there: none of the base's `REX_HOOK` sites outside the Renut tables is a Gears function start.

Found so far (TU5 image), by the katamari-nx method (call chains and constants read in the image, tools/ppc_dis.py):
- `D3DDevice_Swap` = sub_82250E80: the only caller of `VdSwap` (COGBox picks the present interval just before it, at
  0x82250DEC).
- `setjmp` = 0x82D2DDA0 (the hook word check `lis r4,0x8300; lwz r0,-15360(r4); bnectr`, then `stfd f14,0(r3)` ...),
  `longjmp` = 0x82D2DC80 (`mr r7,r3` ... `lfd f14,0(r7)`): the only two such sequences in the image. For
  setjmp_address / longjmp_address with the diet keys.
- The render / sampler state tables ({getter, setter, default} records, 12 bytes; 101 and 20 at XDK 7978): to be found
  by their structure (tools/renut_state_tables.py needs a reference game's image, which is not here).
- The state tables, found by structure (no reference image needed): render 0x82F9C850, 97 records (index = D3DRS value
  / 4: 0-9 one shared placeholder getter / setter, 10-96 the states; the words after record 96 are other data), sampler
  0x82F9CD10, 20 records. Every default matches the base's state name at the same index (ZEnable 1, ZFunc 3, CullMode 6,
  BlendFactor 0xFFFFFFFF, AlphaFunc 7, PointSize 1.0, PointSizeMax 64.0, ColorWriteEnable0-3 0xF, PrimitiveResetIndex
  0xFFFF, AlphaToMaskOffsets 0x87, GuardBand 2.0, DiscardBand 1.0, HiZEnable 2; sampler MipFilter 2, MaxAnisotropy 1,
  MinMipLevel 13, PointBorderEnable 1), so Set/GetRenderStateHook<i> and Set/GetSamplerStateHook<i> take record i.
  Katamari's render states 97-100 (HiZWriteEnable, LastPixel, LineWidth, Buffer2Frames) are not in XDK 2.0.3529; the
  getters of 70-75 (Wrap10-15) are one shared placeholder and stay unhooked. tools/renut_hook_remap_gears.py places the
  208 table hooks and the hand map's (tools/renut_hook_map_gears.txt); every other hook is BANJO_RENUT_UNHOOKED_*.
- The kernel's Vd* imports anchor the presentation path: Swap sub_82250E80 (VdSwap), Present sub_82251580 (calls
  sub_82250CF8, sub_82247B48, sub_82233FA0, then Swap: Katamari's Sync / Resolve / KickOff / Swap order),
  SetRingBufferParameters sub_822344E0 (VdInitializeRingBuffer), XenonGpu_Initialize sub_8224CE60 (VdInitializeEngines,
  VdIsHSIOTrainingSucceeded), CDevice_Uninitialize sub_8224D0D0 (VdShutdownEngines, VdSetGraphicsInterruptCallback).
- **D3D9LTCG inlines D3D into the game.** sub_824BC3B0 (called by sub_8222B580) allocates the device itself (`li
  r3,0x5080; lis r4,0x2480`: a 0x5080-byte device, Katamari's is 0x5700, N&B's 0x5E00), calls XGetVideoMode and
  XenonGpu_Initialize directly, and builds game data first (`addi r3,r1,240; bl ...`) without using CreateDevice's
  arguments: it is UE3's RHI initialisation with Direct3D_CreateDevice and the device init inlined. Gears may have no
  out-of-line Direct3D_CreateDevice for Renut's hook: device creation needs its own solution (open).
- Resolve sub_82247B48 is the whole D3DDevice_Resolve (r3 device, r4 flags, r5 pSourceRect, r6 pDestTexture, r7
  pDestPoint, r8 DestLevel, r9 / r10, f1 ClearZ), not XDK 9407's wrapper / internal split.
- **The device layout (d3d.h) has to move too.** Gears' device is 0x5080 bytes. First fields read in the image: the
  render targets at +0x2F88 (Resolve, `addi r11,r11,3042; rlwinm; lwzx`: +12168 + 4i) and the depth-stencil surface at
  +0x2F98 (Resolve with flags & 7 == 4, and the ZEnable setter sub_8223B590's `lwz r11,12184(r3)`): Katamari's 0x3090 /
  0x30A0 less 0x108, the same 16 bytes apart. Every kDeviceOffset* of d3d.h / d3d_native.h is to be read from Gears'
  own setters before Renut is switched on (not assumed from the shift).
- The base's tree has no DXC binaries for XenosRecomp (reblue-XenosRecomp's .gitignore drops `x64/`): `dxc.exe`,
  `dxcompiler.dll` (bin/x64) and `dxcompiler.lib` (lib/x64) of 2025-03-12, the same `dxcapi.h` as the tree's, copied
  from this PC's Deko3D-NFSMW (D:\360switch, read-only) into app/thirdparty/reblue-XenosRecomp/thirdparty/dxc-bin; not
  committed (ignored). plume_d3d12.cpp's D3D12_HEAP_TYPE_GPU_UPLOAD (Windows SDK 10.0.26100) is written as its value 5:
  this PC's SDK is 10.0.22621.
  `dxil.dll` (the DXIL validator / signer XenosRecomp's post-build step copies) is not in those folders: taken from this
  PC's Windows SDK 10.0.22621 (2024-02-21), older than the DXC above. It only signs the D3D12 back end's DXIL; the
  Vulkan / deko3d path (SPIR-V, GLSL) does not use it. A D3D12 shader validation failure would point here first.

## First boot on the PC (2026-11-19)

- `tools/run_pc.ps1 -Visible -Extra "--banjo_renderer=emulated --gpu_plugin=xenos"` (the SDK's emulated GPU; without
  `--gpu_plugin=xenos` the Vd* calls are ignored and nothing is drawn): **the title screen at 45 s** ("PRESS START",
  picture correct), the attract mode's in-engine fly-through at 135 s, 150 s with no error, no unregistered function.
  The XEX patch applies (0.0.0.1 -> 0.0.5.1); audio and XMA run from the start.
- The title update's folder was never mounted (the game asked for `UPDATE:\` and got "device not found"): the base
  compiled and called no title_update.cpp (Katamari has no update). It is built again (app/CMakeLists.txt) and called
  from RenutApp::OnConfigurePaths, with Gears' marker (`Xe-WarGame.ini`, not N&B's db_index.txt); the game now opens
  `UPDATE:\WarGame.ini` and `Xe-WarGame.ini`.

## Into the game on the PC (2026-11-19)

The route (`--input_script`, seconds from the first input poll, emulated GPU): title 20 s, `50:START` main menu,
`60:A` Campaign, `68:A` Single Player, `76:A` New Campaign, `84:A` the default difficulty, loading at 90 s, the cell's
intro cutscene 100-150 s, Marcus in control at the cell door from 160 s (out/pc_runs/menu1). No error on the way.

## CG-13's census (2026-11-19, out/pc_runs/cg13_2)

- Under the emulated GPU the census never printed: banjo::CodegenChecksReport is called only by Renut's 10 s line and
  the Mass Effect renderer. RenutApp::OnPostSetup now starts a 10 s reporter thread when banjo_diag_runtime_census is
  on and Renut is not active (stopped at OnShutdown). tools/census_sites.py also looks for this PC's
  llvm-symbolizer; tools/cg13_census.ps1 falls back to `py -3` when there is no `python` on PATH.
- 420 s, the route above with the sticks moving from 165 s: **41 of 41 windows met denormals**, at most 2,343 of
  ~105,700 FPU-mode regions a second, 0 any-mode cold paths. The code self-checks: 0 differences.
- The sites (tools/census_sites.py --denormal): 70 % sub_82400A28 and 13 % sub_823D36E0, the region before a 4x4
  matrix multiply (vmrghw / vmrglw transposes, vmsum4fp128): its scalar part is sub_821A6460 (and its neighbour
  sub_821A6028), a quaternion + translation -> matrix (loads x y z w, fmuls products, 1 - (yy + zz) ...). A near-zero
  component's products underflow: 0 instead of ~1e-39 in a matrix element, no division, normalisation or zero test, and
  the result goes straight into VMX code, which flushes on the Xenon too. 8 % sub_829CBFB8, audio under a spin lock at
  raised IRQL: `(target - current) * rate` ramps decaying to zero: inaudible. The rest are the same instruction
  families in small counts (not each read by hand) and FormsSelfCheck's deliberate start-up cases.
- Verdict: **BLUR_FPCR_ONE_MODE stays ON for the Switch** (the base's default). Run it again after a large codegen change.

## The calling convention and the jump tables (2026-11-19)

- tools/cc_entry_census.py: "none" (no pointer-reached function reads v0 or v32-v63 on entry).
- tools/cc_exit_census.py: 194 indirect call sites with an EXIT_DEAD register "read" after the call, every one
  value-independent: v7 / v8 / v9 / v10 / v12 / v13 / v0 are first touched by vmrghw / vmrglw, which write their
  destination (the tool's register table counts the destination as read too: a conservative false positive); r0 by
  `twi 31,r0,22`, an unconditional trap. **The machine copies' exit liveness stays on** (no SASRT_REG_LIVENESS_EXIT_ABI=0).
- The census's one real read (r6 at 0x82A286C8, sub_82A284F0) was a **wrong switch**: the generator gave the halfword
  table's bctr at 0x82A289EC the first switch's 17 cases (the same index register r9), so its cases jumped into the loop
  body. tools/switch_check.py (--image out/renut_image.bin --gen app/generated --code 82180000:82ED9FB8) found 13 more
  tables with wrong targets; 15 COGBox entries were case targets of those switches (7 "job 676 codegen", 8 "lisaddi"),
  cutting their cases off: removed from config/renut_funcs.toml (4,374 left). overrides.toml carries the 13 tables, the
  sub_82A284F0 one by hand (15 cases, bound `cmplwi cr6,r9,14` at 0x82A28960) and four "no bound in the code" tables
  written out from the image. After the codegen: 0 wrong targets, 0 missed, 0 truncated; the r6 read is gone.

## The device layout, measured (2026-11-19, tools/gears_device_offsets.py)

Renut does not adapt a game's device: Direct3D_CreateDevice_hook makes its own (a "no hardware" device in guest memory)
and writes dozens of fields at Katamari's offsets; d3d_native_state.cpp's InitializeStateTables fills the device's
dispatch tables (SetRenderStateCall / GetRenderStateCall: the game's inlined SetRenderState calls through them) from
the state table at a fixed address (kRenderStateTable 0x82AD8E48, 101 states: Gears' is 0x82F9C850 with 97). Gears
inlines Direct3D_CreateDevice into UE3's sub_824BC3B0, so Renut has to adopt the game's device instead (open).

The tool pairs each render state's Renut setter (its SetB/H/W/F stores, Katamari's offsets) with Gears' setter of the
same index (its stores relative to r3). All 87 states line up; three zones so far:

| Katamari | What | Gears | Evidence |
|---|---|---|---|
| 0x0480 (TextureFetch[26], 24 B) | fetch constants | -0x80 (0x0400) | AddressU sub_8223CEA0 `mulli r11,r4,24; add r11,r11,r3; lwz r9,1024(r11); rlwimi r9,r5,10,19,21` |
| 0x2880-0x2A5F | the GPU register packets (DepthControl 0x2934, BlendControl0-3, ColorControl, HiControl, ClipControl, ModeControl, ColorMask 0x28DC, stencil bytes 0x28FD-0x2903, points 0x2964-0x296A, tessellation 0x2978-0x2980, 0x29C0-0x29D0, 0x2A00, 0x2A50-0x2A5C) | -0x80 | 53 exact pairs (DepthControl -> 0x28B4, ModeControl -> 0x28C8, ...) |
| 0x2E44-0x2F00, RenderTargets 0x3090, DepthStencil 0x30A0 | the API state copies (ZEnable / StencilEnable / PointSize / ColorWriteEnable / HighPrecisionBlend words) | -0x108 | 0x2E5C -> 0x2D54, 0x2E6C -> 0x2D64, 0x2EF4 -> 0x2DEC; Resolve's 0x2F88 / 0x2F98 |
| 0x3504 | PresentInterval | -0x160 | setter 94 sub_8223C740 |

**The pending masks' bit layout is different too** (not only shifted): Katamari's m_Pending[5] at +0x00 has the
register packets in word 2 (+0x10) and the fetch constants in word 3 (+0x18, FetchBit); Gears' samplers dirty +0x10
(bit 63 >> (20 + sampler)), its ZEnable `ori 0x800` into +0x10 (as Katamari's word 2), its StencilRef +0x18 (Katamari:
word 2, 0x10000000). The game's inlined D3D writes these masks in Gears' layout, so every Dirty(word, bits) of Renut
and every reader of the masks needs Gears' mapping, bit by bit. To do next: the zone edges (fences, Flags 0x2ABC,
the ring at 0x30, the dispatch tables at 0x40 / 0x1D4 / 0x224 / 0x3B8, the command buffer, the auto surfaces), then
the pending bits, then the adoption of the game's device.

### Device fields confirmed one by one (2026-11-19)

| Field (Katamari) | Gears | Evidence |
|---|---|---|
| m_Pending[5] 0x00-0x27 | 0x00-0x27 | setters dirty 0x10 / 0x18 / 0x20 (bit layout differs, above) |
| m_Predicated_PendingMask2 0x28 | **absent** | everything from the ring to the dispatch tables is 8 lower |
| m_pRing 0x30 / m_pRingLimit 0x34 / m_pRingGuarantee 0x38 | 0x28 / 0x2C / 0x30 | 62 sites compare +0x28 with +0x30 then kick off (sub_82234398: `lwz r11,48; lwz r3,40; cmplw; ble; bl sub_82233FA0`, then a PM4 `stwu` into the ring) |
| m_ReferenceCount 0x3C | 0x34 (inferred) | between the ring and the tables |
| SetRenderStateCall[101] 0x40 | 0x38 [97] | D3D_InitializeApiState **sub_8224C700** (its own function: hookable): stores record i's setter at (i + 14) * 4, calls through 56(r9) |
| SetSamplerStateCall[20] 0x1D4 | 0x1BC | (j + 111) * 4, calls through 444(r9) |
| GetRenderStateCall[101] 0x224 | 0x20C [97] | (i + 131) * 4 |
| GetSamplerStateCall[20] 0x3B8 | 0x390 | (j + 228) * 4 |
| m_Constants 0x480 (TextureFetch) | 0x400 | the same function's `addi r27,r31,1024`; AddressU |
| the register packets 0x2880-0x2A5F | -0x80 | 53 state setters |
| FenceCompletion 0x2A90 (pointer), FenceTag 0x2A9C | 0x2A10, 0x2A1C (-0x80) | sub_822340A0: `lwz r10,0x2A10; lwz r11,0x2A1C; ...; lwz r10,0(r10)`, the fence distances compared (IsFencePending / BlockOnFence logic); 33 and 30 reads in D3D |
| TilePredication 0x2AB4, RunPredication 0x2AB8 | 0x2A30, 0x2A34 (-0x84) | 4 stores each, nothing read between 0x2A18 and 0x2A2F but 0x2A20-0x2A2C |
| Flags 0x2ABC-0x2ABF | 0x2A38-0x2A3B (-0x84) | sub_82233FA0 tests 0x2A38 & 0x80 (no GPU) and 0x2A39; 40-50 byte accesses each |
| API state copies 0x2E44-0x2F00, RenderTargets 0x3090, DepthStencil 0x30A0 | -0x108 | state setters, Resolve |
| PresentInterval 0x3504 | 0x33A4 (-0x160) | setter 94; InitializeApiState reads 13220 |
| CommandBuffer 0x34B4 (the one being recorded) | 0x3290 (-0x224) | sub_82233FA0 `lwz r11,12944; cmplwi; bne` skips the kick-off while recording |
| the API state zone 0x2E44-0x3374 (IndexBuffer 0x308C, RenderTargets[4] 0x3090, DepthStencil 0x30A0, StreamSources[16] 0x30A4, StreamStrides 0x30E8, Textures[26] 0x30F8, Viewport 0x3160, ScissorRect 0x317C, PixelShader 0x318C, VertexShader 0x3190, Predication 0x319C, RunPredicationState 0x31A0, PredicationSet 0x31A4, TilingSurfaces 0x31B0, TileRects 0x31C8, TileOrigins 0x32B8, TilingExtent 0x3374) | -0x108 (0x2F84, 0x2F88, 0x2F98, 0x2F9C, 0x2FE0, 0x2FF0, 0x3058, 0x3074, 0x3084, 0x3088, 0x3094, 0x3098, 0x309C, 0x30A8, 0x30C0, 0x31B0, 0x326C) | load / store / addi counts in the D3D library (0x82230000-0x82252000): the RT words read 18/17/17/17 times, DS 25, the strides as bytes with an addi base, the viewport's four words, the tiling surfaces' five words 13 times each; D3D_InitializeApiState reads 12168-12184 and 12452-12468 and stores the predication words. StreamSources and Textures are indexed (no direct displacement) and sit in the gaps the sequence leaves |

Past 0x3374 the shift changes (CommandBuffer -0x224, PresentInterval -0x160); VerticesRingEnd 0x3474, the auto surfaces
0x39D0-0x39D8, PresentFenceTag 0x3A44, SwapCount 0x4098, SideBuffer 0x4140, SwapFenceTag 0x2AB0, CreationThreadId
0x2A88, IsTitleProcess 0x2A8C and BehaviorFlags 0x56F8 are to be found by their functions (Gears' InitializeApiState
reads nothing past 0x33A4: no BehaviorFlags there, unlike Katamari's).

## Renut on Gears' device (2026-11-19)

- **The design.** The live guest device (the one the game's inlined D3D writes) has Gears' layout; Renut's sources keep
  Katamari's offsets. native::Device's accessors (W / SetW / H / B / Q / ...) pass every offset through
  gears::DeviceOffset (app/src/renut_engine/gpu/d3d/gears_device_layout.h, built from tools/gears_device_map.txt, with
  static_asserts on the confirmed fields and a compile-time check that its range table agrees with it). Renut's
  snapshots of the device (captures, deltas, the command buffers' images, the replays) keep Katamari's layout: the
  copies from the live device translate (gears::CopyDeviceRange, GearsView, GearsViewRange), so every reader of a
  snapshot, the chunk marks (Touch stays in Katamari's offsets) and the record-time field tables are unchanged.
- **Fields Gears does not have or not placed yet** (0x28, 0x2E28, 0x3178, 0x337C, PresentFenceTag 0x3A44, SwapCount
  0x4098, the gamma ramp 0x3A84 / 0x412C / 0x56E4 / 0x56E8, 0x56F8): DeviceOffset gives kUnmapped; the accessors read 0
  and write nothing (gears::g_unmapped_hits counts them, the last offset kept), StoreGamma and Swap's gamma note return
  early. Never a write at Katamari's offset into another Gears field.
- **Raw accesses moved by hand**: queued.cpp's three captures (GearsView), its vertex shader read and the resolve /
  clear readers (GearsViewRange); command_buffers.cpp's op recording (GearsView), SetOpCall, the shadow-sort facts,
  the run's device copy, TilesOnce; device.cpp's fences, flags, InKickOff, the reference count and the ring (now through
  the accessors: off::RefCount added), the fetch-constant clear, Swap's counters; draw.cpp's tiling clear colour and the
  blocks handed to Resolve / Swap; state.cpp's fetch constant clear. InitializeStateTables uses Gears' state tables and
  stops at 97 states (97-100 would land in SetSamplerStateCall).
- **Cost to remove later**: GearsView copies 0x31A0 bytes per capture / recorded op (a few microseconds on the A57);
  to be narrowed to the zones each reader needs once Renut draws.
- Regression (out/pc_runs/verif2): the emulated GPU route reaches the cell at 180 s, 0 errors.

## The hook map grows (2026-11-19)

- tools/gears_d3d_stores.py lists the device fields each D3D function stores / loads (the device map makes setters
  recognisable): SetIndices 0x8223D5F8, SetPixelShader 0x82234E28, SetVertexShader 0x822351B8, SetDepthStencilSurface
  0x8223D9B8, SetRenderTarget 0x8223D688, InitializeApiState 0x8224C700, SetScissorRect 0x8223D150, SetViewport
  0x8223D218, SetTexture 0x82232E78, SetStreamSource 0x8223D440, Clear 0x8223F268 (its own DRAW_INDX_2 rect draws:
  sub_8223E238 <- E530 <- E780 <- EBE0 <- Clear), DrawVerticesUP 0x8223FAD0, BeginVertices 0x8223F618,
  SetVertexDeclaration 0x82235418, SetShaderGPRAllocation 0x82235518.
- **The draws**: no static pattern found them at first (no lis / ori pair within 60 bytes, no inlined copies in the
  engine, no headers in data, no VGT register writes). The emulated GPU's packet trace (gears_trace_draw_packets, a
  cvar of sdk/src/graphics/command_processor.cpp: each distinct header / initiator once) showed only 8 forms up to the
  cell; the indexed 3D draws are C0032201 from an index buffer. `ori 0x2201` alone then found them: DrawIndexedVertices
  0x82240470 (reads IndexBuffer), DrawVertices 0x82240068, DrawIndexedVerticesUP 0x8223FB18. The main ring runs D3D's
  ring segments as INDIRECT_BUFFER packets (C0013F00). The engine calls D3D through few sites (its RHI around
  0x82565xxx): SetVertexShaderConstantF 0x82234970 (52 sites; `(start + 112) * 16` = 0x700) and its pixel twin
  0x82234A80 (35) are not Renut hooks (it reads the constants through m_Pending words 0 / 1).
- D3DQuery_GetData candidate: sub_82242CC0 (compares a query block's words with -275); not mapped yet.
- The ring: KickOffSegment 0x82233D40, KickOff 0x82233FA0, AllocateInlineData 0x822334D0 (mapped). Candidates not mapped
  yet (to check before: a wrong ring hook hangs): sub_82233670 (BeginRingBig / BeginRingManual: CommandBuffer, the
  allocator, m_pRing = W(0x3B30)), sub_822332C8 (RingBufferDeviceAllocate?), sub_82233C60 (the fence insert: FenceTag += 2,
  completion words behind the 0x4DF4 / Flags1 & 2 gate), sub_82234088 / sub_822340A0 (fence waits: BlockOnFence /
  IsFencePending), sub_82242CC0 (D3DQuery_GetData).
- Not needed in Gears: the D3D resource creation functions. Only Swap's path allocates physical memory through D3D
  (sub_8224F430, MmAllocatePhysicalMemoryEx): UE3 builds its texture / buffer headers itself, which Renut's record-time
  resource objects handle.

## Where Renut on Gears stands (2026-11-19, end of the day)

Done: the device layout (tools/gears_device_map.txt, gears_device_layout.h, the accessors and snapshot copies
translating), 208 table hooks + 28 hand-mapped hooks (presentation, ring, state, resources, all the draws), the regression
of the emulated GPU route. Open, in order:
1. The rest of the hand map that rendering needs: the fence waits and ring segments above, the vertex shader / pixel
   shader creation or XGRegister* path UE3 uses, Lock / Unlock if UE3 calls them, BlockUntilIdle, the gamma ramp field.
2. Adopting the game's device (Direct3D_CreateDevice is inlined into UE3's sub_824BC3B0): what Renut's
   Direct3D_CreateDevice_hook does after its allocation (records::Init, the ring sink / data, the no-hardware and
   immediate-fence flags, the fence completion word, RewindRing, XenonGpuInitialize, the title device's presentation
   parameters) applied to the game's device at the first hooked call that sees it (XenonGpu_Initialize 0x8224CE60 is
   hooked and gets the device).
3. Then GEARS_RENUT_HOOKS on (HOOKS=1) and banjo_renderer = renut on the PC (Vulkan back end), compared with the
   emulated GPU's picture; the shaders from the .xxx packages (deadpool-nx's way) for the shader cache.

## Shaders, queries, the device's adoption (2026-11-19, later)

- **Shaders** (the objects' allocation through XMemAlloc sub_829F4480: 0x24800000 for the object, 0xB5800000 for the
  physical part; the D3D functions doing both): CreateVertexShader 0x822350E8 (40 + 832 bytes, two 416-byte bind slots,
  the container's virtual part at +872, then XGRegisterVertexShader), CreatePixelShader 0x82234D30 (the virtual part at
  +40, the physical pointer at +24), CreateVertexDeclaration 0x82235438 (elements at +52, count +48, highest stream +28),
  XGRegisterVertexShader 0x82234FF0 (Renut's handler instruction for instruction: 0x368 header, physical +0x20, slots
  from the container's 0x20 bit, fetch tables at +0x380). D3DVertexShader_Bind 0x82247390 is the first release's form
  (pShader, Flags, pDecl, pStreamStrides, r7 the pixel shader it links): D3DVertexShader_Bind_flags_hook.
- **UE3 makes most shaders in place**: FXeVertexShader's setup sub_825BA760 allocates from the engine's allocators and
  calls XGRegisterVertexShader (hooked); FXePixelShader's sub_825BA8C8 inlines XGRegisterPixelShader (no D3D call at
  all). shader.cpp GearsUe3PixelShaderSetup_hook runs the game's setup and registers the object (this + 8, physical
  this + 12) as XGRegisterPixelShader_hook does. The `lis 0x102A; ori 0x1100` sites outside D3D (sub_829F90A0,
  sub_82A76A18, sub_82BA1BB0, sub_82239C20 ...) are the shader assembler / disassembler libraries, not creation.
- **Occlusion queries**: D3DQuery_Issue 0x82242AC0, GetData 0x82242CC0 (UE3's result sub_825BA700, D3DGETDATA_FLUSH).
  XDK 2.0.3529's query object is a word earlier than Blur's: state at +16 (END 1, BEGIN 2), fence +20, blocks from +24,
  count +144; AnswerOcclusionQuery reads that layout, RENUT_D3DQUERY_GETDATA_HOOK(sub_82242CC0) is registered.
- **The device**: 0x8224CE60 is not XenonGpu_Initialize but D3D's whole device initialisation, BOOL (CDevice*,
  D3DPRESENT_PARAMETERS*), the one call UE3's inlined Direct3D_CreateDevice (sub_824BC3B0) makes after zeroing the
  block. Its order: refcount +0x34, the global qword (0x82FA7200) at +0x2A00, the thread +0x2A08, the side buffer (0x12C0
  at 0xB5800000) +0x3B30, critical sections +0x34D4 / +0x34F0, VdGlobalDevice (import slot 0x8200089C),
  ExGetXConfigSetting into +0x3B24, SetRingBufferParameters(pp + 72), the interrupt thread sub_8224E278, -1 at +0x4E10 /
  +0x4E14, XenonGpu_Initialize 0x8224D330, InitializePresentationParameters 0x8224C968, InitializeApiState 0x8224C700,
  KickOff, the performance frequency at +0x4E30, six -1 words at +0x4E90. BehaviorFlags is +0x4FC0 (UE3 stores
  0x04000001 before the call; XenonGpu_Initialize reads it). device.cpp GearsDeviceInitialize_hook does Renut's
  Direct3D_CreateDevice_hook work on that block (Katamari's offsets through the accessors, the fields placed otherwise
  raw at Gears' offsets) and returns TRUE.
- **Layout fix**: XenonGpu_Initialize's `std 0x00000000FFFFFFFF` at 0x2D18 is Katamari's creation word 0x2E28, and
  SetStreamSource compares strides with `lbz 0x2D20`: Katamari 0x2E28-0x2E40 -> -0x110 (StreamDeclStrides at 0x2D20,
  not 0x2D18).
- **Fence waits**: BlockOnFence 0x82234088 (device, fence, type; InKickOff 0x3290, KickOff, a CBlocker polled through
  0x82241A80, a 0 result ends the wait), CBlocker_Check 0x82241A80.
- **Katamari constants in Renut, moved**: GetCurrentThreadId sub_82C02F30, XMemFree sub_829F4518, the GPU format table
  0x820BE078, the full viewport 0x820BE0F8 ({0, 0, 0x7FFFFFFF, 0x7FFFFFFF, 0, 1}), D3DCAPS9 0x820BECA0 (GetDeviceCaps
  0x822426D8 is the memcpy), XPhysicalAlloc's no-large-pages word 0x82FA7228 (sub_829F4340), the HiZ owner flag
  0x82FB4374 (CreateSurface 0x82232B90). N&B's photo capture and widescreen hooks stay unhooked.
- Map: 208 table hooks, 38 hand-mapped, 118 unhooked. Resource creation / Lock / Destroy stay unhooked: mapping
  CreateSurface without Destroy / Release would hand the game's frees Renut's records.

## First pictures under Renut on the PC (2026-11-19)

- First runs: the device adoption works (`Guest D3D device (Gears' own, sub_824BC3B0) adopted`), the title screen and
  the loading screen draw. Fixed on the way: 0x8223FB18 is BeginIndexedVertices (UE3's DrawIndexedPrimitiveUP,
  sub_82565980; DrawIndexedVerticesUP_hook copied off the end of a stack), the ring space query 0x82241540 (with the
  no-hardware flag the original called the recorded command buffer's callback: address 0).
- The shader cache: 1,456 then 3,460 containers (the runs' shader_capture/ added with tools/renut_shader_dump.py,
  app/out/pc/renut_gpu/shader_cache.cpp regenerated); 0 "no host shader" draws after.
- **The user saw the title's skull missing**: UE3 draws the 3D scene with predicated tiling (two EDRAM tiles,
  1280x512 then 512-720, a 7e3 colour target); without BeginTiling (0x82248B18) / EndTiling (0x82249010) /
  SetPredication (0x82248990) hooked, Renut's scene target was one tile and the scene was lost. UE3 ends the tiling
  itself (sub_82565F20: per tile SetPredication, Resolve colour 0xF4000100 and depth 0x214, then EndTiling with zeros).
  With the three hooks the skull draws as in the emulated reference (out/pc_runs/renut8).
- The stop at the end of the first level's load (~110 s, renut6 / renut7) did not come back once tiling was hooked:
  renut9 reaches the cell (Marcus, 180 s) as the emulated route does.
- **Open, next**: the gameplay picture is flatter and brighter than the emulated reference (out/pc_runs/verif2 vs
  renut9 at 180 s: less lighting contrast, the windows' highlights weaker): the HDR scene (7e3 targets, the 16F
  resolves, the bloom chain at 322x182, the tone map) to compare pass by pass.

## The title screen against the user's console video (2026-11-19)

- The user's capture (`D:\gears-nx\Video References\Title Screen.mp4`, 1080p60; the title from 18 to 48 s) against 24
  Renut captures of the title (one every 2 s): every element there (the skull, the fire, the embers, the logo, the
  faint background text, the same animation), but the blacks lifted: luminance p5 / p50 14 / 30 against 4 / 17, green
  and blue nearly double.
- Cause: the display's gamma. Gears loads no ramp of its own; D3D's Swap uploads the default ramp corrected by the
  display's gamma (sub_82250AE8 with the tables sub_82245080 / sub_82245260, VdGetCurrentDisplayGamma; PWL when the
  front format at 0x33B0 is 0x28280136) from device +0x3510, where the display mode change sub_8224CC20 writes it.
  Renut builds the same ramp in its InitializePresentationParameters but could not store it (the field was not mapped)
  and its present ignored it (banjo_renut_game_gamma off).
- Fix: Katamari's ramp 0x3A84 maps to Gears 0x3510 (the auto surfaces' -0x574), StoreGamma writes it there, and
  banjo_renut_game_gamma is on by default ([64] = 193, [128] = 462 of 1023). The title now: RGB 58 / 19 / 16 against the
  video's 56 / 17 / 14, luminance p5 / p50 / p95 5 / 19 / 109 against 4 / 17 / 101 (out/pc_runs/renut_titulo_gamma).

## The cell against the emulated route (2026-11-19, open)

Measured over 60 s of the cell (out/pc_runs/emul_celda and renut_celda, a capture every 3 s from 165 s): the dark
and middle tones match after the gamma fix (p5 / p50 the same), but the windows' sky is dimmer and **constant** under
Renut (90th percentile 76 in every capture) where the emulated route burns it nearly white and flickers with the storm
(118-181); the frame's 95th percentile 23-24 against 35-37. The emulated windows show the bars black against a burnt
sky, Renut's the sky's detail (out/pc_runs/renut_celda/ventanas.png). Ruled out:
- missing shaders or undrawn draws (0 both); sasrt_gpu_skip_inert_draws (off: the same); the stencil (the setters
  StencilRef 0x2883 / CCW 0x287F = Katamari 0x2903 / 0x28FF, -0x80 as mapped); the occlusion queries (answered);
  banjo_renut_snapshot_deltas (off: the same); the targets' exponent biases (all 0; the resolves' -3 is applied, the
  title's chain matches the console video); the textures' exponent adjust (applied on both back ends); a resolve read
  through another header (the 1280x720 k_8 texture, base 1B150000, is no resolve's).
- The pass structure (renut_celda_trace): the tiled scene into a 7e3 target, its resolve (16F, bias -3), light passes
  into a 16F copy, a 16_16 target, a 2_10_10_10 one (the same base as the 16F resolve, 0F5A0000), 864x864 shadow
  depths, the bloom at 322x182, the composite into the 8888 back buffer. Next: the sky's material (its emissive scale
  in the pixel shader constants, the 7e3 clamp, which on the PC's Vulkan back end is not applied: the spec words are
  deko3d's), and a console capture of the cell to settle which picture is right.
- Diagnostics added: the [formats] lines give the target's colour exponent bias and the texture / resolve base address;
  tools/run_pc.ps1 takes -Max (captures of a run).

## Marcus unlit, the windows, Jack and the sparks (2026-11-19, in progress)

The user's console video (`D:\gears-nx\Video References\Ashes.mp4`) settles the cell: the emulated route is right
(Marcus' armour lit by Jack's light, Dom visible, the windows burnt white, the welding sparks and their light).
- Renut drew UE3's light passes (ONE + ONE, stencil EQUAL, depth GEQUAL, no depth write) but they added nothing: with
  the depth test ALWAYS / LEQUAL (diagnostic gears_diag_light_pass) Marcus lit. Ruled out one by one: precise vertex
  positions (XenosRecomp, now opt-in GEARS_SHADER_PRECISE_POSITION=1), the stencil, sasrt_renut_depth_restore,
  the depth resolve options, the game's depth bias, a constant bias of either sign, the 16_16 pass's depth writes.
- **RenderDoc** (D3D12 back end, TriggerCapture from Renut's Swap; banjo_renderdoc_game_s now works in Gears): the
  pixel history showed the restore (event 1261) writing the right depth and a ClearDepthStencilView (1263) zeroing it.
  Cause: 0x8223F268 is **D3DDevice_ClearF** (Flags r4, pRect r5, pColor r6, Z f1, Stencil r8), mapped to Clear's hook at
  first: the colour pointer in r6 was read as the flags. Fixed (hand map); with it the sparks and the windows draw as on
  the console.
- **Fixed (later the same day)**: the views of one EDRAM. UE3 saves the lit scene through the 2_10_10_10 view, frees the
  EDRAM for a shadow map, copies the scene back through that view and draws the next light through the 7e3 one.
  SyncColorViewLocked now picks the view that wrote last (write_seq) instead of the one bound last (the back buffer is
  bound for stencil-only draws in between) and carries both ways: 7e3 -> 2_10_10_10 (halo3-nx's encode) before a
  resolve, and 2_10_10_10 -> 7e3 (view_fp10_decode_ps, new) before a draw that keeps part of its target. The cell now
  matches the emulated route (Marcus lit by Jack's light, the sparks with their light, the windows, Marcus' back) and
  Jack's pass beside Marcus matches it frame by frame (out/pc_runs/renut_carry, jack_renut / jack_emul).
- The blocky shadows on the faces and armour under Jack's light (the user saw them; the emulated route: jagged black
  triangles, Xenia's "MSAA tiling issue" in xenia-canary/game-compatibility#44; the console: smooth): fixed by boma's
  **Black Shading Fix** from xenia-canary/game-patches (TU5 file, hash 34849A59634915F6, found by the user): the
  engine globals GUseTilingCode (0x82F9779B) FALSE and GTilingMode (0x82F97733) 4, written at OnPostSetup
  (src/gears/gears_patches.cpp, gears_black_shading_fix, on; both bytes checked to hold TU5's 0x01 first). Dom's face
  clean after (out/pc_runs/renut_bsf against jack_renut). The shadow map is point-sampled as the game asks (mag/min 0)
  and the RandomAngleTexture (64x64 noise) is there: neither was the cause.
- The proper fix, without the patch, is Xenia Canary's PR #1271 (goldislead, merged into canary_experimental, 6/10/2026,
  found by the user): rasterize 2x/4x MSAA targets at the Xenos sample positions (1/16 pixel: 2x {-4,4},{4,-4}; 4x
  {-2,-2},{2,2},{-6,6},{6,-6}), because UE3 offsets the viewport by sample 0's position (-0.25, 0.25 at 2x) to align it
  with the single-sampled depth, and its tiled EndTiling resolves sample 0's depth and tests against it again. Off by
  default there for render-target paths. Kept the patch here: Renut draws the scene single-sampled (msaa_level 1, for
  the Switch's frame time) so there are no host sample positions to move; the patch also drops the tiling passes, which
  is cheaper. If msaa_level 2 is ever wanted, the deko3d analogue would be programmable sample locations
  (Maxwell has them; the deko3d call is to be checked, its header is not on this machine) with the PR's table, and the patch off.
- Was open: the base scene is black since. UE3 draws the lit scene through views of one EDRAM (base 0x2D0: the
  back buffer 400007B0 8888, the 16_16 target 410900F0, the 7e3 scene 4115FEF0, the 2_10_10_10 view 4115FF30): it
  clears the back buffer (aliases the scene), copies through one view and draws / resolves through another. Renut keeps
  one host target per format (TargetKey); SyncColorViewLocked carries only 7e3 -> 2_10_10_10_AS_16 when the 7e3 view
  is the latest bound ("Resolve through a view of format 0D of EDRAM last drawn as 3F: its pixels are not carried
  over"); blur_renut_edram_inherit takes only same-format views. The fix is a general carry between the formats UE3
  uses over the same EDRAM view, by write order.
- Diagnostics added (off by default): gears_diag_light_pass (1 no stencil, 2 depth ALWAYS, 4 LEQUAL, 8 no depth write
  into 16_16 targets, 16 the restore writes no depth), gears_diag_light_bias, the draw log's depth remap, host depth,
  colour target, EDRAM words, the clears among the draws, the restore's c255; the SDK's host backtraces.

## Decals flickering on the PC (2026-11-19)

The user saw the blood decals flicker as the camera moves (z-fighting with the floor). On the PC's D3D12 route the
game's depth bias is not applied at all: plume is built without the Agility SDK (PLUME_D3D12_AGILITY_SDK_ENABLED off,
it needs the directx12-agility package), so D3D12_OPTIONS16.DynamicDepthBiasSupported is never asked, the capability
is false, and SetDrawDepthBias (render/draw.cpp) returns at once; the bias is not in the pipeline key either
(rr6_depth_bias keeps it dynamic). deko3d reports dynamic depth bias, so the Switch route applies it; Vulkan has it in
the core (plume_vulkan: capabilities.dynamicDepthBias = true). So: a PC-only defect. To be checked on the PC with
--renut_gpu_backend=vulkan; keying the bias into PipelineKey for D3D12 would change the pipeline list's key size
(static_assert, version 7), so not that.

## The coloured patches in gameplay (2026-11-20)

- The user saw patches of pure red, green or blue (and some black) on walls, floors and sky in gameplay, shaped like
  lightmap texels. Neither the Black Shading Fix nor the EDRAM view carry: the user's A/B runs with each off kept them.
- RenderDoc, loaded by the game itself (banjo_renderdoc_dll, F12 captures; no qrenderdoc window): 25 captures by the
  user. In gears_frame45059 the green at (1000, 330) is the wall's base pass (event 2125), whose pixel shader returns
  G = 2.58e6 (clamped to 65504 in the 16-bit float scene); the debugger, on the same fragment (primitive 574), returns
  G = 0.27, and R and B within about 5 % of the GPU's. Three pixels of the patch alike (G 2.0e6-5.7e6 on the GPU, 0.24-0.27
  in the debugger). The textures (BC1: normal map, three 512x512 directional lightmap coefficients, diffuse) are clean;
  every sample's fetch word asks gamma (bits 16-19 = 7) and no exponent.
- The gamma decode, renutPWLGammaToLinear (XenosRecomp's shader_common.h), picked its scale and offset with select()
  of literals alone, which DXC types double: every gamma fetch ran fp64 selects and conversions (24 double lines in a
  test of the function alone). The GPU and RenderDoc's DXIL interpreter disagree on that code only in the channel that
  blows up; fp64 is also 1/32 rate on this GPU and on the Switch's. Fixed: float literals there, in the texture size
  scale and in the alpha test's helpers (0 double lines). The title and the intro look as before (out/pc_runs/sin_fp64).
- Confirmed in the capture: the wall's pixel shader (guest 0x26869E7CFDF42F01) replaced in RenderDoc by its DXIL from the
  rebuilt cache (no fp64; found by matching the capture's bytes in the old cache, decompressed with devkitPro's zstd):
  the same three pixels give G 0.286, 0.247, 0.252 with R and B unchanged, and the wall's green patches are gone
  (out/pc_runs/manchas_rdc: gears_frame45059_final.png before, gears_frame45059_sin_fp64.png after; the blue and red
  dots left are other draws, still with their old shaders in that replay). So the NVIDIA D3D12 driver miscompiles DXC's
  fp64 selects in these shaders. The Switch's shader library is built from the same header: rebuild it before the next
  console build (it had the same doubles, at fp64's rate there).

## Black ground and walls: shaders the cache did not have (2026-11-20)

- In the user's gears_frame58121 the near ground and buildings were black: their mesh (7218 indices) is drawn in the
  depth-only passes and never in the base pass. The run's log: 2112 "Shader ... is not in the shader cache" warnings
  (a draw whose shader is missing is not drawn); the old cache held 399 of them. The cache rebuilt after those runs holds
  all 2112 (Renut's shader_capture/ goes into the next build).
- The whole set, without playing every map: tools/gears_package_shaders.py expands every package (tools/ue3_xxx_expand.c:
  Gears' packages, version 374, keep their contents in streams of LZO1X blocks; the tag 0x9E2A83C1 twice (the block size
  field holds the tag in this version: 0x20000), the totals, the size pairs, the blocks; Gears 2's are XMemCompress LZX)
  and writes every container to out/renut_shader_dump. MP_Depot alone gives 2106 distinct containers (993 the cache
  lacked).
- The PC's Vulkan back end (--renut_gpu_backend=vulkan) runs Gears (title, intro, cell; 84 fps in the menus) and applies
  the game's depth bias, which D3D12 here cannot (no Agility SDK): the decals' flicker is to be checked there. RenderDoc
  stays on D3D12 (its Vulkan layer would have to be registered: a system change).

## Automated runs into the user's save (2026-11-20)

- tools/run_pc.ps1 -UserData <folder>: a copy of out/pc_user (cp -r out/pc_user out/pc_user_auto), so a scripted run
  never overwrites the user's checkpoint (the first try chose New Campaign and accepted "Checkpoint Overwrite").
- The menus: title (START about 55 s after boot), MAIN MENU (Campaign first), CAMPAIGN (Single Player first), SINGLE
  PLAYER (New Campaign, Continue Campaign, Load Previous Chapter), then SELECT DIFFICULTY. Continue Campaign:
  --input_script=55:START,60:START,70:A,78:A,86:DOWN,90:A,96:A, then --input_script_sticks=150 wanders the sticks
  (out/pc_runs/auto_continuar, Vulkan: the user's checkpoint, an interior, no shader missing).
- Ryujinx (D:\Emuladores\Ryujinx, portable SD with junctions game_root and update to the game folders) cannot run the
  NRO: no system firmware (the shared font, pl:u). Not pursued (it would be a download).

## Jack's cloak in the cell (2026-11-20)

- The console (Ashes.mp4, 26-28.5 s, 10 fps): Jack's blue lights dim over about 0.6 s, then a translucent refractive
  silhouette stays for about a second. Renut (out/pc_runs/jack_vk10, 10 fps bursts): the lights turn into a brighter
  cloud of blue sparks and go within about 0.2 s; no silhouette was seen (the bursts have gaps; one frame in two
  hidden by Marcus' head).
- RenderDoc (D3D12, banjo_renderdoc_game_s=137 with banjo_renderdoc_game_count=30, new: several captures; frames
  16906-16980): Jack's mesh (20934 indices) is drawn in the depth, base and light passes up to 16939 and in none from
  16942. In 16942 UE3's distortion runs: offsets added into the 8888 view (event 5621, a few hundredths, positive in
  RG and negative in BA), applied full-screen into the 2_10_10_10 view (5632: at Jack's place 0.106 -> 0.172) and
  carried into the 7e3 scene (5642, the view decode). So the refraction is drawn; whether it is as strong as the
  console's is not settled. The emulated route (out/pc_runs/jack_emulado) loses Jack the same way, but its bursts
  missed the second after.
- At 30 fps (--frame_cap=30, out/pc_runs/jack_30fps_b) the lights start sparkling (0144s_13-14) as on the console;
  the second they go out fell between bursts again, and the frames after (0146s_02-0148s_14) show no silhouette
  (faint on the console too). The capture bursts drop one second in four (the PNG writes outlast the tick).
- Next: the same frame from the console's video against a Renut capture at the matching moment, the distortion
  offsets' scale (the accumulation's blend and the 8888 view's resolve), with the user's eyes.

## Vulkan by default on the PC (2026-11-20)

- A 10-minute automated run from the user's checkpoint (out/pc_runs/ronda_larga, Vulkan): interiors, then the outdoor
  areas; no shader missing, no patches, no black ground; sky, shadows and foliage right.
- Vulkan against D3D12 in gameplay: render thread about 1.1 ms and GPU about 1.0 ms a frame (142 fps, the monitor's
  144 Hz) against about 6.9 and 7.7 ms (115 fps). With the depth bias applied (the decals) and SPIR-V shaders as on
  the Switch, renut_gpu_backend is "vulkan" by default now; --renut_gpu_backend=d3d12 for RenderDoc captures.
- Open: the PC runs at the display's refresh (renut_vsync); the console runs Gears at 30. frame_cap = "30" would match
  it; left to the user.

## Ashes.mp4's black level (2026-11-20)

- The cell's "We better go" shot: the video's luminance p5 / p25 / p50 are all 28 (its blacks lifted: a capture at
  limited range or raised brightness, unlike the title screen's video, whose blacks are about 4), p99 118; Renut
  (before the fp64 fix, jack_renut) p5 1, p50 2, p99 112; the emulated route p5 1, p50 2, p99 85. So the video's
  shadows are not a reference for darkness (its highlights are); Renut matches the emulated route.

- **Cause: the frame rate.** A continuous recording (banjo_video_s=133, banjo_video_frames=480, --frame_cap=30;
  out/pc_runs/jack_video, comparacion.png against the console's video) shows the whole cloak at 30 fps: the lights
  break into a blue shimmer that fades over about a second, as on the console. Uncapped (the PC's 144 Hz) the same
  effect played in about 0.2 s: the user saw Jack vanish at once. frame_cap is now "30" by default (gears_keys.cpp,
  and gears_switch.toml for the Switch's player file), as Gears runs on the Xbox 360. Renut's shimmer is somewhat
  bluer and brighter than the console's glassy refraction; left as it is.
- For moments like this: banjo_video_s / banjo_video_frames (every presented frame, in memory, no gaps) beats the PNG
  bursts (banjo_captura_rafaga), which drop a second in four.

## Decals still flickering on Vulkan: 24-bit unorm depth (2026-11-20)

- The user: on Vulkan the blood, the Gears logo on the crate and the bullet holes on cover still flickered. Gears draws
  with reverse Z (its light passes test GEQUAL), and the PC's depth targets were D32F: a float target scales the
  constant depth bias by the exponent of the primitive's depth (2^(e-23)), so far from the camera (depth near 0) the
  game's bias (one 2^-24 step on the Xenos's 24-bit unorm) shrank to nothing and the decals z-fought the surface.
- render/format.cpp: D24S8 targets are 24-bit unorm on Vulkan too (banjo_deko3d_depth24, as on deko3d). An automated
  run (out/pc_runs/d24_vk) reached gameplay clean; the flicker itself is the user's to confirm.
- Stutter: the user's run built about 1800 pipelines in gameplay (the pipeline cache's key changed with the 13043 new
  shaders), render thread stalls of 80-200 ms with the GPU idle. They are in the list now (4212 listed): the next run
  in the same areas had 1 % lows of 22-27 fps against 0-15.

## Blood pools that vanish with the camera (2026-11-20)

- The game's decal bias: the census in SetDrawDepthBias (render/draw.cpp, "[gears] depth bias set") shows offsets
  1e-4 and 2e-5 with depth control 0x00700762 (GEQUAL, no depth write) on D24FS8 (float24 1): the scene's depth is
  the 20e4 float format (hosted as D32F), not D24S8, so the 24-bit unorm change above does not touch it. Renut gave
  the offset in integer units exact only for depth in [0.5, 1); with reverse Z that is about 1 % of it far away.
  plume's Vulkan back end now enables VK_EXT_depth_bias_control: the float representation (an absolute depth, the
  Xenos's meaning) where present, else the forced unorm one (this PC's GTX 1080, driver 582.53: floatRepresentation
  false, leastRepresentableValueForceUnormRepresentation true), where SetDrawDepthBias gives the offset in 2^-23 steps
  on D32F (2^-24 on 24-bit unorm). The log says which ("[gears] depth bias: ...").
- That did not change the user's blood. A recording (banjo_record_s with out/tools/ffmpeg_rec.bat: this ffmpeg 4.2.2
  has no NVENC preset p5) shows the pool by a downed body, nearly black, vanishing whole as the camera turns, its
  place still on screen. RenderDoc pairs (D3D12, the user's F12): gears_frame21453 (pool) against 21471 and 21589
  (none): the pool is event 3639, an opaque draw (depth GEQUAL with depth write, no blend, 81 indices, VS c402a9e853,
  PS b19a619c05) among the base pass's small meshes; in the frames without it no draw uses that pixel shader. The game
  does not submit it: not the depth test.
- Ruled out: occlusion queries (every GetData call is an END query, answered with 1000 samples: about 2500 a second,
  "[gears] occlusion GetData calls"), missing shaders (none in the user's runs), Renut's inert-draw skip (the pool
  writes colour). Next: the CPU side's visibility of that primitive (UE3's frustum / distance culling of the pool's
  component), against the console.

## Stutters: texture uploads reading write-combined memory (2026-11-20)

- The user's stutters were render-thread stalls of 70-300 ms with the GPU idle, not pipelines (after the list filled,
  "[gears] pipelines got by the render thread" showed almost none built). blur_renut_diag_stage_census put it in
  Upload: 25-32 ms a call. "[gears] slow texture upload" (render/textures.cpp): all of it in the guest read, tiled DXT1 /
  DXT5 levels at about 12 MB/s (1024x1024 DXT1 41 ms, 2048x1024 DXT5 with levels 142 ms).
- ReadLevel's direct path (port 164) gathered the blocks into the staging row and swapped them there, reading the row
  back; on Vulkan the upload ring is write-combined (device-local through the BAR on the GTX 1080), so every read went
  over PCIe. On Vulkan the blocks go through the per-thread row buffer now and the staging is only written: in the
  same automated run, no upload over 5 ms (60 before), 1 % lows mostly 22-28 fps.
- The user (2026-11-20), with the upload fix: everything right, and the blood pools no longer vanish. The pool's
  absence was not a culling defect of its own: with the stalls gone it stays (a frame-time dependent path in the game's
  side, not traced further). The diagnostics added for it stay (depth bias, occlusion GetData, pipeline waits, slow
  uploads), all logging only.

## First console run of the Renut build (2026-11-20)

- The SD card had no /switch/gears-nx any more: NRO, title update 5 and the game (1847 files, 6.3 GB) went up over
  ftpd classic; later NROs through sys-botbase's fileWrite (masagrator's 2.6-files-kill: fileList / fileRead /
  fileWrite / killGame; about 3.4 MB/s). The user's forwarder is "Gears Of War" (the NRO's NACP now: Gears Of War,
  StevensND, 1.0.0, the user's icon kept out of git).
- Buttons by letter on the Switch now (gears_switch.toml: input_xbox_layout = false): A accepts.
- "Too many sessions" (xenia-canary issue 255: Gears 1's single player wants one signed-in profile; Xenia's
  max_signed_profiles = 1): xam_guest_signin = false in the built-in defaults. Under sys-botbase its virtual pad is a
  second controller with no profile, so a scripted run says "no profile signed in" (continue without saving); with
  one pad, as the user plays, profile 1 is the player's.
- Handheld (GPU 460.8 MHz, CPU 1020): title 29.6 fps, menus 17-27 fps with the GPU at 99 %, the cell's cutscene 11 fps,
  the cell in play 28 fps with the GPU at 99 %. The image is right (Dom, Marcus, the cell's lights). GPU-bound.

## Switch GPU: the cell at 30 fps (2026-11-20)

- Measuring runs: the player file on the SD (gears.toml) with log_level "info", renut_gpu_profile = 5 and the
  splits (banjo_renut_diag_gpu_shaders, sasrt_gpu_diag_resolve_split, sasrt_gpu_diag_profile_vs); logs read with
  sys-botbase's fileRead after killGame (an open log cannot be read).
- The cell (handheld, GPU 460.8 MHz): GPU 35.7 ms a frame, 27.5 fps. Resolves 8.4 ms: three biased (-3) copies of the
  7e3 scene (host RGBA16F, "format 10") 1.26 ms each (bandwidth), the 2_10_10_10 view's (format 77) encode and copy.
  gears_fused_fp10_resolve (render/draw.cpp FusedEncodeSourceLocked): the view's resolve encodes the 7e3 view straight
  into the destination, one draw instead of two: 35.7 -> 35.0 ms, the PC's picture unchanged (A/B, mean difference 0.8).
- The larger part: most stages drew their generic shader variant for minutes (uam: 740 stages "given the generic variant
  meanwhile", 14 compiles a run, background rests 99 s) at banjo_deko3d_background_compile_share 10. At 100 (now the
  built-in default): 241 compiles in the same run and the cell at 29.9 fps, GPU 30.2-31 ms (with the profiler's
  timestamps), GPU 95 %. The variants stay in the SD's DKSH cache for later runs.
- Left: menus 17-27 fps (one blended full-screen shader, PS C5F55E000A257F77, 7-10 ms a draw), the cell's cutscene.
- renut_format_7e3_rg11b10 on the Switch (built-in default; NOT exact: no alpha, a mantissa bit or two less): the menu's
  heavy draws are additive smoke over the FP16 scene (RenderDoc gears_frame2092, events 188 and 213: about 90 triangles,
  five textures, SrcAlpha/One), bandwidth on the console. With a warm DKSH cache (a run first compiles the new targets'
  variants): the cell's GPU 30.9 -> 28.0 ms, the main menu 43-46 -> 39-44 ms (22.5-24.7 fps), the cutscene 27-29 fps.
- The user's play (rex_profile.log, about 9 minutes past the cell): 10 s windows of 15-23 fps and three of 3, 9 and 2
  fps, with a thread on core 3 at 0x3B (the uam compile thread: banjo_system_core_uam puts it on the system core with
  four cores) at 98-106 %. At share 100 it starved the system's services in areas with many variants still to compile:
  banjo_deko3d_background_compile_share is 50 now. (StevensND/nfsmw-nx issue 18, random drops to 2 fps, was put down to
  the log on the SD card; here log_level is off and rex_profile.log is a few KB every 10 s from its own thread.)
- The user's next play (helicopter level): drops in the cutscenes and a 40 s load at 0 fps, with core 3 threads at
  0x3B and at the render thread's 0x2C (a compile a draw waits for lends its priority) up to 172 %: run-time variant
  compiles (0.84 s each on the console). The DKSH cache compiled on the PC instead (tools/deko3d_variant_cache.py with
  out/deko3d_tools/uam-build/uam.exe): the console's pipeline_list.bin and DKSH cache (sys-botbase fileRead) plus the
  PC's app/out/pc/pipeline_list.bin (the variants depend on the specialisation constants only, not on target formats):
  13346 variants, 76 MB, 0 failed, written to the SD as deko3d_shaders.bin (fileWrite). The next run: "DKSH cache
  ... 13346 variants", uam 0 compiles, 3095 cache hits, the cutscene at 28-29 fps, the cell at 30 fps (GPU 27.5 ms)
  within a minute. Rebuild it as the lists grow (a build artefact: never in git).
- Every shader's generic variant too (deko3d_variant_cache.py --generic, with both lists and the 13346 merged): 30161
  variants, 197 MB, on the SD. A new area then never waits for a compile (a draw uses the generic variant at once, the
  specialised one compiles in the background): the check run read "30161 variants", 0 draws waited, 16 background
  compiles, the cell at 30 fps.
- The Switch's decal flicker: gears_float_depth_bias_shift (7) in SetDrawDepthBias, the game's constant on a D24FS8
  target times 2^7 where the host has no absolute bias (deko3d): exact at depths near 2^-7, more nearer, less farther.

## Switch GPU outside the cell: no single pass to cut (2026-11-20)

The user's 42-minute play with the per-pass profile (renut_gpu_profile 5, banjo_renut_diag_gpu_shaders,
sasrt_gpu_diag_profile_vs; out/switch_runs/medir_usuario/logs, renut_009): handheld 1280x720, the GPU 20-28 ms a
frame most of the time and 30-52 ms in 166 of the 5 s windows. Averaged over those heavy windows (about 32 ms):
opaque scene draws 14.3 ms, blended draws 6.6 ms, the 7e3 scene resolved into its 16_16_16_16_FLOAT texture (host
format 78, the R11G11B10 7e3) 2.1 ms, the 322x182 bloom pass 1.3 ms, the fullscreen post 1.1 ms, the format-77
resolve 1.1 ms; no pass above 1.6 ms, hundreds of shaders under 1 ms each. The game's own content at 720 lines, not a
host waste: the lever left is the pixel count. Dynamic resolution (the base's banjo_renut_dynamic_resolution: the 3D's
height by the GPU's time a frame) was put on the SD and taken off before any run: the user wants 1280x720 handheld and
1920x1080 docked at all times, 30 fps steady, no overclock. So the work is the passes themselves at the fixed size.

## The base's ports 190-241 (2026-11-20)

The base (D:\360switch\DEKO3D\renut_nx_ultimate_base, 332e77ec..bb677227) taken in as one diff, `git apply --3way` with
the base's objects fetched (refs/remotes/base/head). Kept from Gears where both sides changed: the NRO's name, author
and version (RENUT_GAME_NAME "Gears Of War", port 193's single place), gears::patches::Apply next to port 193's build
stamp, port 223's tiles-once check through gears::DeviceOffset (Gears' device layout), the draw log's first frame as
g_drawlog_first_frame (the clears' lines) and its extra fields inside culdcept-nx's DrawLogFrameLocked, build_pc.bat's
RENUT=ON and hooks with port 197's code-generation step. FFmpeg's configure-made headers and the rebasing prompt are
the base's (port 190 commits the headers Gears had added). Port 202 turned sasrt_renut_depth_restore off by default:
on again here (ultimate.cpp), as Gears has run since its start (the cell's light passes need the restored depth).
Most relevant to Gears' stutters: ports 234 and 241 (the compile share counts every compile; a draw's or an urgent
compile never waits behind the rest), 229 (a draw's pipelines before the list's) and 228 (the GLSL unpacked on demand).

## Switch CPU: UE3's rendering thread is the critical path (2026-11-20)

The user's play with the CPU profiler (renut_012, logs/rex/banjo_profiler.log and rex_profile.log, 16 minutes, the
NRO of commit 2c60ce89). The renut census's "game thread's waits" are those of the thread that calls Swap, which in
Gears is UE3's rendering thread, not the guest main thread: the "own work" of 40-57 ms a frame read from renut_010 in
the slow windows is that thread's.

- Slow windows (under 24 fps): the rendering thread (an XThread at 0x3B, mask 0x7) 83 % of a core; the game thread
  ("Main XThread") 48-68 %, with 2,650 sleeps of 0.16 ms a second (SleepEx from its tick: waiting on the rendering
  thread); another game thread 40 %; the XMA decoder 15 %; renut's render thread 51 % on core 1 at 0x2C. Cores 0-2
  together 260 % of 300 %. The TimerQueue thread's 95 % "running" samples are its condition-variable wait (its CPU in
  rex_profile.log: 0.1-1.4 %).
- The rendering thread's hottest code: memcpy 10 %, renut's CaptureDelta 5 %, Device::SetW + gears::DeviceOffset
  3.2 %, render_thread Push 1.6 %. The memcpy was gears::GearsView: every delta capture (421,000 a 10 s window) and
  every Begin*Vertices capture (68,000) translated the whole 0x31A0-byte device into Katamari's layout, 8 KB of float
  constants included, which the delta never compares (it copies the changed constant groups) and the narrowed capture
  copies only in part.

Fixes: GearsViewDelta (only the chunks the delta compares; the constant groups straight from the device, one range of
Gears' layout, asserted); CaptureDeferred translating straight into its capture; DeviceOffsetAt (a 256-byte block
table for offsets known only at run time). Exact: banjo_renut_snapshot_deltas_verify on the console over a new
campaign's start, 1.85 million draws checked, 0 differ. gears_swap_thread_priority (0x3A): the Swap thread above the
other game threads (A/B on the console below).

Console A/B (2026-11-20, a new campaign's start without a profile, 720p handheld, the same NRO; run A
gears_swap_thread_priority = 0x3B, run B 0x3A): the main menu 23 fps in both (GPU-bound, 41-43 ms: the smoke); the
prison cutscene and the cell 29.6-29.9 fps in both (GPU 28-30 ms, renut's render thread 8-15 ms, p99 35-50 ms). The
cutscene asks little of the CPU, so it does not decide the priority; the user's play through the heavy areas will.

The next round (2026-11-20):
- The user's play with the first build (renut_016): the priority went to the wrong thread. The boot's loading screens
  swap from the guest main thread, so the first Swap bumped the game thread to 0x3A for good; it then out-ranked the
  rendering thread it polls for (68 -> 81 % CPU). gears_swap_thread_priority now follows the Swap thread and gives the
  old one its priority back; but at 0x3A the rendering thread yielded 20,940 times a second (2,600 at 0x3B: a yield
  gives the core only to threads of its own priority) and took 73 % of a core spinning. OFF by default (0x3B).
- gears_native_memcpy (app/src/gears/gears_natives.cpp): Gears' XDK memcpy sub_82A9E3E0 (2.5 % of the game thread) as
  the host's memcpy, the contract of banjo-nx's n_82C111C0 (read from its 264 instructions); tools/direct_calls.py
  --redo routes its 3,594 calls through the hook.
- guest_thread_entry_cores (sdk xthread.cpp): every guest thread logs its start address ("[threads] guest thread
  XThread... starts at ..."), which matches it with the profiler's thread lines of the same run. XAudio's mixing
  thread starts at 829CDBD8 and took 38-40 % of a core on cores 0-2: "829CDBD8=0xF" (built-in) puts it on core 3 first
  at its 0x3B, cores 0-2 allowed. RexSwitchSetCurrentThreadCores calls the real svcSetThreadCoreMask:
  __wrap_svcSetThreadCoreMask takes core 3 out of every mask of more than one core.
- Console check (a new campaign's start): the thread at mask 0xF preferring 3, core 3 idle 56 -> 43 %, audio clean (0
  requests without data, 471/471 buffers with sound), the cell at 29.9 fps, p99 of the cutscene's busy windows 48 -> 36 ms.

## Real occlusion queries (2026-11-20)

The user's combat at Fish in a Barrel (renut_022, 16-22 fps): GPU 29-36 ms a frame, renut's render thread 20-30 ms,
2,000-2,500 draws a frame, no CPU thread saturated (the UE3 rendering thread 57 %, the game thread 61 %, renut's 33 %).
Every occlusion query read "1000 samples passed" (AnswerOcclusionQuery, blur-nx's port 76): UE3 culled nothing behind a
wall. gears_occlusion_fake_samples = 0 (a measuring key: every query culled) took the draws at the chapter's start from
442,000 to 33,000 a 10 s window: 92 % of what Gears draws is behind a query.

gears_occlusion_real (built-in on): D3DQuery_Issue (sub_82242AC0) is hooked; BEGIN and END each queue a deko3d
DkCounter_SamplesPassed report into the render thread's stream (render_thread::Queue keeps the order with the draws;
the deferred Begin*Vertices draws are flushed first) into a ring of 4,096 report pairs whose words are zeroed when a
pair is handed out. GetData (sub_82242CC0) answers END minus BEGIN once both timestamps are in, "1000" otherwise. Never
a wait: UE3's sub_825BA700 spins on GetData with FLUSH until it reads ready, so blocking for the GPU would stall the
rendering thread (or hang it before its Swap). sasrt_gpu_skip_inert_draws skipped the query boxes (no colour, no depth
write): not between a BEGIN and its END now.

Console, the chapter's start, same spot (A 1000 / C real): 89 % of the queries answered by the GPU in time, 77 % of
those 0 (culled); draws 442,000 -> 317,000-335,000, GPU 28.5 -> 24.1 ms, renut's render thread 23.2 -> 16.4 ms, fps
23.2 -> 26-27. Camera turned through the square: nothing missing. To watch: the death screen showed Marcus' body in A
and not in C (the death camera may simply differ).

## The register diet (2026-11-20)

The user's combat with real occlusion queries (renut_027): the GPU over 33.3 ms in 1 % of the windows (34 % before), the
queries 99.7 % answered by the GPU in time and 81 % culled, but the mean frame rate unchanged at 24.8: the game thread
("Main XThread", UE3's gameplay) at 85 % with almost no sleeps, the rendering thread waiting on it (2,700 short sleeps a
second). Its profile is flat (memcpy gone, nothing above 1.4 %): the codegen's register diet, katamari-nx's procedure:

- setjmp 0x82D2DDA0 / longjmp 0x82D2DC80 by shape (7 / 18 calls).
- non_argument_audit.py --noreturn=82D2DC80 on a codegen WITHOUT the options (out/audit/gen; the post-processed tree
  reads its REX_LOOP_LOCAL copies as reads: 17,656 ENTRY there): ENTRY 1513, RET 10, HANDOVER 0 -> 1296 addresses in
  non_argument_as_local_keep (the save / restore helpers kept by name).
- read_before_write.py --noreturn=82D2DC80 on a codegen WITH them (out/audit/gen2): 27; 19 split pieces got
  share_registers (config/renut_funcs.toml), setjmp and its 7 callers left to the codegen.
- elide_lr_stores: mflr outside prologue saves only in five CRT exception helpers that restore it with mtlr.
- The check codegen (out/audit/gen3): read_before_write only setjmp and its callers, --volatile 0, non_argument_audit
  --with-option HANDOVER 0 once sub_82C1EC98 (a setjmp caller: the jump buffer's r11) was kept.
- The first diet build failed at boot on the console and on the PC: UE3 compiles a vs.2.0 HLSL shader at boot
  (sub_824B25D8 -> D3DXCompileShader sub_829F9EF8, "struct VS_IN ..."), the compile failed and the game called through
  the null result. Bisected on the console: non_volatile_as_local alone breaks it (elide_lr_stores and
  non_argument_as_local off: the same), with or without setjmp_address. The D3DX compiler's 1561 functions reached
  only from sub_829F9EF8 (the call graph of a raw codegen, out/audit/d3dx_exclusivas.txt) are now in
  non_volatile_as_local_exclude and non_argument_as_local_keep: they keep their registers in ctx, as before (it runs at
  loading, not in play). non_volatile_as_local_exclude's pairs are [start, end) with end EXCLUSIVE: a first attempt with
  [a, a] pairs excluded nothing.
- Console, Fish in a Barrel's start, same spot (real occlusion queries in both): 26-27 fps -> 28.8-29.2 fps with more draws
  (317,000-335,000 -> 356,000 a 10 s window), p90 40-43 -> 36-38 ms; audio clean; the NRO 114.8 -> 112.6 MB.

## PGO + LTO (2026-11-21)

The first profile for Gears (pgo-inplace/, the in-place copies' form): an instrumented build (BUILD_DIR app/out/switch-pgogen,
CMAKE_EXTRA "-DBANJO_PGO=generate -DBANJO_SWITCH_LTO=ON", 19 min), trained on the console through sys-botbase
(input_shared_player1): boot, menus, Fish in a Barrel with eight rounds of turning the camera in the fight, dying, loading
the checkpoint and skipping the intro (about 12 minutes, one stream); tools/pgo_merge.py (gcov-tool on D: here) -> 574
.gcda; the optimised build (BUILD_DIR app/out/switch-pgouse, "-DBANJO_PGO=use -DBANJO_SWITCH_LTO=ON", 15 min, the game's
shaders kept: NOT build_switch_release.bat, whose NRO wants a deko3d_glsl.bin on the card). The NRO 112.6 -> 119.0 MB.

Console, Fish in a Barrel's start, same spot as the diet's A/B: renut's render thread 16 -> 9.4-10.9 ms, the fight's start
28.8-29.2 -> 29.4-29.7 fps, p90 36-38 -> 35.4-35.6 ms; no error. Train again after changes to the draw path (docs/building.md).

## The game thread at the House of Sovereigns (2026-11-21)

The user's play with the CPU profiler (renut_043, 52 minutes, the PGO + LTO NRO with the invalid-function trace: Embry
Square's Ruins, all of the House of Sovereigns, to the Tomb; no crash). 309 windows of 10 s: the slowest 30-s reports
(21.9-26 fps) are the House of Sovereigns' last courtyard (09:24-09:26), its S12/S23 area and the Ruins' end.

- In every report under 26.5 fps the guest main thread ("Main XThread", UE3's gameplay) is busy 85-91 % of the wall
  clock (rex_profile.log's CPU 74-90 %; the profiler's samples outside system calls 1-3 points more: it is not
  preempted), with 7-10 % in waits; at 30 fps it is busy 54-80 %. UE3's rendering thread (XThread6816A820) 50-85 % with
  2,000-15,000 yields a second (polling for the game thread); XAudio's mixing thread 40 % (core 3 first).
- The game thread's profile in the slowest report: 79 % recompiled game code, flat (the hottest function 2 %, the top 18
  together about 20 %: sub_8246EA08, sub_8258C8E0, sub_82400A28, sub_823295D0, ...), memcpy 1.7 %, the rest host waits.
  Its waits: a guest critical section from sub_8244E170 (12-26 %), events of sub_82227EE8 (5-9 %), the frame sleep of
  sub_82458F38.
- What the game thread's machine code pays everywhere: the store cards. Among the top 18 functions about 8 % of the
  PowerPC instructions are stores outside the stack (the _C forms); each costs add, lsr, two adds, cmp, ccmp and b.ls
  on AArch64 (the copies' rule, REX_CARD_VIEWS_ONLY) besides the store. A/B: app/out/switch-nocards
  (-DBANJO_GEN_STORE_CARDS=OFF, no PGO / LTO, against app/out/switch of the same codegen): Renut then hashes its cached
  copies again (render thread).

Console A/B (2026-11-21; A app/out/switch, B app/out/switch-nocards, same codegen, no PGO / LTO; the NRO 112.6 -> 102.9
MB, 10 MB of card checks gone):
- The Tomb's entrance (the user's checkpoint through Continue Campaign: its cutscene, then standing and turning the
  camera; 30 fps in both): the game thread 46-53 % of a core in A, 42-48 % in B for the same windows (8-12 % less).
- Wrath's first fight (Act 1, "Ira"; the user played it with each NRO, about five minutes): the windows with the game
  thread over 50 %: A 27.3 fps and 29.1 ms of game-thread CPU a frame, B 27.7 fps and 23.3 ms (-20 %); the windows under
  27 fps: A 23.6 fps with 36.4 ms (the game thread the limit), B 24.8 fps with 26.3 ms.
- Loading a chapter overwrites the checkpoint: the user's save (renut/4D5307D5/profile/User and
  renut/B13EBABEBABEBABE/4D5307D5, five files) was copied to the PC first and put back byte for byte afterwards
  (out/switch_runs/ab_tarjetas/guardado_usuario; Wrath's checkpoint in guardado_ira for training).
Verdict: the cards off. The PGO profile must be trained again (every function's code changed): app/out/switch-pgogen-nc.

PGO + LTO without cards (app/out/switch-pgouse-nc, out/nro_buenas/20261121_pgo_sin_tarjetas, 108.1 MB; trained by the
user at Wrath, 30 minutes, one stream; the old profile kept as pgo-inplace_con_tarjetas_20261121). Wrath's first fight,
about five minutes each, the windows of more than 100,000 draws:
- without cards (C): 28.91 fps, game thread 22.3 ms of CPU a frame, renut's render thread 14.2 ms, GPU 25.0 ms; p50 /
  p90 / p99 33.9 / 38.4 / 52.0 ms; 3 of 42 windows under 27 fps, 20 with p90 <= 36 ms.
- with cards (the PGO NRO of the morning, A): 28.44 fps, game thread 25.1 ms, render thread 6.9 ms, GPU 23.7 ms; 34.8 /
  39.1 / 53.0 ms; 11 of 53 under 27 fps, 29 with p90 <= 36 ms.
Without cards Renut hashes its cached copies at every kick and its render thread doubles (39 ms in the 820,000-draw
window): most of the game thread's gain is spent there. Neither meets 33.3 ms. Next: the plain cards (BLUR_CARD_VIEWS_ONLY
OFF: lsr + strb, no branch) in app/out/switch-cardsplain, against A and B without PGO.

The plain cards (2026-11-21; BLUR_CARD_VIEWS_ONLY now OFF by default): REX_CARD as lsr + strb, no test, no branch. The
control flow is the cards-off build's, so Wrath's cards-off profile (pgo-inplace) fits it with no new training
(app/out/switch-pgouse-plain, 110.8 MB; out/nro_buenas/20261121_pgo_tarjetas_basicas). Console, the user's checkpoint
(Wrath's start at the Tomb's entrance) through Continue Campaign, standing then turning the camera (the fixed run of
scratchpad escena_tumba.sh), against the morning's PGO NRO (views-only cards): the game thread 43-48 -> 37-38 % of a
core, CPU total 140 -> 123 %, renut's render thread 3.8 -> 3.5 ms (32,686 copies proven by their cards, 18 hashed), GPU
18.0 -> 17.3 ms, the picture the same.

Where the 33.3 ms is lost (Wrath's fight, the morning's PGO NRO, renut's "slowest frames"): 250 of 295 slow frames had
neither the GPU nor the render thread over 33.3 ms: the game's CPU work (frames of about 50 ms against a mean of 25).
The limiter's wait in them belongs to the frame before (NextRelease releases a late frame at once). The CPU profiler's
slow-frame report counted 0 frames (its "game thread" is not the one that calls Swap): to fix before using it.

The base's ports 242-250 with a new profile (2026-11-21): the base asks for the profile again after them. An instrumented
build (app/out/switch-pgogen-plain) trained by sys-botbase at the user's checkpoint (Act 1, "Bifurcación del camino"):
Continue Campaign, resume, six rounds of turning the camera and bursts from cover (scratchpad combate_bifurcacion.sh),
two streams; merged with pgo_merge.py --all, then the user's Wrath stream of the cards-off build added with gcov-tool
merge-stream (its functions changed by the ports skipped on their checksum: 177 lines), the summary filled for 3 runs.
The old profile kept as pgo-inplace_ira_sin_puertos. app/out/switch-pgouse-plain, 111.2 MB,
out/nro_buenas/20261121_pgo_base250. The same fight run (log_level info in both), the windows of more than 50,000 draws:
the new NRO 29.69 fps, p50 / p90 / p99 33.3 / 35.4 / 47.2 ms, GPU 22.2 ms, game thread 21.3 ms a frame; the plain-card
NRO before the ports 29.36 fps, 33.6 / 36.2 / 46.9 ms, GPU 23.3 ms, game thread 26.2 ms.

log_level: "info" costs the game thread about 45 ms every 10 s (renut's report is made on it: "the last 10 s report took
44.71 ms on the game thread") besides the SD writes; the user's file had been left at "info" since the measuring runs
of 2026-11-20 and every play of this day was measured with it. The user's file is "warn" now (their pick, as in
StevensND/nfsmw-nx issue 18; out/switch_runs/toml_usuario): the user reports a much better frame rate with it.

## Who makes the slow frames (2026-11-21, the profiler's report fixed)

The slow-frame report had said "0 of 0 frames" in every window: it timed only the first thread to present (a boot
thread). It now times a thread that presents 30 frames in a row (UE3's rendering thread in play) and samples "Main
XThread" in the same frames (commit 32751aec). Three scripted fights at Act 1 ('Bifurcación del camino', log_level warn,
the PGO + plain-card build): 1-25 slow frames (45 ms or more) of ~900 a 30 s window, 0.7-1.2 % of play frames.

- In the slow frames the gameplay thread runs; UE3's rendering thread waits (30 % for the game's commands, sub_82458A88;
  26 % in our Swap hook). The gameplay thread's own work there is led by sub_82386FC0 (on 16 % or more of its samples,
  under 0.35 % outside the slow frames): it walks the pawn list (vfunc +796 on each) and every actor of every level
  (vfunc +644 collecting into an array), then loops over what it collected. Its callers: 82387328 <- 823883F8 <-
  8233A268 <- 8238DEF8 <- 824BB4A8. Even in the slow frames the gameplay thread spends 28 % asleep and 9 % on events.
- sub_82458F38 is UE3's render-command fence (`while (*fence > value) Sleep(0)`): the gameplay thread spends a third of
  its time there, waiting for the rendering thread; the rendering thread in turn spends a third of its system calls in
  the frame limiter. On average both have room; the frames lost are the gameplay thread's occasional heavy work.
- The heaviest windows (28.2-29.5 fps): Main XThread 81 % of a core (~27 ms a frame), the rendering thread 75 % (11,400
  yields a second), renut's render thread 40 % (core 1, 0x2C), the XMA Decoder 16 % at 0x2B (above the game threads)
  on cores 0-2; core 3 39 % idle.
- banjo_system_core_xma ON (gears_switch_defaults.toml): slow frames 66 of 8,977 against 65 of 8,954 and 103 of 8,891 in
  two runs without it; within the noise between runs, audio clean. Indirect calls in the generated code are a table
  lookup, so sub_82386FC0's virtual calls are not a codegen cost: its work is the game's.

## The cross-level navigation fix-up, native (2026-11-21)

sub_82386FC0 is UE3's cross-level navigation fix-up, run as a streamed level comes in (sub_82387328) or goes
(sub_82387B98): the pawn list, every actor's references (vfunc +644, {Actor*, FGuid}) and, for a level coming in, every
navigation point's FGuid against every reference left. app/src/gears/gears_nav_fixup.cpp runs it natively with the
same calls and stores in the same order, the matching grouped by FGuid (a Fenwick tree keeps each TArray Remove's
index); the original's loop when a store could alias a later read.

Console (scripted fight at Act 1, the same NRO): gears_nav_fixup_verify compared every matching, ~1,650 actions each:
0 differed, none aliased. gears_probe_actor_walk: five levels in every 46 s, 270-280 ms with the original (slowest call
117-121 ms), ~250 ms native with the verify's quadratic pass included (102-105 ms). Most of the cost is the +644 calls
on every actor, not the matching: a 10-15 % saving.

The scripted fight dies each round and its A press picks "Load checkpoint": those five levels in and out are the
reload's, behind the red screen. Its slow-frame counts (above) include them; the next measurement must not die, or
must leave out the windows with a reload.

## Martillo without dying (2026-11-21)

Hammer (Act 1) loaded from the chapter menu, the profiler on, log_level warn, the NRO of commit f1f6aed2: up the stairs,
left, through the door into the brazier courtyard, then two minutes of aimed bursts there (Marcus never died; the
user's save restored afterwards). The menus: 23-24 fps (their smoke, GPU-bound, as before). In play, windows 17-64 (8
minutes): every 10 s window at 30.0-30.3 fps. Slow frames (45 ms or more): 1 of ~900 in most 30 s windows (45-49 ms), at
most 8 in the busiest (CPU total up to 216 %). The single one a window matches the profiler's own 30 s report, so it
is likely the measurement's. The scripted fight's slow frames were its checkpoint reloads.

## Gyro aiming (2026-11-21)

Asked for on the user's Discord ("Can you add gyro for aiming please?"); the user wanted the one in the Switch 2 remake
of Ocarina of Time: while aiming, the view turns with the stick and with the controller's motion together, the motion
straight onto the view's angles. app/src/gears/gears_gyro.cpp:
- The view: the local PlayerController's rotation, {Pitch, Yaw, Roll} at +0xD8 (65536 = 360 degrees, Yaw growing to
  the right, Pitch kept in 0..65535). Found with gears_probe_controllers (gears_nav_fixup.cpp: the controllers of
  WorldInfo's list, +804 linked by +428, dumped every 15 frames while the camera turned by remote): the controller with
  the vtable 0x820AC758 (the AI's are 0x8209BF78) moved +0xDC by ~22,000 a second of the stick held right, +0xD8 up
  and down with it (a copy at +0x164). gears_gyro_test_spin (300 a poll) turned the view on its own, to the right.
- The SDK's g_after_input_state (xam_input.cpp) calls it after each successful XamInputGetState, on the game's input
  thread: the rotation is written where the game itself reads and updates it, never racing it.
- The sensor: libnx's six-axis sensor of the controller in use (handheld, Pro Controller, the right Joy-Con of a pair,
  a single Joy-Con), the step of its accumulated angles (revolutions) since the last poll; the horizontal turn about
  the accelerometer's gravity, the vertical about the controller's x axis. At rest the steps are exactly 0 (no drift:
  12 s still, the view unchanged).
- gears_gyro_aiming "aim" (ZL held), "always" or "off" (the default since 2026-11-28; it was "aim"); gears_gyro_sensitivity (1.0: view degrees per
  controller degree); gears_gyro_invert_x / _y; gears_gyro_log (the sensor's reading every 2 s).
- The user's check (handheld, Martillo, "always"): both axes the right way and the speed right at 1.0. With the
  Joy-Cons detached (the right one's sensor) the horizontal turn went the other way: the Joy-Cons' sign is reversed
  (the Pro Controller unchecked).

## Cutscenes: GPU-bound (2026-11-21)

Fish in a Barrel's opening cutscene (loaded from the chapter menu; the user's save restored afterwards), with
renut_gpu_profile 5 and the splits, log_level info (out/switch_runs/cine/renut.log, renut_084): the GPU 29-55 ms a frame
through the cutscene (the menus before it 39-45 ms: their smoke; the play after it 20-25 ms). The worst window (54.7 ms):
- 6.3 ms: 25 draws a frame with no pixel shader, VS 5AE21DC51641C5CD (a position-only shader: 2.5 KB of DKSH, one
  input). Not vertex work: large screen areas filled without a pixel shader (likely the modulated shadows' stencil
  passes, which a close-up spreads over the screen), on the D24FS8 scene depth kept as D32_FLOAT_S8_UINT. 24-bit unorm
  would halve its bytes but loses the far range under reverse Z (the Vulkan decal flicker): not exact.
- 5.1 ms PS 162746F957B0DA92 (4.7 draws, opaque), 5.1 ms PS B681EE7945CE3068 (34 draws, blended), 3.8 ms of format-77
  colour resolves, 3.5 ms PS FA88B0F256057FDB (4 draws, blended, near full screen).
- banjo_deko3d_vs_outputs already strips depth-only vertex shaders to the position.
The cutscenes' content at 720p; no host waste found yet.
- The three next passes read (out/deko3d_shaders/glsl_opt): PS 162746F957B0DA92 is a copy (one texture, the game's
  format conversions by constants, 2.8 KB of DKSH): ~1.1 ms a draw is a full-screen copy's bandwidth. PS B681EE7945CE3068
  reads 18 textures a pixel (1,216 lines, 14 KB): a heavy material. PS FA88B0F256057FDB, 4 textures over most of the
  screen: a composite. None has host code to cut; the cutscene's cost is its content at 720p.

## The main menu at 540 lines (2026-11-21, the user's trial, NOT exact)

The menu's smoke (four one-texture blended pixel shaders, layers of large sprites over the screen: 39-45 ms of GPU a
frame at 720 lines, fill rate and bandwidth) has no exact saving. gears_menu_render_height (surfaces.cpp; the smoke's
shaders seen in the last 15 frames, in the fast draw path too) draws the menu at that height: at 540 the menu holds
29.7-30.2 fps (22-23 at 720), GPU 99 -> 79-85 %. gears_present_bicubic (present_bicubic_ps.hlsl, on by default; only a
frame smaller than the screen) scales it up with Catmull-Rom instead of bilinear: crisper text at the same 30 fps. The
user keeps 540 in their toml for now; play and cutscenes never draw those shaders.

## The menu's text at 720 over its smoke at 540 (2026-11-22, the user: "sharper text without losing frames")

gears_menu_ui_native (on by default; only with gears_menu_render_height): in a menu frame at the lower height, the
first blended draw into a full-screen 8888 target after the smoke (the menu's text and panels, drawn over the
composite: RenderDoc of the PC, rdc_menu) first has that target scaled to the screen's resolution
(UiScaleAfterCompositeLocked, as the gameplay HUD after its composite, without noting a composite) and the rest of the
frame drawn there. The smoke stays at 540; the text and panels are drawn at 720 (out/switch_runs/menu_ui/
comparacion_texto.png: the letters' inner cuts show again). Console, handheld: the main menu 29.8-30.9 fps, GPU 66-75 %
(79-85 % with the bicubic scan-out of the whole frame, which such frames no longer use). Between the smoke and the
switch the fast draw path leaves the draws to DrawStateLocked (the copy, the bloom, the composites: a handful a frame).

## Trial by Fire's landing cutscene (2026-11-22, the user: "30 fps in the cutscenes, no OC")

Console, handheld, renut_gpu_profile 5 (out/switch_runs/cine2): after Marcus leaves the helicopter the GPU takes
42-65 ms a frame (18-22 fps on the overlay). The cost is spread: UE3's per-light additive passes over the characters in
close-up (many blended materials of ~1 ms each), the shadows ~6.5-7 ms (the stencil volumes, VS 5AE21DC51641C5CD, 3.6;
the 864x864 depth resolves 1.8; the shadow depth draws ~1-1.7), the scene restores ~1.7.
- The menu smoke's four pixel shaders are drawn by this cutscene too (its dust): gears_menu_render_height switched the
  cutscene to 540 lines in places. Fixed (997fa826): the menu also needs at most 300 draws in the last frame (102 there).
- UE3's scene restore (PS 162746F957B0DA92) is not redundant here: the scene is drawn into a format-78 target, resolved
  (fused 7e3 path) and drawn back into a format-77 target at the same EDRAM base (2D0), another host image. Tried and
  removed (gears_skip_scene_restore never applied).
- The exact shader levers are in place already (fetch conversions as constants, alpha test and early Z specialised,
  GPR caps, output trims); uam (Nouveau's codegen) emits no FP16, so half-precision lighting is out of reach.
- gears_shadow_map_small (NOT exact, off by default): the square shadow depth maps at 2/3 (864 -> 576, 648 -> 432). The
  cutscene's GPU 38.7 -> 36.5 ms on average, its worst window 71 -> 62 ms; still 19-23 fps in the slow part.

## Cutscenes at 522 lines (2026-11-22, the user's choice, NOT exact)

gears_cutscene_render_height (522, scaled for a docked display): while the local PlayerController's word at +0x2B8 is
non-zero (UE3's cinematic-mode flags; found with gears_probe_controllers, now the local controller only: 0 in play,
0x00020200 / 0x00030300 from Trial by Fire's landing cutscene's first second to the frame Marcus can move; +0x1B0 bit
30 flips with it) the 3D image is drawn at that height (gears/gears_gyro.cpp UpdateCinematic, every frame from
OnFrame; render/surfaces.cpp g_cinematic_now), and after Gears' composite (banjo_renut_smaa_after_ps =
0EE21EE08457CBFF, a colour-only full-screen draw a frame) the HUD and subtitles at the display's. The UI target is kept
whatever the composite target's generation (the colour hand-over gives that target a new image at each whole clear:
503 UI targets were made in the cutscene before).
- Trial by Fire's landing cutscene, the user's settings: 18-24 fps at 720 -> mostly 30 at 522, the final firefight
  25-28 (UE3's muzzle flashes: dynamic lights with shadows; no quick lever left without reverse engineering).
- Below 540 the faces' self-shadowing speckles more (486: visible on the lips); at 522 they are clean, the same
  brightness and contrast as at 720 (measured), a little softer. gears_shadow_map_small made them much worse (shadow
  acne); it stays off.
- 2026-11-22 (the user: "the image goes blurry when I run"): the roadie run sets other bytes of the same word
  (0x00000001, 0x00010001, 0x03000001), which switched play to 522 lines while running. Only the third byte (+0x2BA,
  mask 0x0000FF00) is the cutscene's now; a roadie run no longer changes the resolution (console, Martillo). The blur at
  the screen's edges while running is the game's own effect.
- Aiming (ZL) turns the view ~8,500 units a second with the right stick held, the same with the gyro off, on and still,
  and on writing every poll; free look ~83,000. The 10x slower aim is the game's.

## UE3's object system on the console (2026-11-22, for a "Gyro" row in the controller menu)

- TU5 globals (COGBox Gears1-Native `cheats.cpp`): GEngine 0x82FCDD50, the name table 0x82FED4F0 and the object table
  0x82FDD1C4, both TArray {data, count, max}. SomeoneIsWorking/gears1's 0x82BED138 / 0x82C0C8CC / 0x82BFC5A4 are the
  same three, ~0x3E0C20 lower in another image layout: not ours.
- Read on the console: name table data 0x42330000 or 0x42A10000 (it moves between runs), 30,846 names in the menus;
  object table data 0x40370000, 73,645 objects. A name entry: {Index (plain), Flags (8 bytes), HashNext, Name}, the name
  always UTF-16BE at +0x10 (0 None, 1 ByteProperty, 2 IntProperty, 3 BoolProperty). A UObject: Outer +0x28, Name
  +0x2C, Class +0x34. The `{index << 1 | 1, ...}` copy of butInvertLook found by searching memory is another structure.
- The controller menu: UIScene ControllerSettings (0x40DF6598, in GOWMenus_FrontEnd); its rows, UIOptionButton in
  panelSafeRegion: butInvertY 0x40E0F6A0, butSensitivity 0x40E10110, butVibration 0x40E11910, butSticks 0x40E10910,
  butTriggers 0x40E11110 (the package's objects; the open scene may be a copy). ControllerDiagram also has butSticks /
  butTriggers. Names: butInvertLook 0x45BB, butInvertY 0x45BC, butSensitivity 0x45CB, butSticks 0x45CD, butTriggers
  0x45E9, butVibration 0x45EB, UIOptionButton 0xCB6.
- The probe (gears_ue3_probe.cpp, off unless the toml sets gears_probe_find): gears_probe_names_like,
  gears_probe_class_instances, gears_probe_dump_objects. FTP refuses while the game runs and right after it; the logs
  come through sys-botbase's fileRead, the newest by number (renut_99 sorts after renut_128 as text).

## How a controller-menu row works (from the PC release, 2026-11-22)

`tools/ue3_package.py` reads the PC release's uncompressed packages (file version 497, licensee 13: an import has 8
more bytes after its class name; an export ends with the package flags). The dumps go to out/pc_ref (ignored by git).

- PC's ControllerSettings (GOWMenus_FrontEnd.upk) differs from the 360's: each row is a UILabel (lblVibration) plus a
  WarUIListButton (optlVibrate); the 360 has one UIOptionButton per row. The "Redux" PC build added rows to this very
  scene (optlADS, optDeadZones, optlLayout).
- A row's value is bound through its DataSource markup to a profile setting: optlVibrate
  `<OnlinePlayerData:ProfileData.Controller Vibration>`, Redux's optlADS `<OnlinePlayerData:ProfileData.Controller_ADS>`.
- The profile settings live in WarfareGame.u's Default__WarProfileSettings: VersionNumber, ProfileSettingIds,
  DefaultSettings and ProfileMappings ({Id, Name, MappingType PVMT_IdMapped, ValueMappings, ...}). Controller
  Vibration is Id 1 (values 0 and 3); Redux's Controller_ADS is Id 15. So a "Gyro" row needs a profile setting (an Id
  in ProfileSettingIds, a default in DefaultSettings, a mapping in ProfileMappings) and a widget bound to it.

## The 360's controller menu and profile in memory (2026-11-22, probe U9)

- The 360 binds its rows like the PC: the UIOptionButton's DataSource markup FString is at +0x2BC (butVibration
  `<OnlinePlayerData:ProfileData.Controller Vibration>`, butInvertY `<OnlinePlayerData:ProfileData.Invert Y>`); the
  shown value text at +0x280 ('Off', 'No'); the scene's Owner at +0x118, OwnerScene +0x11C; four floats at +0x3C
  (butVibration 687, 332, 938, 26; butInvertY 687, 264, 251, 24: its position).
- Default__WarProfileSettings (0x414D4D00): +0x40 ProfileSettingIds (130 ints: 1, 2, 13, 26, ...), +0x58
  DefaultSettings (130 × 20 bytes: {owner byte, Id, type byte, value, value2}; Id 1 = 3, vibration on), +0x70
  ProfileMappings (130, {Id, name index, ...}).
- The live objects (Transient): WarProfileSettings 0x43611F00, UIDataProvider_OnlineProfileSettings 0x43611F80,
  UIDataStore_OnlinePlayerData 0x44465B80 (in the GameViewportClient's data store client).
- So a "Gyro" row = a new profile setting (an Id in the three arrays of the live WarProfileSettings, or an existing
  unused one) + a 6th UIOptionButton in panelSafeRegion whose DataSource names it, placed and linked for navigation.

## The engine functions for a new menu row (TU5, 2026-11-22)

The image's native table (out/renut_image.bin): pairs {UTF-16 name "int<Class>exec<Function>", exec function}, e.g.
at 0x82F9B548; 1,155 of them extracted to out/pc_ref/natives_tu5.txt. Numbered natives (new, ...) are not in it.

- StaticConstructObject: sub_822C7950 (r3 class, r4 outer, r5 FName as 8 bytes, r6 flags, r7 template, r8 error
  device, r9 -1 = INVALID_OBJECT subobject root, r10 instancing graph 0), read from the 360's own native
  Object.Clone (execClone 0x82328C98, not in the PC's Core.u): it builds an object of the template's class with the
  template's values; a null outer becomes the word at 0x82FCDD8C.
- UIScreenObject: execInsertChild 0x822790A0 calls the vtable's +216 (r3 this, r4 child, r5 index, r6
  bRenameExisting); execRebuildNavigationLinks 0x82279878 calls +220; execSetPosition 0x8227A9E8 calls sub_822DD128.
- UIObject: execSetDataStoreMarkup 0x8227B370, execSetDockTarget 0x8227AD18. CreateWidget is not native in this
  build.
- OnlineProfileSettings natives: execGetProfileSettingValueId 0x822B1A80, execSetProfileSettingValueId 0x822B1E18,
  execGetProfileSettingValueInt 0x822B1BB0, execSetProfileSettingValueInt 0x822B1F00, execGetProfileSettingId
  0x822B1050, execSetToDefaults 0x821D4388.
- A game-thread place to run this once per frame: FEngineLoop::Tick, sub_8222A6E0 (COGBox's override), not hooked
  here yet. GMalloc is the word at 0x82FCDE14 (gears_nav_fixup.cpp).
- The scene in use is a Transient copy of GOWMenus_FrontEnd's ControllerSettings, made when the menu opens: the row
  has to be added to that copy each time (or to the template before it is copied).

## The Gyro row, where it stands (2026-11-23 00:10, U19)

Working (gears_menu_gyro_row_test, gears_ue3_probe.cpp, the FEngineLoop::Tick hook sub_8222A6E0 after
`py tools/direct_calls.py --redo`): every opening of the controller menu gets a copy of the package's lblVibration (text
GIROSCOPIO, top docked to lblTriggers' bottom) in buttonPanels and a copy of the package's butVibration (dock targets
remapped to the open menu's widgets, top docked to the new label) in panelSafeRegion, with InsertChild; forced
navigation Gatillos -> Giroscopio -> Invertir eje Y; the scene's RebuildNavigationLinks. Aligned and selectable.
InsertChild refuses a child with an owner (its vtable +264 returns Owner +0x118 or OwnerScene +0x11C): clear both.

Not yet:
- The dark box is panelSafeRegion's "UIImage" (302 253 968 446), docked left/top/bottom to buttonPanels and right to
  butTriggers: its bottom follows buttonPanels, which does not regrow; dock its bottom (+0x178) to the new label.
- The description: StaticConstructObject does not instance the copy's subobjects (0 found: the copy shares the
  template's focus states and sequences), so nothing writes the description; the search for the description label
  (UILabels named lbl*/but* with a long text) found none: look among the scene's other objects.
- The row's value is still the vibration's profile setting: it needs its own setting and gears_gyro_aiming.

## The Gyro row, done (2026-11-23, U45)

On by default (gears_menu_gyro_row, Gears/Input; gears_ue3_probe.cpp). Each opening of the controller menu, from the
front end or the pause menu, gets a GIROSCOPIO row below Gatillos: the user's tests (U39 on) and 145 openings in one
log without a crash; it shows from the menu's first frame (the user's videos: 39 openings of 40).

- Its own profile setting (Id 7001, values Desactivado/Activado) and array provider; the row's markup names it. The
  value shown (+0x280) is read every frame: a change (the user's) sets the gyro at once (g_gyro_menu_mode,
  gears_gyro.cpp), the profile's entry, and the toml a second later (gears_gyro_aiming, written before the first
  [table]: appended at the end it fell into [input_p2]).
- Seen at once: the menu is opened by duplicating its template (each object built from its class's archetype, so a
  test on StaticConstructObject's template never matches); the copies keep their names, so the StaticConstructObject
  hook (sub_822C7950) flags a new Transient butVibration and the row is built at the end of that frame (the scan
  every sixth frame showed the menu without it for 1 to 7 frames).
- One row per copy of the menu: reopening can leave the previous copy alive until the collector runs; the row, its
  label and the description are taken from the same scene (OwnerScene +0x11C), never mixed.
- The crashes (U31 to U38, the collector reading freed memory, sub_82443D48 / sub_822BB3D0): closing the menu marks its
  objects and the collector purges them even while referenced; ours (made by StaticConstructObject) were not marked,
  and the template's Kismet events (EnteredStateEvent / LeftStateEvent +E8, +EC, +44 in butVibration's UISequence in
  GOWMenus_FrontEnd) kept the row alive while its panel was purged. At the closing frame: first every reference from
  the package's objects to the closed menu's objects is cleared (ForgetReferences: an exact match against that menu's
  objects), then the flags closing set on the menu's own butVibration are given to the row, the label and their
  subobjects (MarkLikeSibling), and they go with the menu. In that order: marked first, the row was purged before the
  references were cleared (U38).
- Dead ends: a scan for the row's address in all memory (U35: it cleared level data that happened to match), copies
  of the template's subobjects (U33: the copy already had its own), new event sequences (U36: none found).

## renut_nx_ultimate_base ports 251-386 (2026-11-27, B4)

Merged from the base (3f93050d..866b3dc8, without pgo-inplace and Katamari's own files). On the console: title, menus
and the campaign's first cinematic at 30 fps and 1280x720.

- Command stage (port 251): the render thread records into a proxy that another thread replays, so a direct
  plume::Deko3D* call on the command list aborts deko3d (diagAbortWithResult 2345-0102 at boot, B1). Gears' occlusion
  queries (hooks/state.cpp, OcclusionReportLocked) go through record::ReportCounter.
- Core 3: the command stage and the cache helper at 0x3B at most (banjo_deko3d_command_stage_priority clamped in
  Worker(); the helper's 0x2F made 0x3B). No global guard: the audio threads already there at 0x2B-0x2D stay as they
  were.
- Dynamic resolution off in both modes (banjo_renut_dynamic_resolution_docked now false by default, and the
  handheld/docked keys in gears_switch_defaults.toml).
- Gears' fp10 view decode renamed gears_view_fp10_decode_ps (the base brought asura-nx's view_fp10_decode_ps);
  REX_SWITCH_TOML_NAME is "gears.toml".
- The grey picture (B2, B3): every shader drew with stale float constants. Two of the base's new delta paths read the
  constants from the device view in Katamari's layout, which leaves Gears' float constants out:
  ssasr_renut_host50's marked deltas (MarkedDelta: ChangedGroups and the group copies) and deadpool_delta_copies'
  group copies in CaptureDelta. Both now read the live device through Gears' offset, as the narrow deferred capture
  does. Found by halving the new default-on render keys in the SD's gears.toml (35 keys, five rounds).
- Still reading the view: StageChunks (the submit worker's staging), off in Gears (ssasr_submit_worker = false); give
  it the live device before turning that key on.

## Movies in H.265 (2026-11-28, B12)

Chansey's media-compression guide (base docs/media-compression.md, "RAD Bink 1") applied to the 14 Bink 1 movies
(WarGame/Movies/*.bik, 'BIKi', 1280x720): 1,023 MB of .bik become 263 MB of NAME.bik.hevc stand-ins (RXSFDH01). On
the console the logos and the title movie play as before.

- tools/gears_bik_hevc_pack.py makes a stand-in from a .bik (libx265, 22 % of the Bink video's bitrate, at least
  300 kbit/s, no B frames, a keyframe every 120 frames, an AUD before each frame); --check rebuilds what the game
  reads and compares it with the original outside the video data.
- app/src/gears/gears_bink_hevc.cpp hooks Bink's frame decode (sub_82EB2B30, called by BinkDoFrame, sub_82EABCE8):
  a tagged frame is decoded on NVDEC (nxvideo) into BINKFRAMEBUFFERS' set FrameNum ^ 1 (Y; U into cB, V into cR);
  an untagged one (an original .bik) goes to Bink. Keys: gears_hevc_movies, gears_hevc_decode_priority (0x2C, never on
  core 3). Run tools/direct_calls.py --redo after adding the hook, or the generated code calls __imp__ directly.
- A NAME.bik on the card wins over NAME.bik.hevc: the originals have to go (here renamed NAME.bik.orig).
