# APEX 27 · World Series

**[Play in English](https://harok7054-gif.github.io/Apex27/?lang=en) · [Open the multiplayer lobby](https://harok7054-gif.github.io/Apex27/?lang=en&pvp=1) · [한국어 안내](README.md)**

Race 24 courses on a desktop or a phone in landscape orientation. No account is required. Open **Practice**, select a car and circuit, then choose **Start practice**. Hold **W** or **Gas** when the lights go out. Steering and brake assists are on by default. Switch between English and Korean in the garage or lobby.

| Mode | Goal |
| --- | --- |
| Practice | Learn a track solo or race against 5, 11 or 21 AI cars. |
| Story | Score points across 24 rounds, from Bahrain to Abu Dhabi. Pick 5, 10 or 20 minutes for each event. |
| Time attack | Set a flying lap or three-lap total. The local top ten tracks names, tyres and cars for each event. |
| PvP | Cover the most distance before the timer expires. Invite 2–6 players including the host. |

## Fullscreen on mobile

Tap **Fullscreen** in portrait or **⛶** at the top right of the garage, race or PvP lobby. Tap again to exit. Rotate your phone manually if the browser cannot switch to landscape.

If fullscreen is unavailable on iPhone, open the game in Safari, choose **Share → Add to Home Screen**, enable **Open as Web App** and launch the new icon.

## Start a private race

1. Select **PvP**, choose a nickname, car, circuit, duration and tyre, then **Create room**.
2. Select **Copy invite** or share the eight-character code. Each friend chooses a unique name and car, then selects **Join**.
3. The room shares a track and duration. Any driver can edit them and select **Apply changes**. Changes to the grid or settings clear all ready flags.
4. Everyone selects **Ready**, including the host. Only the host can select **Start race**. Once the results appear, the host can return everyone to the lobby for a rematch.

Keep the host tab in the foreground. Leaving as host ends the session. Guests who leave retire. The exit prompt does not stop the timer. [PeerJS](https://peerjs.com/client/api/peer) provides signaling for WebRTC data channels. Players share names, car setup, controls and race state. Their network addresses may be visible to peers. Only share invites with people you trust. Firewalls, strict networks and signaling outages can prevent connections. Multiplayer does not use a microphone, camera, global leaderboard or dedicated authoritative server.

## Controls

| Action | Desktop | Mobile |
| --- | --- | --- |
| Accelerate and brake | W and S or ↑ and ↓ | Right pedals |
| Steer | A and D or ← and → | Left joystick, arrows or tilt |
| Boost | Space or left Shift while accelerating | Hold Boost |
| Call or cancel a pit stop | P | Pit |
| Choose the next tyre | T | Compound button |
| Camera | C | Cam |
| Web graphics | F2 or FX | FX in the upper right |
| Pause and restart in solo modes | Esc and R | Pause menu |

Use **Settings** to change steering and assists. Schedule service before pit entry. The car follows the speed limit, stops for tyres and repairs, and rejoins the track. Soft tyres offer extra grip and wear fastest. Hard tyres last longest. Time attack laps with pit stops or heavy barrier impacts are ineligible.

## Circuit lighting

Open **FX** or press **F2** to try **Auto**, **Day**, **Sunset** and **Night** while driving. **Reset** restores the circuit preset and 100% shader intensity. The panel shows FPS, average and 95th-percentile frame times, render resolution and Eco status. The clock keeps running while the panel is open. These settings last until you reload the page.

Each venue has its own scenery, from the Suzuka wheel to the floodlit Monaco tunnel. The buildings, terrain and lighting are artistic approximations. The web renderer uses procedural road wear, contact shadows, carbon weave, clearcoat reflections and filmic post-processing. [Scene notes and reproducible benchmarks (Korean)](Data/SCENES.md).

## Build and maintain

WebGL 2 renders the WebAssembly build of the shared C++ core. Download [Play/Apex27.html](Play/Apex27.html) for offline solo play. Saves are local to your browser and device.

Use Python 3.7+, Zig 0.13.0 and Node.js 18+. Set `ZIG` to the Zig executable if it is outside PATH.

```sh
python Tools/release.py
```

Review the changes and commit both HTML files alongside the source. Pushing to `main` publishes the `docs` directory to GitHub Pages. Use `node Tests/player.js`, `node Tests/online.js` and `node Tests/graphics.js` for quick checks of the shipped build.

The Unreal Engine 5.6 project shares the car geometry, simulation and single-player rules. On Windows with the UE C++ toolchain installed, run `.\Unreal.ps1 -Mode Check`, then `.\Unreal.ps1 -Mode Play`. Set `-EngineRoot` if needed. The PvP button opens the browser lobby. The native UE module, packaged builds and physical phone sensors still require device testing.

[Season data and methodology](Data/SOURCES.md) · [Physics](PHYSICS.md) · [Simulation results](Tests/telemetry.json) · [Report an issue](https://github.com/harok7054-gif/Apex27/issues)

Unofficial independent game. Track elevations, facilities, pit paths and sector boundaries are approximations. Original car models and graphics. Third-party notices cover the [track data](Data/CIRCUITS-LICENSE.txt) and [PeerJS](Tools/vendor/PEERJS-LICENSE.txt).
