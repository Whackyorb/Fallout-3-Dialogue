# Fallout 3 Dialogue

[![Fallout 3 Dialogue](docs/nexus/fallout-3-dialogue-cover.png)](https://www.nexusmods.com/fallout4/mods/113245)

**[Download on Nexus Mods](https://www.nexusmods.com/fallout4/mods/113245?tab=files)** · Fallout 4 Steam 1.11.240 · [F4SE 0.7.9](https://f4se.silverlock.org/)

Fallout 3 Dialogue swaps Fallout 4’s dialogue wheel for a list so you can read the whole reply before you pick it. Now you can see what “Sarcastic” actually means. Short replies fit on one row, longer lines wrap, and the buttons stay the same.

If a choice has several possible voice lines, the mod remembers the one it showed you while you decide. Fallout 4 still handles speech checks, NPC responses and voice playback.

## Why use this over Full Dialogue Interface?

I wanted a simpler, more modern alternative to [Full Dialogue Interface](https://www.nexusmods.com/fallout4/mods/1235). Fallout 4 already has the words for each reply, so the mod reads them straight from the game as you talk to someone. It fits in one 20 KiB plugin and leaves your menu and language files alone, which means fewer file conflicts.

## Getting started

Install the [release ZIP](https://www.nexusmods.com/fallout4/mods/113245?tab=files) with your mod manager and launch Fallout 4 through F4SE. The only game file is `F4SE/Plugins/F3dialog.dll`. There’s no ESP to enable. This build targets the versions listed above.

To build from source on Linux, see the [build instructions](docs/development.md#linux-build). Run `make release` to create the mod archive and `make test` to check the resolver, layout and package.

## Controls

Click a reply or use the default bindings below. Custom bindings may differ.

| Row | Keyboard | Xbox controller | Original choice |
| --- | --- | --- | --- |
| 1 | 1 or ↑ | Y | Question |
| 2 | 2 or ← | X | Neutral |
| 3 | 3 or → | B | Negative |
| 4 | 4 or ↓ | A | Positive |

## Preview accuracy

The plugin follows shared responses and joins multi-part lines. An [offline scan of the English game and DLC](docs/development.md#english-data-scan) found readable text for **15,353 of 15,834** candidate player records. This counts records, not how often you’ll see a particular choice in play.

- **Preview unavailable** means the plugin couldn’t safely read the full line. The original prompt stays selectable.
- The game’s written dialogue can differ from the recording. Modded quests and other languages may also vary.
- A new topic, missing record or nonrandom response takes precedence over a saved random choice. The plugin clears the saved choices after selection or when a new menu opens.

See the [developer guide](docs/development.md) for build instructions, tests and the separate diagnostic build.
