# MQ2AutoSize for Hailstone

Builds `../MQ2AutoSize.cpp` as a compiled plugin for the [Hailstone client](https://github.com/projecthailstone/hailstone-client) (plugin ABI 4). Windows x64 only.

| File | What it is |
|---|---|
| `MQCompat.h` | The part of MacroQuest's API that MQ2AutoSize uses, over Hailstone's plugin SDK |
| `Exports.h` | The plugin's exports |
| `CMakeLists.txt` | The build |

## Build

From a Visual Studio x64 developer prompt in the MQ2AutoSize folder, with `hailstone-client` cloned beside it (else pass `-DHAILSTONE_DIR=<path>`):

```bat
cmake -S hailstone -B hailstone/build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build hailstone/build
cmake --install hailstone/build --prefix <the folder with hailstone.exe>
```

The last step copies `MQ2AutoSize.dll` to `plugins/`. Hailstone loads it by itself with `plugins.autoload = *` (the default), or with `/plugin MQ2AutoSize load`. A server's `hailstone.cfg` may refuse it. The settings, shared by all characters as in MacroQuest, are in `plugins/MQ2AutoSize/MQ2AutoSize.ini`.

It needs a Hailstone whose plugin SDK has the `spawn_visuals` service. On an older one the plugin loads, says so in chat, and changes no sizes.

## Differences from MacroQuest

- Only the drawing changes. MacroQuest's resize also changes what the client uses for collision, melee range and the height it reports; here those keep the server's size, and so does the target ring.
- Your camera follows the size you are drawn at. Whether you can see your target is still judged from your real height.
- A mounted character is drawn at its mount's scale, so resizing one resizes the mount too. With `mounts` on, the mount's own size wins.
- `/autosize ui` opens and closes a window of its own: there is no `/mqsettings`.
- "Synchronize clients" sends its commands one at a time, as there is no `/multiline`. DanNet or EQBC counts as loaded when its commands exist.
- Another plugin that already sized a spawn keeps it until it lets go or unloads.
