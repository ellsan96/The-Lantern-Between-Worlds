# The Lantern Between Worlds

A small, handmade-looking adventure about a lantern, a village of clay people, and something in the dark that is only afraid.

![The village square](Pictures/village_fixed.png)

[Watch the 10 second trailer](Pictures/trailer.mp4) · [How to play](HOW%20TO%20PLAY.md) · [Roadmap](ROADMAP.md) · [Design document](Docs/Lantern_Between_Worlds_Design_Document.docx) · [Authors](AUTHORS.md)

## Made by

**Sara Sanjabi** ([@ellsan96](https://github.com/ellsan96)) and **Mina Aliakbari** ([@minaliakbary](https://github.com/minaliakbary))

The game belongs to both of us equally.

## What is in here

| Folder | What it holds |
|---|---|
| `Lantern/` | The Unreal Engine 5.9 project (C++). The story is plain text in `Lantern/Content/Data`. |
| `Art/Blender/` | Python scripts that build every model, texture and sound in Blender 5.3. |
| `Art/Export/` | What those scripts made, ready for Unreal. |
| `Pictures/` | Pictures and the trailer, all taken in the game. |

## Build it yourself

You need Windows, Unreal Engine 5.9 and Visual Studio with C++. The scripts expect Unreal in `D:\Fortnite\UE_5.9`; change that path at the top of the `.bat` files if yours is somewhere else.

1. `Lantern\Tools\build.bat` builds the code.
2. Open `Lantern\Lantern.uproject` and press Play, or run `Lantern\Tools\package.bat` to make the finished game in `Game\`.
3. `Lantern\Tools\selftest.bat` lets the game play itself and writes what worked into `Lantern\Saved\LanternTest`.

Models, code and sounds were made with the help of Claude.

## Copyright

© 2026 Sara Sanjabi and Mina Aliakbari. All rights reserved. Please ask us before using any part of the game.
