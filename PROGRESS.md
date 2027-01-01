# Simple Haas - progress notes

- 2026-11-30: v1.0.0 project created at ~/workspace/vst-simple-haas/
  - Vendor keiso, manufacturer Keis, plugin code Haas, JUCE 8.0.10
  - CMAKE_OSX_DEPLOYMENT_TARGET 10.13 in CMakeLists (before project()) and in workflow configure step; runner macos-15; workflow .github/workflows/build-mac.yml with vtool minos check (fail if x86_64 > 10.13 or arm64 > 11.0), artifact name SimpleHaas-macOS
  - Spec: Delay 0.00-40.00 ms (default 12.00), Side L/R Delay (default R), Delay Level -60..0 dB (default 0), Output -24..+12 dB, bypass ~40 ms crossfade (DSP always runs), Mode presets Subtle 8ms/R/-3dB, Vocal Wide 13ms/R/0dB, Guitar Wide 18ms/R/0dB, Extreme 28ms/R/0dB (lastMode pattern, not applied on state load), Mono Check bool ((L+R)*0.5 to both, ~30 ms crossfade), latency reported 0, tail 0.040 s
  - DSP: juce::dsp::DelayLine with Lagrange3rd interpolation + per-sample smoothed delay time; mono-in feeds both outputs
  - Editor 520x360, version label from ProjectInfo::versionString (CMake project VERSION)
- Linux build: SUCCESS (Release). Artefacts: build/SimpleHaas_artefacts/Release/VST3/Simple Haas.vst3 and .../Standalone/Simple Haas
  - Local build note: this VM lacked X11 dev headers (Xrandr.h/Xinerama.h/Xcursor.h); worked around by extracting the .deb headers to /tmp/xrandr-dev/usr/include and setting CPLUS_INCLUDE_PATH/C_INCLUDE_PATH for configure+build. Not needed on macOS runner.
  - One fix during build: DelayLineInterpolationTypes::Lagrange3 -> Lagrange3rd (JUCE 8.0.10 name)
- GitHub: BLOCKED at first (`/opt/hatch/bin/github status` = auth_status not_connected; `gh auth status` = not logged in), so the repo was created via the signed-in browser instead. Repo keiso2026/simple-haas-plugin (Public) created 2026-11-30T05:22:45Z, 7 commits, main branch.
  - Mac build: SUCCESS — Actions run #1 (https://github.com/keiso2026/simple-haas-plugin/actions/runs/46360411802), triggered 2026-11-30 05:33 UTC by push of f431daf, total duration 4m 49s, status Success. Artifact **SimpleHaas-macOS, 12.1 MB** (sha256:aa924718ec8ce396f0b11bc1ab8f3e52ec8db19e017978a56f3b26b8eb0338dd). Verified by a public-page read on 2026-11-30 06:10 UTC.
  - minos: the workflow's vtool check step fails the run if Intel > 10.13 or arm64 > 11.0, and the run succeeded, so minos is within the 10.13 / 11.0 limits. Exact vtool numbers were not visible in the fetched run-page text; confirm from the job log before quoting exact figures.
  - Ready-to-upload zip: ~/workspace/vst-simple-haas/simple-haas-plugin.zip (11 files: CMakeLists.txt, README.md, .gitignore, Source/*, .github/workflows/build-mac.yml)
  - Next step: report the artifact to the user (download + install + xattr steps, same as previous plugins) and wait for their DAW check.
- DAW check by user: not yet (Mac build now ready; report the artifact + install steps, then wait for the user's check).
- 2026-11-30: User confirmed DAW check: Delay/Side, Mono Check, ON/OFF all probably fine.
- 2026-11-30: User request for NEXT build (all plugins): remove developer name from GUI title ("Simple Haas - keiso" -> "Simple Haas"). GUI display only; manufacturer metadata unchanged. No rebuild solely for this.
- 2026-12-01: Detailed Actions log received: minos values were BLANK for all binaries/architectures (vtool -show-build output had no minos line, awk extracted nothing), so the minos check passed vacuously. minos is NOT verified. Fix the check step before relying on it in a future build (inspect actual vtool output format). User's DAW check on macOS 10.15 passed, so the plugin does run there.

- 2026-12-02: LICENSE (AGPL-3.0) をプロジェクトルートに追加し、README にライセンス節を追加（ローカル）。GitHub へのプッシュは GitHub コネクタ未接続のためブラウザ経由で別途実施予定。
- 2026-12-02: LICENSE (AGPL-3.0) and README licence section pushed to GitHub (commit 'Add AGPL-3.0 LICENSE and licence section'); verified on the repo page.

## Pending for next update (recorded 2026-12-11, user request)
- README install section: Automator folder-action explanation added
  locally (auto-remove quarantine on copy into VST3/Components).
  Include README.md in the next GitHub upload/build; no standalone
  rebuild or upload for this alone.

- 保留（2026-12-29）：プリセット変更表示（パラメーターを変更したらプリセット名の後ろに * を付ける。Output/Master等プリセット対象外は除く）を次回更新時に折り込む。単独ビルドはしない。

## 2026-12-31: Rename to ReviDelay HS, v1.1.0 (local only, not yet uploaded/built on Mac)
- User decided to rename Simple Haas -> **ReviDelay HS**. Local folder stays ~/workspace/vst-simple-haas/.
- Changes: CMake PRODUCT_NAME "ReviDelay HS" (bundles become `ReviDelay HS.vst3` / `ReviDelay HS.component`, space included), project VERSION 1.0.0 -> 1.1.0, GUI title "Simple Haas - keiso" -> "ReviDelay HS" (plugin name only, folds in the 2026-11-30 pending UI-title rule), source comment updated, README renamed throughout (xattr real paths updated, old-file deletion note for `Simple Haas.vst3` / `Simple Haas.component` added, v1.1.0 history entry added; the Automator folder-action section added locally on 2026-12-11 is kept and goes up with this upload).
- Compatibility kept: PLUGIN_CODE Haas, manufacturer Keis, BUNDLE_ID com.keiso.simplehaas, all parameter IDs, state format, internal class names and CMake target name unchanged. Existing DAW projects should load with only the name changed.
- Workflow: replaced with the current template workflow (~/workspace/vst-template/.github/workflows/build-mac.yml) with the project name substituted: runner macos-15 -> macos-26-intel (folds in the 2026-12-29 pending runner switch), artifact/zip renamed SimpleHaas-macOS -> ReviDelayHS-macOS, and the minos check is now the template version (vtool + otool fallbacks for LC_BUILD_VERSION / LC_VERSION_MIN_MACOSX, fails if the value is empty/unreadable or Intel > 10.13 / arm64 > 11.0) - this fixes the vacuous blank-minos pass from v1.0.0. YAML verified to parse.
- Added Tools/CaptureMain.cpp + SIMPLEHAAS_BUILD_CAPTURE CMake option (default OFF, template pattern) since this older project had no capture tool.
- Linux build: SUCCESS (Release, VST3 + Standalone + capture; artefacts `ReviDelay HS.vst3` and Standalone `ReviDelay HS`). X11 dev headers are now installed on this VM, so the old /tmp/xrandr-dev workaround was not needed. Note: --parallel 4 OOM-killed cc1plus; --parallel 2 succeeded.
- UI capture rendered to ui-capture.png and visually checked: title "ReviDelay HS", version v1.1.0 bottom-right, no overflow / overlap / clipped labels.
- Real-name grep over public text (CMakeLists, README, PROGRESS, Source, Tools, workflow, LICENSE): 0 hits.
- Still pending at that point: preset "*" display (2026-12-29 memo above) - implemented later the same day, see the next entry.
- NOT done yet: GitHub repo rename (simple-haas-plugin -> revidelay-hs-plugin), upload, and Mac build. Awaiting the user's review of ui-capture.png first.

## 2026-12-31 / 2027-01-01: Preset-modified " *" implemented in v1.1.0 (local only)
- User asked to include the preset " *" in this rename round (was pending from 2026-12-29; that pending item is now cleared).
- Processor: one shared mode-preset table (Delay/Side/Delay Level for Subtle/Vocal Wide/Guitar Wide/Extreme) used both by applyModePresetIfChanged() and by the new currentModeSettingsModified() comparison (normalised space, tolerance 1e-4; Output/Mono Check/Bypass never compared). requestModeReapply(index) with an atomic pending index consumed in applyModePresetIfChanged() (template pattern); state load still never overwrites restored values, and a restored mismatch correctly shows " *".
- Editor: Mode ComboBox + attachment replaced by ModeMenuButton (plain juce::Button, combo-box look, template PresetMenuButton pattern - NOT a ComboBox showPopup override) + the editor's own PopupMenu (plain names, current mode ticked, dismiss = no change). Re-selecting the same mode re-applies its preset and clears the " *". Display text ("Vocal Wide *") refreshed from the existing 10 Hz timer; menu items stay plain. Side stays a ComboBox; layout/bounds unchanged. Public test hooks: openModeMenu/handleModeMenuResult/applyModeMenuChoice/refreshModeDisplay/getModeDisplayText/getModeMenuOpenCount/setModeMenuPresenter.
- Note: shipped defaults are unchanged (Mode = Vocal Wide, whose preset is 13 ms, but Delay default is 12 ms), so a fresh instance truthfully shows "Vocal Wide *" until the preset is applied by selecting the mode.
- Tests: added Test/TestMain.cpp + SIMPLEHAAS_BUILD_TESTS CMake option (default OFF, template pattern). Headless editor-sequence tests through the menu presenter hook: 30 checks, 0 failures - (a) select Vocal Wide applies 13 ms and clears " *", Delay edit adds " *", re-selecting the same mode restores 13 ms and clears it; (b) Output + Mono Check + ON edits add no " *"; (c) Side and Delay Level edits each add " *", returning them clears it; (d) menu opens repeatedly (dismiss changes nothing, then select Subtle applies 8 ms / -3 dB, switch back to Vocal Wide); (e) state save/restore with Delay 15 ms keeps 15 ms (not overwritten) and displays "Vocal Wide *". Menu tick and plain item text also checked.
- Linux build: SUCCESS (Release; VST3 + Standalone + capture + test, built target-by-target with --parallel 2 after a combined build OOM-killed a cc1plus under VM contention; X11 dev headers had to be reinstalled by the system replay before configure passed). No compiler warnings in our files.
- UI capture: deleted the old ui-capture.png and rendered a fresh one (hash changed) with the capture tool's new optional Delay argument set to 15 ms, so it shows "Vocal Wide *" with Delay 15.00 ms as proof; shipped defaults unchanged. Visually checked: no overflow / overlap / clipped labels, title "ReviDelay HS", v1.1.0 bottom-right.
- README: Mode/preset section now explains the " *" and re-selecting to restore; v1.1.0 history entry extended. Real-name grep over public text: 0 hits.
- NOT done yet: GitHub repo rename (simple-haas-plugin -> revidelay-hs-plugin), upload, and Mac build. Still awaiting the user's go-ahead after the capture review.

## 2027-01-01: Delay default 12 ms -> 13 ms (local only, pre-Mac-build)
- User chose to change the Delay parameter default from 12.00 ms to 13.00 ms before building, so a fresh instance matches the default Vocal Wide preset (13 ms / R / 0 dB) and shows no " *". This supersedes the "shipped defaults unchanged / fresh instance shows Vocal Wide *" note in the previous entry. Existing saved projects are unaffected (stored values win; no state migration).
- Changed: Source/PluginProcessor.cpp (parameter layout default 12.0f -> 13.0f), Source/PluginProcessor.h comment, README parameter table (初期値 13.00 ms) + v1.1.0 changelog bullet, Tools/CaptureMain.cpp comment, Test/TestMain.cpp fresh-instance checks (now assert Delay default 13 ms, not modified, display "Vocal Wide" without asterisk).
- Tests: 32 checks, 0 failures (was 30; the single fresh-instance asterisk check became three checks).
- Linux build: SUCCESS (Release, target-by-target --parallel 2: test, VST3 `ReviDelay HS.vst3`, capture, Standalone `ReviDelay HS`). Note: a runtime restart interrupted the first Standalone LTO link (0-byte artefact, removed and relinked) and the X11 dev headers (Xrandr/Xinerama/Xcursor) were temporarily missing again, so the old workaround was used: .deb headers extracted to /tmp/xrandr-dev with CPLUS_INCLUDE_PATH/C_INCLUDE_PATH. No new compiler warnings from this change (two pre-existing warnings remain: -Woverloaded-virtual on processBlock and -Wshadow in ModeMenuButton::setDisplayedText).
- UI capture: deleted the old ui-capture.png and rendered a fresh one WITHOUT the capture-time Delay override (true default state): Mode "Vocal Wide" with no asterisk, Delay 13.00 ms, title "ReviDelay HS", v1.1.0 bottom-right, no overflow / overlap / clipped labels. Hash changed.
- Pre-upload checks: real-name grep over README/PROGRESS/Source/Test/Tools/CMakeLists/workflow/LICENSE/.gitignore = 0 hits; trademark scan clean (only false-positive substring matches in test helper names; "Haas effect" is the approved generic term). Workflow YAML parses; runner macos-26-intel; artifact ReviDelayHS-macOS.
- NOT done yet: GitHub repo rename (simple-haas-plugin -> revidelay-hs-plugin), upload, and Mac build - parent does this via the browser next.
