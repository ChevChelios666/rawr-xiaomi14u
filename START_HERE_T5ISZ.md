# 00 START HERE — Xiaomi 14 Ultra Camera Lab / RAWR T5ISZ (5× ISZ)

**Updated:** 2026-11-29. **Project:** Xiaomi 14 Ultra (aurora, Global HyperOS), Camera ID5.  
**Current branch:** `lab/t5isz-compact-preview-20261129`  
**Draft PR:** https://github.com/ChevChelios666/rawr-xiaomi14u/pull/1  
**Status:** Experimental preview patch authored; **NOT compiled into a verified APK**; no new phone test yet. Do not merge into `main`.

This is the **single continuation point** for the RAWR 5× ISZ effort. The source branch and this file are separate from working RAWR lenses, GalleryFix, DCG4 and stock camera.

## Goal

Implement a correct **5× ISZ preview** from the anomalous compact RAW payload without claiming false 50MP Bayer. After preview works, handle DNG separately with valid CFA/metadata. Do not repeat known-failed FullRes 5× tests.

## Confirmed by device logs/pixels

- **ModeCam ISZ5 batch (2026-11-28):** ID5 + `xiaomi.remosaic.enabled=byte(1)` + RAW request 8192×6144. `current_mode` switched 1→16; measured **~1.98× central FoV crop**. Actual image samples / saved DNG = **4096×3072 (~12.6MP)**, packed in the first quarter of a nominal RAW50-sized buffer. **Not real full-resolution Bayer.**
- **ModeCam FullRes five-case batch:** variants B/C/E (remosaic / quadcfa / opmode 0x900D) did not produce complete 8192×6144 Bayer. Changing companion to YUV crashed Qualcomm camera provider (`SIGSEGV` in Preview_0); do not repeat unchanged.
- **RAWR diagnostics** `RAWR_diagnostics_20261128_160923.zip`: T5ISZ profile opened Camera ID5; RAW16 reader 8192×6144 and request `xiaomi.remosaic.enabled=1` present. GPU AHB direct preview had a **zero-valued central 64×64 sample**. **RAWR `current_mode=16` and its actual AHB packed layout remain unverified**: there is no independent full buffer dump in this archive.
- A **synthetic offline test** validates the expected linear first-quarter mapping 8192×6144 → 4096×3072 pixel-exactly. This is *not* device proof.

## Experimental code

Draft PR #1 modifies only five realtime camera C++ files: `RealtimePipeline`, `FrameSubmitCoordinator` and `RawCpuUploadPool` (headers/sources). Intended path:

1. **Guard** exact `cameraId="5"`, `lensId="T5ISZ"`, RAW16 8192×6144, CFA block 1.
2. Set virtual preview dimensions to **4096×3072**, leave physical reader at 8192×6144.
3. Copy presumed first-quarter linear packed RAW16 samples through GPU-owned R16 texture, rather than sampling zero-filled nominal full-size image.
4. Do **not** claim this fixes DNG/capture/50MP, colors, autofocus or ISZ validity; they require on-device verification.

**Branch only.** Working lenses, production `main`, GalleryFix and previous APK are not modified by this PR.

## Latest CI status (2026-11-29)

**BUILD VERIFIED:** Both checks on PR merge commit `cddbe569750a01f2c6dd6eb7dba29518931497cf` succeeded:
- Run [46281140358](https://github.com/ChevChelios666/rawr-xiaomi14u/actions/runs/46281140358): `:app:testDebugUnitTest` green, `configureCMakeDebug[arm64-v8a]`, `buildCMakeDebug[arm64-v8a]`, `mergeDebugNativeLibs`, `packageDebug`, and `assembleDebug` green.
- Run [46281140316](https://github.com/ChevChelios666/rawr-xiaomi14u/actions/runs/46281140316): standalone assemble green; Android APK uploaded.
- APK from separate CI artifact ID `15317673989`: `app-debug.apk`, SHA256 `34e02ad20c85212693092874a1fddf22673b1be8e98117e70ae12f1a2cc29b2e`. Package `com.rawr.camera.x14u`, APK Signature Scheme v2 block present and native `X14U_ISZ5_VIRTUAL_GEOMETRY`/`X14U_ISZ5_COMPACT_COPY` markers in librawrcam_native.so.
- **Important:** Two earlier CI attempts had test failures due to Robolectric Maven download IO, not proven C++ failure. Current run is green. On-device preview, AF, Bayer/CFA, AHB compact mapping and DNG are **UNVERIFIED**.

**Next phone test:** one controlled 5× baseline vs T5ISZ in the separate `com.rawr.camera.x14u` APK, with automated logcat and `run-as` private diagnostic collection. Do not shoot a DNG yet; this patch is preview-only. `T5ISZ` profile needs to exist in this separate lab app (settings do not transfer automatically). Maintain a backup of any previously installed x14u lab APK; never uninstall or clear data.

## Next steps (one at a time)

- [ ] **P0 — Make build verifiable.** Audit CI native compile/NDK; resolve or isolate dependency-download failure without marking tests green artificially. Produce a debug APK only after a clean actual assemble/build. Keep a known-good APK and rollback path.
- [ ] **P1 — Guard and log real RAW AHB layout.** Confirm actual pixel occupancy/stride/format in RAWR (the ModeCam layout is currently only a transferable hypothesis). Do not assume `current_mode=16` from key-application logs.
- [ ] **P2 — ONE controlled RAWR test** with baseline 5× versus T5ISZ and automatic log collection: GPU center/nonzero occupancy, independent sensor mode, FoV crop, AF, CFA/colors, crash state. No repetitive manual test matrix.
- [ ] **P3 — If preview passes:** implement explicit 4096×3072 DNG metadata/content path and validate with pixels before presenting as useful ISZ photo.

## Safety / development conventions

- No root, unlock, system/vendor patch, or changes to original working lenses.
- Keep `current_mode`, session opmode, `EnableInsensorZoom`, request vendor key and stream use case conceptually separate.
- Reader construction or a DNG filename **never** constitutes proof of valid FullRes Bayer.
- Stop after HAL crash; preserve diagnostic ZIP, do not immediately retest.
- All future commits should be made in a separate experiment branch, reviewed, and only merged after on-device PASS.

## Resume in another chat

> Продовжуємо **X14U T5ISZ** з `START_HERE_T5ISZ.md` в GitHub (branch `lab/t5isz-compact-preview-20261129`, draft PR #1). Перший крок — CI native build audit (run 46273121075, Robolectric fetch issue), після нього одна серія тестів, без чіпання робочого RAWR.



## 2026-12-02 — V3 experiment (supersedes stale CI/resume instructions above)
Device log from `RAWR_diagnostics_20261202_133158.zip`: T5ISZ activates virtual geometry but `SessionSurfaces.cpp` rejects physical/virtual size mismatch before camera opens. Preserve exact same profile for the next test; do not reinstall or re-import another configuration before CI passes.
ModeCam original `Probe.java` (`packedSize`, `pattern`, `holdFrame`) recovered and inspected. V3 separates reader/renderer dimensions only for the existing exact guard, validates a ModeCam-like first-quarter layout using CPU when accessible or one sparse GPU readback after fence retirement. A GPU preview before readback is experimental, not proof. A nonzero sampled tail rejects subsequent compact preview. The heuristic CFA ratio is scene-dependent (quad2/mixed possible) and does NOT certify Bayer. Host tests use synthetic rows. Capture/video guarded while compact mode active. ModeCam's Java still-capture route differs from RAWR's NDK repeating still-template route; not silently changed in this iteration. Actual mode16, CFA, FoV, AF, GPU layout and DNG remain unverified. CI and phone testing pending; no merge to main.
