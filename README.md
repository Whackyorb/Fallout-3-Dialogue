# Fallout 3 Dialogue

[![Fallout 3 Dialogue](docs/nexus/fallout-3-dialogue-cover.png)](https://www.nexusmods.com/fallout4/mods/113245)

**[Download on Nexus Mods](https://www.nexusmods.com/fallout4/mods/113245?tab=files)** · [GitHub release 0.3.0](https://github.com/Whackyorb/Fallout-3-Dialogue/releases/tag/v0.3.0)

I always liked being able to read through my replies in Fallout 3. In Fallout 4 I’d pick “Sarcastic” and just hope my character was about to say something funny.

So I swapped the wheel for a simple list. You can read the full line before you pick it, and you still use the same buttons. If the game has a few different lines for one choice, the mod sticks with the one it showed you, even if you leave the menu open for a while.

With dialogue subtitles on, the list disappears as soon as you pick a reply so the two don’t overlap. With them off, your reply stays on screen briefly.

## Getting started

You’ll need the Steam version of Fallout 4 **1.11.240** and [F4SE 0.7.9](https://f4se.silverlock.org/). Install **F3dialog-0.3.0.zip** with your mod manager, enable it and launch through F4SE. If you’re updating from 0.2.0, replace the old version with this one.

The written line can differ a bit from the recording. If you see “Preview unavailable,” you can still pick the original reply.

## Changing the look

New in 0.3.0, you can tweak the list in [Mod Configuration Menu](https://www.nexusmods.com/fallout4/mods/21497). It’s optional. Without it you get the same layout and all caps as 0.2.0.

Open **Fallout 3 Dialogue** in MCM. If you’d rather read “How’s it going?” than “HOW’S IT GOING?”, set **Capitalisation** to **Original**. You can also change the font size, hide the button icons and adjust the spacing between replies.

The left and right padding set the width of the list. For example, 10% on each side leaves 80% of the screen for dialogue. Increase the bottom padding to move the list up.

You can pick separate colours for replies, highlighted text, the background and the icon column. Enter an RGB value like `255, 215, 100` or a hex code like `#FFD764` and press Enter. Your HUD tint can affect how the colours look.

Changes apply the next time you open a conversation. **Reset to defaults** restores everything on this page.

## How does it compare to other dialogue mods?

I wanted a lightweight alternative to [Full Dialogue Interface](https://www.nexusmods.com/fallout4/mods/1235). Fallout 4 already has the words for each reply, so the plugin reads them straight from the game as you talk to someone. That keeps the download small and leaves your language files alone.

[Extended Dialogue Interface](https://www.nexusmods.com/fallout4/mods/27216) also shows full replies and lets modders add more than four choices. If you’re happy with the original four, this is a simpler option. It leaves the menu file alone, which may help avoid conflicts with other UI mods.

## Reporting a bug

If you run into a bug, please [open an issue on GitHub](https://github.com/Whackyorb/Fallout-3-Dialogue/issues). Let me know who you were talking to and what happened so I can try to reproduce it.

[Build instructions, tests and development notes](docs/development.md)
