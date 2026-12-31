# Soundverse Game Audio Engine

The Soundverse Game Audio Engine is an open source SDK for sound in games. Ten instruments and a hundred sound effects are built in and free. Every other
sound is made by the Soundverse API, which costs money and opens with a monthly plan.

## What is free and what costs money

| | Price | When |
|---|---|---|
| 10 instruments: acoustic guitar, electric guitar, bass guitar, grand piano, synth, violin, saxophone, bansuri, drum kit, tabla | free | now |
| 100 sound effects, listed below | free | now |
| Your own recordings, mixing, 3D placement | free | now |
| Any other sound effect, from a description | API key with a monthly plan, from 99 USD a month | now |
| Music and songs, from a description | API key with a monthly plan, from 99 USD a month | now |
| Soundverse playlists in your game, the first 10 of each game | free | coming |
| Every further playlist | 10 USD a month for each playlist, per game | coming |
| Listening to playlists, up to 100 hours a month per game, all players together | free | coming |
| Listening beyond that | what the streaming costs us, with nothing added | coming |
| Packs with more instruments and more built-in sound effects | 10 USD a month for each pack, per game | coming |

"Coming" means that it can't be used or bought today. Those lines are our plans as of 1 January 2027 and may change before they start.

The free part that is here now works offline and never asks anybody anything.

### The hundred sound effects

Call them by name: `Sound.Play(Sound.Named("Thunder"))`. The first kind goes on until you stop it (rain, motors, a siren), the other ends by itself
(a shot, a bark, a coin).

| | |
|---|---|
| Weather and nature | Rain, HeavyRain, Storm, Thunder, Wind, Waves, River, Waterfall, Drips, Bubbles, Splash, Fire, Leaves, Earthquake |
| Animals | Birds, Crickets, Frogs, Bees, Dog, Cat, Cow, Rooster, Wolf, Owl, Snake |
| Vehicles | Engine, Motorbike, Truck, RaceCar, TireScreech, Horn, Train, Helicopter, Jet, Rocket, Spaceship, ShipHorn |
| People and steps | Crowd, Applause, Heartbeat, Typing, Gallop, Footstep, FootstepGrass, FootstepGravel, FootstepSnow, FootstepWood, FootstepMetal, FootstepWater, Jump, Whoosh |
| Weapons and blows | Pistol, Rifle, Shotgun, MachineGun, Reload, Ricochet, Cannon, Explosion, Laser, SwordSwing, SwordHit, Punch, Arrow, Crash |
| Things | DoorCreak, DoorSlam, Knock, Doorbell, GlassBreak, WoodBreak, MetalHit, Chain, Clock, CameraShutter, ChurchBell, BikeBell, Whistle, Firework |
| Machines | Drill, Saw, Electricity, Static, Siren, Alarm, ForceField |
| Game and menu | Click, Confirm, Error, Notification, Coin, PowerUp, PowerDown, LevelUp, GameOver, Countdown, Heal, MagicSpell, Teleport, Freeze |

## Unlock with a monthly plan

1. **Choose a plan:** <https://platform.soundverse.ai/enterprise-platform/plans>. Sign in with your Soundverse account. The plan's price comes back
   as credit for that month, and every sound you make is paid out of it. Use beyond the credit is billed on top, at the rate shown there for your plan.
2. **Make a key:** <https://platform.soundverse.ai/apikeys>. It is shown once, so copy it at once.
3. **Give it to the relay**, a small server of your own that comes with the SDK:

   ```
   SOUNDVERSE_API_KEY=... python3 -I tools/relay.py --check       # open: a monthly plan runs until 01 February 2027
   SOUNDVERSE_API_KEY=... python3 -I tools/relay.py               # for games on this computer
   SOUNDVERSE_API_KEY=... python3 -I tools/relay.py --address 0.0.0.0 --list wishes.json      # for your players
   ```

The relay looks again every hour, and every minute while it is locked. So a new plan opens it within about a minute, without a restart. When a plan
ends, new sounds stop. Sounds already made stay on your relay and keep playing.

A pay-as-you-go top-up alone does not open the engine: it takes a monthly plan.

**Never put the key into the game.** Whoever has your game can read everything in it. Put the relay behind https before players use it.

## Make a sound

```cpp
#include "soundverse/cloud.h"

soundverse::Engine Sound(48000.f);
soundverse::cloud::Cloud Net(Sound, MyFetch);                     // MyFetch: how your game reaches your relay

const int Door = Net.Make({ .Text = "a heavy wooden door slams shut", .Seconds = 2.f });      // while the level loads
Net.Play(Door, { .bPlaced = true, .At = { 4, 0, 1 } }, Sound.Named("Crash"));                  // the moment it slams
Net.Tick(Dt);                                                     // once a frame
```

Making a sound takes from seconds to minutes. Ask early and name a stand-in: the event is heard when it happens, with the made sound if it is
there and with the stand-in if it isn't. The same wish is made and paid for once, however many people play.

`examples/made_to_order.cpp` is a whole program. Start the relay with `--pretend` to try it with beeps, without a key and without paying.

## When it is locked

```cpp
if (Net.Look(Door) == soundverse::cloud::State::Locked) { Log(Net.Why(Door), Net.Link(Door)); }

Net.AskUnlock([](const soundverse::cloud::Unlock& U) { if (!U.bOpen) { Log(U.Why, U.Link); } });      // or ask before you need it
```

Show this to yourself, not to your players: only you can pay for the plan. The game goes on with the stand-in.

| Relay answers | Meaning | `link` leads to |
|---|---|---|
| `401 NeedsKey` | The relay has no key, or Soundverse doesn't know it | plans, or keys |
| `402 NeedsPlan` | The key works, but no monthly plan runs on it | plans |
| `402 NeedsCredit` | The credit is used up | billing |
| `402 EnoughForToday` | The relay's own limit for a day, ten sounds until you change `--most-a-day` | |

`GET /v1/unlock` on the relay gives the same as `{"state": "open"}` or `{"state": "locked", "error", "why", "link"}`.

## The relay

| | |
|---|---|
| `POST /v1/make` | `{"kind": "effect", "music" or "song", "text", "lyrics", "seconds", "variant"}` gives `{"id", "state"}` |
| `GET /v1/make/ID` | How far it is: `waiting`, `ready` or `failed` with `why` |
| `GET /v1/audio/ID` | The sound, a WAV file |
| `GET /v1/unlock` | Whether new sounds can be made |

Behind it the relay uses the Soundverse API as documented: `GET /v1/account/balance` for the plan, `GET /v1/tools`, `POST /v1/generations`,
`GET /v1/generations/{id}` and `GET /v1/files/{file_id}/url`.

## Before you release a game with made sounds

**A released game needs a Sync licence for its made sounds, music and songs. With it, they are covered.** The built-in instruments and sound
effects need no other licence than this engine's own, Apache-2.0, and your own recordings are yours.

1. **While you build and try,** the relay makes everything under licence 1, Royalty-Free. That is fine for a game that isn't out yet.
2. **Before you release,** write to <api@soundverse.ai> for the Sync licence. The monthly plans don't include it: it comes with a yearly agreement.
3. **Then start the relay with `--license 4`** and let it make the sounds of the finished game. A sound keeps the licence it was made under, so the ones
   from step 1 don't become Sync later. They are made and paid for anew, and a new take never sounds quite the same: listen to them before you release.

The relay keeps the sounds of each licence apart: licence 1 in `sounds`, licence 4 in `sounds/license-4`. So none from step 1 gets into the finished game
by accident. The [Terms of Service](https://www.soundverse.ai/terms-of-service) are what binds.
