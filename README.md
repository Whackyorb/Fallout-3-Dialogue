# Fallout 3 Dialogue

[![Fallout 3 Dialogue](docs/nexus/fallout-3-dialogue-cover.png)](https://www.nexusmods.com/fallout4/mods/113245)

**[Download on Nexus Mods](https://www.nexusmods.com/fallout4/mods/113245?tab=files)** · [GitHub releases](https://github.com/Whackyorb/Fallout-3-Dialogue/releases)

I always liked being able to read through my replies in Fallout 3. In Fallout 4 I’d pick “Sarcastic” and just hope my character was about to say something funny.

So I swapped the wheel for a simple list. You can read the full line before you pick it, and you still use the same buttons. If the game has a few different lines for one choice, the mod sticks with the one it showed you, even if you leave the menu open for a while.

## What’s new in 0.5.0?

When you choose a reply, the box disappears and the line fades out where you selected it. It keeps the same size and line breaks, even after you move or resize the list with Bartender. If it would cover subtitles or another visible HUD element, the reply shifts to the nearest clear space it can find. Your saved layout stays the same.

Moving to a different reply plays Fallout’s menu focus sound. Choosing a reply plays the same confirmation sound whether you use the mouse, keyboard or controller.

Replies use the centred text and selection highlight from Fallout 4’s loot menu. The list still fits the longest reply on the page and follows your HUD colour and opacity. Short replies get a smaller box and longer ones wrap. You can use this layout with or without Bartender.

The button icons are gone and the text keeps its original capitalisation where possible. Replies you’ve used are a little dimmer until you highlight them. Speech checks keep their colours.

## Getting started

You’ll need the Steam version of Fallout 4 **1.11.240** and [F4SE 0.7.9](https://f4se.silverlock.org/). Install **F3dialog-0.5.0.zip** with your mod manager, enable it and launch through F4SE.

**Updating from 0.4.0?** Replace the old DLL with the new one. Bartender is optional.

**Updating from 0.3.0?** Replace the old install so its MCM page and reset script don’t get left behind. In Mod Organizer 2, choose **Replace** when prompted. This version is a single DLL and uses the game’s HUD settings. If you prefer the individual layout and colour options, [0.3.0 is still available](https://github.com/Whackyorb/Fallout-3-Dialogue/releases/tag/v0.3.0).

The written line can differ a bit from the recording. If you see “Preview unavailable,” you can still pick the original reply. If another UI mod changes the controls the list needs, you may see the original dialogue wheel.

## How does it compare to other dialogue mods?

I wanted a lightweight alternative to [Full Dialogue Interface](https://www.nexusmods.com/fallout4/mods/1235). Fallout 4 already has the words for each reply, so the plugin reads them straight from the game as you talk to someone. That keeps the download small and leaves your language files alone.

[Extended Dialogue Interface](https://www.nexusmods.com/fallout4/mods/27216) also shows full replies and lets modders add more than four choices. If you’re happy with the original four, this is a simpler option. It leaves the menu file alone, which may help avoid conflicts with other UI mods.

## Reporting a bug

If you run into a bug, please [open an issue on GitHub](https://github.com/Whackyorb/Fallout-3-Dialogue/issues). Let me know who you were talking to and what happened so I can try to reproduce it.

[Build instructions, tests and development notes](docs/development.md)
