# Building and checking F3dialog

## Runtime design

Fallout 4’s [record definitions in xEdit](https://github.com/TES5Edit/TES5Edit/blob/dev-4.1.5/Core/wbDefinitionsFO4.pas) distinguish the menu prompt (`RNAM`) from response text (`NAM1`). A player dialogue action in a scene (`SCEN`) has separate player and NPC topics (`DIAL`). A prompt like “Yes” can lead to many different responses.

[The native plugin](../src/plugin.cpp) uses the [F4SE branch pool](https://github.com/ianpatt/f4se/blob/master/f4se/PluginAPI.h) at one call to the game’s string assignment function. At this point the game has already chosen the player’s `INFO` for the slot. The plugin passes the preview to the original string function before the game expands quest aliases. It leaves the NPC response, conditions, challenge state and choice dispatch alone.

[The resolver](../src/dialogue.h) follows `DNAM` links and reads each `TESResponse` through the game’s localized text accessor in list order. It follows the current record even when the topic is randomized. It rejects groups, missing segments, long or cyclic chains and replies over 2,047 UTF-8 bytes. The [CommonLibF4 identifiers](https://github.com/libxse/commonlibf4/blob/main/include/RE/IDs.h) were used to locate the relevant functions. This build uses verified offsets for one executable and has no runtime Address Library dependency.

[The Scaleform callback](../src/scaleform.h) uses the menu’s existing controls. It reads the coordinates, word wrapping, width and background properties for all four rows before writing anything. If a property is missing, the callback leaves the menu untouched. If a write fails, it tries to restore previous values in reverse order. The original menu handles registration, button events, fades and speech challenges. The plugin loads no additional movies and holds no references to controls after the callback returns.

The layout starts with 52-unit spacing as a fallback. A Scaleform enterFrame listener measures each wrapped label and icon within the current movie. It stacks rows upward from a fixed bottom edge, aligns the button hit areas using each label’s local origin, centers icons using their measured widths and holder offsets, and skips writes when geometry is unchanged. The listener keeps a separate layout cache per menu. It ignores callbacks from replaced movies and skips resizing while choices fade or a button is held. After four visible updates it stops measuring text until new prompts arrive, the controls reappear or the input device changes. The plugin uses the existing holders’ Graphics objects to draw adjacent background segments. A slight overlap prevents seams. Each segment inherits the button fade, so the background disappears with the menu.

The release checks the input platform and first row alpha on each settled frame. A prompt revision, a change of platform or a fade on that row triggers a full check. All four rows must be ready before reflow. The Windows host counts 6,000 property reads and zero geometry measurements across 3,000 settled frames. The previous loop read four row alphas and the platform on each frame.

During opening the listener briefly hides the common parent with its visibility flag. The game retains control of opacity. The listener allows up to five opening frames for unchanged prompts and releases the mask after 20 nonempty frames even if a row never finishes fading.

## Linux build

Use Python 3.10+, GNU Make, Clang with a Windows x64 target, GNU ld with `i386pep` support, and the MinGW-w64 KERNEL32 and MSVCRT import libraries. Use a C++20 compiler for the resolver and Scaleform tests. The native plugin itself uses C++17. The build does not require game files.

```sh
make release
make test
```

The package is `dist/F3dialog-0.2.0.zip`. Set `MINGW_LIB` to the directory containing `libkernel32.a` and `libmsvcrt.a` if needed. Only the menu integration test uses [Haxe 4.3.7](https://github.com/HaxeFoundation/haxe/releases/tag/4.3.7). Set `HAXE` to its compiler path or unpack the Linux release under `build/haxe_*/`.

The default target builds the stripped release DLL with Clang `-Oz`, Windows unwind metadata and runtime compatibility checks. The archive contains only this DLL. The release excludes logging, marker-file checks and audit mode at compile time. `make diagnostics` builds a separate DLL under `build/diagnostics/` and never adds it to the archive.

### Integration tests

```sh
make test-host
npm install --prefix build --ignore-scripts --no-save @ruffle-rs/ruffle@0.8.0 playwright-core@1.66.1
make test-menu DATA="/path/to/Fallout 4/Data"
```

- `test-host` loads the release DLL under Wine in a synthetic Windows host using an isolated `build/wine` prefix. It exercises version rejection, the registered menu callback, conflicting hooks, the player slot, localized multi-part text, an unreadable response, a randomized preview and random variant retention over 3,000 frames, a branch change, a hidden opening frame and selection fallback.
- `test-menu` reads the installed dialogue menu and English fonts from `Fallout4 - Interface.ba2` into memory. It uses the property writes from the native Scaleform test to configure that menu in Ruffle under headless Chromium. Set `CHROMIUM` if the executable differs from `/usr/bin/chromium-browser`. It checks registration, slot mapping, wrapping, switching controller modes, mouse input, hiding and reopening. The sample replies come from the test fixture. The screenshot goes to `build/menu.png`.
- The plugin’s load checks and original call destinations were compared with the installed Steam 1.11.240 executable. The simulated host cannot establish how Scaleform renders in Fallout 4 or which recording plays.

## English data scan

Run `python3 tools/audit.py "/path/to/Fallout 4/Data"` against the original game directory. The script reads official masters and archived string tables directly. It inspects player voice filenames without extracting or playing audio. It ignores loose strings and all third-party plugins.

| Master | Player INFO candidates | Text resolved | Resolved random variants | Unresolved | Resolved with a matching voice filename |
| --- | ---: | ---: | ---: | ---: | ---: |
| Fallout4 | 12,038 | 12,033 | 1,377 | 5 | 12,029 |
| DLCRobot | 336 | 333 | 42 | 3 | 333 |
| DLCCoast | 1,962 | 1,769 | 92 | 193 | 1,768 |
| DLCworkshop03 | 147 | 105 | 0 | 42 | 105 |
| DLCNukaWorld | 1,351 | 1,113 | 43 | 238 | 1,113 |
| **Total** | **15,834** | **15,353** | **1,554** | **481** | **15,348** |

Resolved random variants are a subset of resolved text. The diagnostic build logs these as `variant-preview`. Version 0.1.8 tracks the FormID of each successfully previewed random player INFO. The two player preview paths and the player confirmation path each call the original lookup once. If the result changes within the same action, scene, target and slot, the plugin looks up the saved FormID again. Both records must still be random player variants with the same parent topic. Confirmation and new menus clear the saved page. The plugin does not rerun individual conditions on the saved variant, so test quests where eligibility changes mid-menu.

The count includes only topics referenced by player dialogue actions (type 3). NPC response actions (type 5) reuse the same field names. The other two workshop masters yielded no candidates. Each master is scanned separately, so cross-file overrides, dialogue subtypes and quest conditions can affect live coverage. A matching filename requires a player voice file for each response segment in at least one voice. This measure cannot establish spoken accuracy or the percentage of choices a player sees.

## Startup diagnostics

**Use the diagnostic DLL for all logging and comparison steps below.** Build it with `make diagnostics` and install `build/diagnostics/F3dialog.dll` as a temporary override of `F4SE/Plugins/F3dialog.dll` in an MO2 test profile. Disable the override after testing. The release DLL ignores marker files.

For a crash during dialogue, create an empty `F4SE/Plugins/F3dialog.debug` inside the installed mod and relaunch through F4SE. The plugin appends events, slots and FormIDs to `F3dialog.log` in the game's working directory. Debug mode omits dialogue text. `preview-held` and `variant-held` mark a reused preview and a preserved choice at confirmation. `selected` records the returned FormID. Remove the marker after testing.

- `active-0.2.0` marks the current build loading. Start here when reviewing a log that includes previous test runs.
- `layout-start` means the plugin recognized the first dialogue control. `layout-ready` means Scaleform accepted all requested property changes. `panel-ready` means Scaleform also accepted the background drawing calls. If drawing is unavailable the existing text backgrounds remain.
- `panel-watching` means the menu accepted the sizing listener. `rows-sized` confirms the first successful layout using measured text and icons. If sizing is unavailable, the fixed fallback uses the PC arrow widths for alignment. The debug log records the Scaleform callback type as `listener-type` and reports a failed registration as `listener-failed`.
- `rows-visible` marks a layout update. `rows-settled` marks the end of the sizing window. `rows-hidden` marks a fade or unavailable row. Their last column counts prompt updates, not elapsed time. `rows-skipped` indicates that the last measurement failed.
- `original-menu` means the list setup was skipped or failed. The stock wheel should remain available.
- `prompt-start` and `prompt-ready` bracket each prompt update. `unreadable-response` means an access violation during lookup triggered the stock prompt fallback.

## In-game comparison

1. Start with a clean test profile and a save before opening the door to the Vault-Tec representative. Leave FDI and other dialogue replacements disabled.
2. Create an empty `F4SE/Plugins/F3dialog.audit` inside the mod to leave the original wheel, prompt text and random selection intact. To test the list, replace that marker with `F3dialog.trace`. Both comparison modes record dialogue text and log the selected record. Restart the game between modes. Logging is off when all three markers are absent.
3. The plugin appends to `F3dialog.log` in the game’s working directory. Look for the preview’s zero-based slot, runtime FormID and text. Compare the same slot’s `selected` ID after choosing it. A mismatch points to a changed record. If the IDs agree, listen for differences between the recording and the preview. The selected ID alone cannot prove that the line played.
4. Reload for each reply. Check both voices, long lines, controller and mouse input, a speech check, a random prompt, a shared response and a DLC scene. Verify that the original and replacement menus lead to the same branches.
5. Remove the marker files after testing. Keep logs local since they contain dialogue. For bug reports include the runtime, quest, slot, IDs, voice and language.

## Checking repeated options

Compare the four slot IDs in the last two groups of `prompt-ready` events. The debug log reports the records supplied by Fallout 4 when building each menu. It does not identify the chosen reply. Consecutive groups can also represent multiple passes for one menu.

For example, in the stock Codsworth recruitment scene (`COMCodsworthPickUpScene`, 000FD101), the question’s seven NPC response records in topic 000FBD69 all point back to the same scene at `Loop01`. The later type 5 action supplies NPC responses. Only one type 3 action supplies player choices. A repeated list after that question is expected.

The Wine host test submits two sets of four distinct player records with identical short prompts to one listener. The menu fixture selects the question, hides the original list, replaces all four choices in the same movie, verifies each new caption and tests mouse selection. These fixtures test the plugin and menu separately. They cannot simulate every live quest condition.
