# Building and checking F3dialog

## Runtime design

Fallout 4’s [record definitions in xEdit](https://github.com/TES5Edit/TES5Edit/blob/dev-4.1.5/Core/wbDefinitionsFO4.pas) distinguish the menu prompt (`RNAM`) from response text (`NAM1`). A player dialogue action in a scene (`SCEN`) has separate player and NPC topics (`DIAL`). A prompt like “Yes” can lead to many different responses.

[The native plugin](../src/plugin.cpp) uses the [F4SE branch pool](https://github.com/ianpatt/f4se/blob/master/f4se/PluginAPI.h) at one call to the game’s string assignment function. At this point the game has already chosen the player’s `INFO` for the slot. The plugin passes the preview to the original string function before the game expands quest aliases. It leaves the NPC response, conditions, challenge state and choice dispatch alone.

[The resolver](../src/dialogue.h) follows `DNAM` links and reads each `TESResponse` through the game’s localized text accessor in list order. It follows the current record even when the topic is randomized. It rejects groups, missing segments, long or cyclic chains and replies over 2,047 UTF-8 bytes. The [CommonLibF4 identifiers](https://github.com/libxse/commonlibf4/blob/main/include/RE/IDs.h) were used to locate the relevant functions. This build uses verified offsets for one executable and has no runtime Address Library dependency.

## Native HUD

[The Scaleform callback](../src/scaleform.h) recognises DialogueMenu by its four button hints. On the first fade it loads the installed `Workshop_CaravanMenu.swf` and `HUDMenu.swf` off stage. Both child domains inherit DialogueMenu’s platform events. It moves `CaravanList_mc` into a `Shared.AS3.BSUIComponent` from DialogueMenu, then mounts the name field and selection indicator from each of four QuickContainer rows inside the scrolling entries. It restores the wheel if either source fails to load or a required clip is missing. The component draws vertical brackets with a two-unit stroke and ten-unit corners. The list sits 12 movie units inside each side and 7 units inside the top and bottom, including the outer edge of the stroke. The bottom edge sits at y = 180 in FadeHolder coordinates. While the list is visible, the collapsed wheel artwork sits inside the list so its origin cannot extend the shaded area. The scene stays in focus.

The [original workshop screen](https://github.com/momusdigital/f4_decomp/blob/3a69ff05057d20471ef0bd81cc7dba98ae47e6a1/src/f4staging/f4blk_140c00000_0_f4.cpp#L217-L234) sets up its HUD filters in C++. Moving the Flash clips leaves those filters behind. Fallout [registers the four dialogue buttons](https://github.com/momusdigital/f4_decomp/blob/3a69ff05057d20471ef0bd81cc7dba98ae47e6a1/src/f4staging/f4blk_141260000_b_o2.cpp#L232-L246) and [skips invisible or transparent controls](https://github.com/momusdigital/f4_decomp/blob/3a69ff05057d20471ef0bd81cc7dba98ae47e6a1/src/f4staging/f4blk_1420f0000_1_f2.cpp#L110-L129). The adapter asks for [native shading](https://github.com/momusdigital/f4_decomp/blob/3a69ff05057d20471ef0bd81cc7dba98ae47e6a1/src/f4staging/f4blk_1420f0000_1_f4.cpp#L901-L907) on `Question` during movie initialisation. While choices are up it attaches the list to that button, collapses the old artwork and keeps the outer button at full alpha. Between pages it detaches the list and restores the artwork so the hidden rows cannot affect the selected reply’s bounds.

These references describe [1.10.163](https://github.com/momusdigital/f4_decomp#fallout-4-decompilation). The supported 1.11.240 runtime also reads `bUseShadedBackground` during shader target creation. All four rows share the question button’s colour region. The game can dim that button independently of the player’s HUD settings.

[MCM reads a native clip’s colour transform](https://github.com/Neanka/MCM_0.1_AS3/blob/be8ff94d6cbac4af1a3aa42377ad1cfc51bf9571/mcm/MCM_Main.as#L98-L101) and [applies its tint to its controls](https://github.com/Neanka/MCM_0.1_AS3/blob/be8ff94d6cbac4af1a3aa42377ad1cfc51bf9571/mcm/MCM_Main.as#L143-L154). This plugin uses the same technique within DialogueMenu. It takes only the RGB multipliers from `SpeechChallengeAnim_mc`, which the game registers at full brightness. It keeps the destination’s alpha and offsets. MCM is never loaded by the plugin.

When a page opens, the plugin compares the four original button tints to the full HUD colour. A [dimmed button](https://github.com/momusdigital/f4_decomp/blob/3a69ff05057d20471ef0bd81cc7dba98ae47e6a1/src/f4staging/f4blk_141260000_b_o2.cpp#L454-L475) uses 40% of the normal RGB values. The list shows used replies at 65% brightness. Hovering over a used reply still gives it a full-brightness highlight.

When Fallout gives a reply a distinct colour for a speech check, the list copies it from that button. When highlighted, the text turns black and the bar keeps the check colour through the confirmation fade. On these pages the plugin sets the active parent control to white and tints each row separately so a green HUD can display a red check. The brackets and ordinary replies still follow the HUD colour. The plugin clears the row and bracket tints before it reuses the list.

The plugin checks the colour on each page, again on the next frame, then every 15 frames while the list is visible. If the source is unavailable the menu still works with its existing tint. On hide, it restores the previous colour only if the button still has the RGB it applied. This lets the game take over for a new prompt or speech check.

Fallout draws the [shaded background](https://github.com/momusdigital/f4_decomp/blob/3a69ff05057d20471ef0bd81cc7dba98ae47e6a1/src/f4staging/f4blk_1420f0000_2_o2.cpp#L243-L257) separately from the text. Changing the button’s alpha can darken the panel before the game blends it with the world. [HUDMenu selects the HUD screen model](https://github.com/momusdigital/f4_decomp/blob/3a69ff05057d20471ef0bd81cc7dba98ae47e6a1/src/f4staging/f4blk_141270000_8_f4.cpp#L478-L492) before loading its movie. Its [renderer applies HUD opacity](https://github.com/momusdigital/f4_decomp/blob/3a69ff05057d20471ef0bd81cc7dba98ae47e6a1/src/f4staging/f4blk_140ae0000_8_o2.cpp#L380-L411) when drawing the layer.

On 1.11.240, DialogueMenu inherits the flat screen model. The plugin intercepts only its call to the base constructor. It runs that constructor first, then uses Fallout’s fixed-string assignment to select the HUD screen model. This affects the entire dialogue movie, including speech challenge animations. The game handles slider changes. The only opacity animation the list copies is the chosen button’s own fade.

If the call or either model lookup differs on disk, the HUD model is missing or another mod has already selected a custom renderer, the plugin leaves the renderer alone. The list can still work, but the HUD slider may have no effect on that layer.

The loot menu’s `ItemName_tf` supplies the centred `$MAIN_Font` at size 20. The scrolling entry controls `SelectionIndicator_mc` and text wrapping, so hovering cannot reset a long reply to the width of the inventory column. DialogueMenu uppercases both the button data and the label. [Captions](../src/captions.h) keeps a copy of the four original previews and checks each against the visible label with a case-insensitive Unicode comparison. If the game expands a quest alias or the label differs, the final game text wins and may still be uppercase. No case is guessed.

The DLL stores the common parts of Scaleform paths once. At registration the plugin builds the full paths for the menu and its four buttons, then reuses them on each frame. Each entry contains only the escaped caption. Switching input devices leaves the list intact.

Fallout’s list positions the replies, handles rollover and determines which row was clicked. The plugin measures the four replies at the original 800-unit width. For a single-line page, the longest caption’s `textWidth` alone determines the new width, with room for margins and a minimum of 320 units. The plugin keeps the full width if any line wraps or measurement fails. The highlight, click targets and brackets resize together. The height comes from `shownItemsHeight`. An item press is consumed before the workshop confirmation handler. The plugin calls the original dialogue `ProcessUserEvent` for the matching press and release. Keyboard and controller events continue to go straight to DialogueMenu.

The list sends `BSScrollingList::playFocusSound` when the player moves to another row. F3dialog plays `UIMenuFocus` on that event and `UIMenuOK` once when the chosen reply enters `slowHideButton`. This gives mouse, keyboard and controller selections a single confirmation. Rebuilding a page, changing the selection during a fade and walking away stay silent. The plugin checks the 1.11.240 signature of [F4SE’s PlayUISound](https://github.com/ianpatt/f4se/blob/master/f4se/ScaleformValue.cpp) before calling it. Fallout supplies both sounds.

The adapter waits one frame for new captions when the page changes. If loading times out, a required control is absent or all four replies don’t fit, the wheel is restored for that movie. A native runtime crash cannot be recovered this way.

When the game starts a button’s `slowHideButton` timeline, the plugin collapses the other rows and disables clicks. The game reads the shading flag at registration, so the plugin hides the shaded `Question` control and moves the same native list to the unshaded `Neutral` control. Brackets stay off during the confirmation. The text and selection bar fade together with or without dialogue subtitles.

Only the nested `Holder.Button_mc` artwork is collapsed. Changing the transform on `Holder` itself can interrupt the alpha animation that drives the fade. The plugin restores each button’s artwork and tint when the list leaves it.

Before moving the list, the plugin records the row’s offset, height and bounds in the dialogue movie. It keeps the current list width and uses the original row position and wrapping. The fade follows the same scale as the choices.

[The HUD listener](../src/hud_bounds.h) reads visible stock clips after other layout handlers and measures the text in the two subtitle fields. It ignores editor previews and passes only numeric rectangles to the dialogue callback. Both movies use a 1280 × 720 design space. The listener samples every fourth frame while the list is open and every frame during the fade. Measurements expire after six dialogue frames.

[Placement](../src/placement.h) leaves a clear row in place. When a row overlaps visible HUD content it looks for the closest position on screen with six units of clearance, then tries an exact fit. If every position overlaps, it minimises the covered area. The plugin converts the displacement to local units using the measured row scale and reapplies it from the original position each frame. A subtitle can appear or disappear during the fade without changing the saved layout.

The release contains only the DLL. Fallout supplies the artwork and list code. Clang and LLD use ThinLTO to optimise for size. The DLL exports its version as read-only data because [F4SE copies it before validation](https://github.com/ianpatt/f4se/blob/master/f4se/PluginManager.cpp#L491-L497).

The release omits logging, Windows unwind tables and the diagnostic handler for access violations. Missing lines and malformed records still have normal fallback checks. An invalid memory address during lookup can crash the game, and a crash report may have an incomplete stack trace. Use the diagnostic build to investigate.

## Linux build

Use Python 3.10+, GNU Make 4.3+, Clang with a Windows x64 target, a matching LLD and the MinGW-w64 KERNEL32 and MSVCRT import libraries. The release was tested with Clang and LLD 23. Set `LLD` to the path to `ld.lld` or set `LLVM_ROOT` to a local LLVM installation with `bin/ld.lld` and `lib64`.

The diagnostic DLL and Windows test hosts use GNU ld with `i386pep` support. Use a C++20 compiler for the resolver and Scaleform tests. The native plugin itself uses C++17. The build does not require game files. If the Zopfli command is installed, the packager uses it to make a smaller standard Deflate ZIP. Otherwise it uses Python’s level 9 compression. Both produce the same DLL.

Run `make release` for `dist/F3dialog-0.5.0.zip`. Set `MINGW_LIB` to the directory containing `libkernel32.a` and `libmsvcrt.a` if needed. Run `make test` for the resolver, menu lifecycle, HUD placement, input, fallback and package checks.

### Integration tests

`make test-host` and `make test-diagnostics` use Wine in an isolated prefix. Both hosts check the default, missing and custom renderer cases. They also test loading with the release DLL’s preferred address occupied, the plugin ABI, response resolution, missing responses and random reply retention. Only the diagnostic host deliberately passes an unreadable response to exercise the exception handler.

Only the menu test needs [Haxe 4.3.7](https://github.com/HaxeFoundation/haxe/releases/tag/4.3.7), Chromium and Node. Set `HAXE` to the compiler path or unpack the Linux release under `build/haxe_*/`. Set `CHROMIUM` if the executable differs from `/usr/bin/chromium-browser`.

```sh
make test-host test-diagnostics
npm install --prefix build --ignore-scripts --no-save @ruffle-rs/ruffle@0.8.0 playwright-core@1.66.1
make test-menu DATA="/path/to/Fallout 4/Data"
```

The test player reads the dialogue, workshop and HUD movies, their condition clips and the English font library from `Fallout4 - Interface.ba2`. It replays the native mounting calls generated by the C++ fixture, then checks the registered button’s alpha, bounds, wrapping, mouse selection, a shorter second page and a controller change. It checks that every row contains the original caption alone and that the panel stays centred. The first page includes yellow and red speech checks. The second page checks that the colours have cleared. The test uses simulated tints and checks for full Flash alpha on the list, brackets and background target. The tests count focus requests and confirmation calls. Check volume and playback in game. The player has no Fallout HUD shader. Screenshots include `build/native-hud.png` and `build/native-confirm.png`. In Fallout 4 compare the panel and selected reply with the crosshair and subtitles at low, medium and full HUD opacity. Repeat in power armour.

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

Resolved random variants are a subset of resolved text. The diagnostic build logs these as `variant-preview`. The plugin tracks the FormID of each successfully previewed random player INFO. The two player preview paths and the player confirmation path each call the original lookup once. If the result changes within the same action, scene, target and slot, the plugin looks up the saved FormID again. Both records must still be random player variants with the same parent topic. Confirmation and new menus clear the saved page. The plugin does not rerun individual conditions on the saved variant, so test quests where eligibility changes mid-menu.

The count includes only topics referenced by player dialogue actions (type 3). NPC response actions (type 5) reuse the same field names. The other two workshop masters yielded no candidates. Each master is scanned separately, so cross-file overrides, dialogue subtypes and quest conditions can affect live coverage. A matching filename requires a player voice file for each response segment in at least one voice. This measure cannot establish spoken accuracy or the percentage of choices a player sees.

## Diagnostics

`make diagnostics` creates `build/diagnostics/F3dialog-0.5.0-diag.zip` with the diagnostic DLL and an empty `F4SE/Plugins/F3dialog.debug` marker. The release has no logging. The diagnostic build appends to two files in the game’s working directory.

- In `F3dialog.log`, start at the latest `active-0.5.0`. Look for `hud-watching`, `hud-request`, `hud-loaded`, `hud-bound` and `hud-page`. A `wheel-fallback` entry means setup or population failed. The value counts loading frames.
- `hud-confirm` records the highlighted row from 0 at the top to 3 at the bottom. `hud-confirm-failed` means the panel could not be fitted and was hidden.
- `hud-dim-mask` identifies the rows dimmed on a page. From top to bottom the bits are 1, 2, 4 and 8. For example, 5 means the first and third replies.
- `hud-check-colour` records the row and the game’s tint as `IIRRGGBB`, with 00 for the top row and 03 for the bottom. On these pages `hud-colour-applied` should read `00FFFFFF` for the shared parent. `hud-check-tint-failed` indicates a fallback to the common HUD tint.
- `hud-colour-source`, `hud-colour-before` and `hud-colour-applied` report the reference, original and resulting Flash colours in `00RRGGBB` format. `hud-colour-mismatch` gives the unexpected value read back. Separate messages identify failures to read either clip, assign the new colour or verify the result.
- `hud-renderer` confirms the dialogue movie uses the HUD screen model. `hud-renderer-unchanged` means a model was missing or a different renderer was already in use. `hud-renderer-unavailable` means the constructor hook could not be installed.
- `menu-sound-unavailable` means the game audio signature did not match. `focus-sound-unavailable` means the list could not register for focus cues. Both leave reply selection available.
- `hud-alpha` is the list’s Flash alpha before compositing. It should stay at `00000064` (100%) while the menu is open, even with the HUD slider turned down.
- `hud-shade-request` confirms the Flash property was set and read back. `hud-shade-unavailable` means that check failed. `hud-plain-request` and `hud-plain-unavailable` report the corresponding check for the unshaded confirmation control. The game applies the shading separately. The first four hexadecimal digits of `hud-bounds` give the registered width and the last four give its height in movie units. For example, `032000AB` means 800 by 171.
- `prompt-start` and `prompt-ready` record each slot update. `unreadable-response` marks a guarded lookup failure. `preview-held` and `variant-held` mark a reused random preview and a preserved choice. Normal debug logging excludes dialogue text.
- `F3dialog-faults.log` records selected first-chance exceptions, including faults handled by the game or another plugin. An entry alone does not establish that the game crashed.

## In-game comparison

1. Start with a clean test profile and a save before opening the door to the Vault-Tec representative. Leave FDI and other dialogue replacements disabled.
2. Create an empty `F4SE/Plugins/F3dialog.audit` inside the mod to leave the original wheel, prompt text and random selection intact. To test the list, replace that marker with `F3dialog.trace`. Both comparison modes record dialogue text and log the selected record. Restart the game between modes. Logging is off when all three markers are absent.
3. The plugin appends to `F3dialog.log` in the game’s working directory. Look for the preview’s zero-based slot, runtime FormID and text. Compare the same slot’s `selected` ID after choosing it. A mismatch points to a changed record. If the IDs agree, listen for differences between the recording and the preview. The selected ID alone cannot prove that the line played.
4. Reload for each reply. Check both voices, long lines, controller and mouse input, a speech check, a random prompt, a shared response and a DLC scene. Verify that the original and replacement menus lead to the same branches.
5. Remove the marker files after testing. Keep logs local since they contain dialogue. For bug reports include the runtime, quest, slot, IDs, voice and language.

## Checking repeated options

Compare the four slot IDs in the last two groups of `prompt-ready` events. The debug log reports the records supplied by Fallout 4 when building each menu. It does not identify the chosen reply. Consecutive groups can also represent multiple passes for one menu.

For example, in the stock Codsworth recruitment scene (`COMCodsworthPickUpScene`, 000FD101), the question’s seven NPC response records in topic 000FBD69 all point back to the same scene at `Loop01`. The later type 5 action supplies NPC responses. Only one type 3 action supplies player choices. A repeated list after that question is expected.

The Wine host test submits two sets of four distinct player records with identical short prompts to one listener. The menu fixture clicks a wrapped reply, hides the list, opens a shorter page in the same movie and checks all four controller actions. These fixtures test the plugin and menu separately. They cannot simulate every live quest condition.
