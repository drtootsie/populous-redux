# Populous Redux

*Populous*-style Terrain Sculpting & Tribal Conquest God-Game built in **C++20 + SDL2** targeting **Linux, Windows, and Xbox One Dev Mode (`.appx`)**.

## Core Loop
- **Raise & Lower Terrain:** Sculpt flat plateaus with `LT`/`RT` (or Mouse/Keys) so followers build huts, upgrade to castles, and multiply.
- **Mana & Tribal Growth:** Followers generate Mana; higher population fuels stronger miracles.
- **Disasters & Armageddon:** Cast Swamp, Volcano, Earthquake, Flood, Lightning, and final Armageddon.
- **Island Conquest & Achievements (`SDL_GetPrefPath()`).**

## Build (Linux)
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j
./build/populous_redux
```
