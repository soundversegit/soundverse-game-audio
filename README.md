# Soundverse Game Audio Engine

Sound for games, in plain C++20 header files with no other library. It mixes your recordings, plays instruments that are worked out live, and
asks Soundverse for any sound you can describe. One engine for Unreal, Unity, the web, iOS, Android, Mac, Windows and Linux.

![What is free, what costs money, and what is coming](docs/free-and-paid.png)

## What is free and what costs money

**Free now.** No account, no key, works offline, for a game of any size.

| | |
|---|---|
| **10 instruments** | Acoustic guitar, electric guitar, bass guitar, grand piano, synth, violin, saxophone, bansuri, drum kit, tabla. A hard stroke is brighter and not only louder, and no two notes are the same |
| **100 sound effects** | Weather, animals, vehicles, footsteps, weapons, doors, machines, coins and menus ([the list](docs/game-engine.md#the-hundred-sound-effects)). Worked out live, so they never loop |
| **Your own recordings** | WAV files placed in the world, with distance, side and Doppler |
| **The engine itself** | All of the code in this repository, under [Apache-2.0](LICENSE) |

**Costs money, available now.** Made by the Soundverse API from your description. It takes an API key with a monthly plan.

| | |
|---|---|
| **Any other sound effect** | "a heavy wooden door slams shut" |
| **Music and songs** | With your own lyrics, if you like |
| **The price** | [Plans](https://platform.soundverse.ai/enterprise-platform/plans) start at 99 USD a month. That amount comes back as credit, and each sound you make is paid out of it. Use beyond the credit is billed on top, at your plan's rate |
| **Releasing your game** | A released game with made sounds, music or songs needs a Sync licence. With it, they are covered. The plans don't include it: [how to get it](docs/game-engine.md#before-you-release-a-game-with-made-sounds) |

**Coming, not available yet.** Nothing here can be bought or used today.

| | Free part | Beyond it |
|---|---|---|
| **Soundverse playlists in your game** | The first 10 playlists of each game | 10 USD a month for each further playlist, per game |
| **Listening to them** | 100 hours a month per game, all players together | What the streaming costs us, with nothing added |
| **Packs with more instruments and sound effects** | The 10 and the 100 above stay free | 10 USD a month for each pack, per game |

These are our plans as of 1 January 2027, and they may change before they start.

## Start in C++

```cpp
#include "soundverse/engine.h"

soundverse::Engine Sound(48000.f);

// the game, whenever it likes
Sound.SetEars({ .At = { 0, 0, 1.6 }, .Right = { 0, 1, 0 } });
Sound.Play(Sound.Named("Rain"), { .Gain = 0.5f });
Sound.Play(Sound.Named("Crash"), { .bPlaced = true, .At = { 12, 3, 0 } });

const int Me = Sound.OpenPlayer();
Sound.SetPlayer(Me, { .Kind = soundverse::play::What::Violin });
Sound.Press(Me, 0, 62, 0.8f);                                    // key 0 plays a D, strongly
Sound.Release(Me, 0, 0.5f);                                      // and lets go half a second later

Sound.Tick();                                                    // once a frame

// the sound card, on its own thread
Sound.Render(Buffer, 512);                                       // left, right, left, right ...
```

The game thread calls everything except `Render`. The sound thread calls `Render` and nothing else. Neither ever waits for the other, and `Render`
never allocates, locks or frees. Places are in metres.

**With CMake:** `add_subdirectory(soundverse-game-audio)` and `target_link_libraries(my_game PRIVATE soundverse::audio)`.
**By hand:** `-std=c++20 -I Source/SoundverseAudio/Public` is all it needs.

## Start on your platform

**Ready-made files are under [Releases](https://github.com/soundversegit/soundverse-game-audio/releases/latest):** one download for the web, one with the
libraries for Windows, Linux, Mac, Android and iOS. With those you can skip the building below.

To build them yourself: Unity, the web and Android need the library built once, with `native/build.sh build` and the names of the platforms you want: `mac`, `windows`,
`linux`, `wasm`, `android`, `ios`. Windows, Linux and web need [Zig 0.17.1](https://ziglang.org/download/) (`ZIG=/path/to/zig`), Android the NDK
(`NDK=/path/to/ndk`), Mac and iOS a Mac with Xcode.

**Unreal Engine.** Put this folder into your project's `Plugins` folder and add `SoundverseAudio` to your module's dependencies. Then
`USoundverseSubsystem::Get(this)->GetEngine()` is the engine of that game world.

**Unity.** Copy `unity/com.soundverse.game-audio` into your project's `Packages` folder, and the libraries into `Assets/Plugins`. Click each
library and choose its platform and processor in the Inspector. Put the `Soundverse` component on any object.

```csharp
SoundverseAudio.Instance.Play("Crash", transform.position);
```

**Web: JavaScript, Three.js, Babylon.js, Phaser, WebXR.** Serve the three files of the web download. Or, after `native/build.sh build wasm`, run `node web/build.mjs build/wasm/soundverse.wasm`
and serve the three files in `web/dist`. Start it in a click, because browsers want one before sound.

```js
import { Soundverse } from "/soundverse/index.js";
const sound = await Soundverse.start({ base: "/soundverse/" });
sound.play("Rain", { gain: 0.4 });
sound.openPlayer("Violin").press(0, 62);
```

**iOS and Mac, in Swift.** Add this repository in Xcode as a package, with the rule "Branch: main". It is built from source.

```swift
let sound = try Soundverse(); try sound.start()
try sound.play("Crash", at: SIMD3(6, 3, 0))
```

**Android and Quest, in Kotlin or Java.** Add `Soundverse.java` from `android/src/main/java` to your app, and `build/android/*` to `src/main/jniLibs`.

```java
Soundverse sound = new Soundverse(); sound.start();
sound.play("Crash", 6f, 3f, 0f, 1f);
```

**Anything else that can call C:** [`native/soundverse.h`](native/soundverse.h).

### What we ran, and what we did not

| | |
|---|---|
| **Ran, and sounds the same** | Mac, Windows and Linux (Intel and ARM), WebAssembly in Node, an Android emulator, an iPhone simulator |
| **Ran** | The web package in Chrome |
| **Ran before the newest 5 instruments and 90 sound effects were added** | The Unreal plugin |
| **Not run yet** | A real iPhone, the Unity editor, a Quest headset, Safari and Firefox |

If something does not work on yours, please open an issue.

## Unlock every other sound

This is the part that costs money. Without it everything in "Free now" keeps working.

1. [Choose a monthly plan](https://platform.soundverse.ai/enterprise-platform/plans).
2. [Make an API key](https://platform.soundverse.ai/apikeys).
3. Start the relay with it, on your own server: `SOUNDVERSE_API_KEY=... python3 -I tools/relay.py`

`python3 -I tools/relay.py --check` says whether it is open. The whole way, with what each answer means: [docs/game-engine.md](docs/game-engine.md).

**Your key stays out of the game.** Whoever has your game can read everything in it, so only the relay knows the key.

## Tests

```
cmake -B build && cmake --build build && ctest --test-dir build
```

They listen by measuring: pitch, loudness, silence after letting go. The whole network is pretended, so they need no key and cost nothing.

## Rules for a change

- `Render` must not allocate, lock, free, or wait.
- No recording goes into this repository.
- No key goes into this repository, into a game, or into anything the relay writes or says.
- A new sound comes with a check in `tests/`.

[Apache-2.0](LICENSE). The name Soundverse and its logo are not part of the licence. Whose ideas the instruments are built on: [CREDITS.md](CREDITS.md).
