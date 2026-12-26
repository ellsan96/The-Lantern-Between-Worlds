# The Lantern Between Worlds: roadmap

The design document was written for Unity. The game is built in **Unreal Engine 5.9 (C++)**, with every model made in **Blender** by script.

## Where things are
| Folder | What it holds |
|---|---|
| `Art/Blender` | Scripts that sculpt the models, characters, world, sounds and icons |
| `Art/Export` | What those scripts produce |
| `Lantern` | The Unreal project (`Lantern.uproject`) |
| `Lantern/Content/Data` | The story: people, conversations, tasks, memories, promises, as plain text |
| `Lantern/Source/Lantern` | The game code |
| `Lantern/Tools` | `build.bat` (code), `setup.bat` (bring art into Unreal), `package.bat` (make the finished game), `selftest.bat` (the game plays itself and reports), `together.bat` (two copies visit each other) |
| `Game` | The finished game, ready to play |

## Milestones
| | Milestone | State |
|---|---|---|
| 0 | Audit and plan | done |
| 1 | Movement: walk, run, jump, climb, glide, light | done, checked by the self-play |
| 2 | Pillowgrass Meadows, Bellroot Village, opening scene | done, checked by the self-play |
| 3 | People with memory, feelings, promises and daily routines | done, checked by the self-play |
| 4 | Quest director with checks and several endings | done, checked by the self-play |
| 5 | Light, puzzles, the Sore and the Listener | done, checked by the self-play |
| 6 | Acts I to III, the Heart Lamp, the Sanctuary | done, checked by the self-play |
| 7 | The vigil, the fall of the light, the way back, the ending | done, checked by the self-play |
| 8 | Online co-op for two | working, checked with two copies on one computer. Not yet tried between two computers |
| 9 | More regions, people and polish | not started |

## Design in one place
* **One world, no loading.** The island is filled from `layout.json` when the game starts.
* **Feelings are six numbers** (trust, affection, respect, comfort, resentment, familiarity). The player only sees sentences, gestures and changed behaviour.
* **Nobody knows everything.** A person knows what they saw. Shared stories travel overnight between friends. Private ones do not.
* **Tasks are written by hand** and chosen each day by the quest director. It only offers what can be finished. Every story file is checked when the game starts.
* **No outside AI is used.** Everything people say is written in the text files.

## Known limits
* Co-op connects by address (same network, or an opened port). There is no friend list or invitation code, and it has not been tried between two computers yet.
* Music and sounds are synthesised placeholders, not a finished soundtrack.
* Two of the eight regions of the document are complete (Meadows and Village). The woods, pond, Sore and Sanctuary are smaller areas on the same island.
