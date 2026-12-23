# TiledMapRenderer

`TiledMapRenderer` loads a Tiled `.tmx` map with tmxlite and draws it with SFML 2.6.1. The project vendors tmxlite v1.4.5 under `tmxlite/`, so no separate tmxlite installation or library build is required.

## Basic use

```cpp
#include "TiledMapRenderer.h"

TiledMapRenderer map;
if (!map.load("Maps/level.tmx"))
{
	std::cerr << map.getLastError() << std::endl;
}

// In the render loop:
window.draw(map);
```

Keep the `.tmx` file, external `.tsx` tilesets, and their image files in the same relative layout exported by Tiled. tmxlite resolves those files relative to the map and tileset locations.

## Accessing a whole layer

The renderer searches nested group layers by name. Use this for collision, triggers, spawn points, or other game logic:

```cpp
const tmx::TileLayer* collisionLayer = map.getTileLayer("Collision");
if (collisionLayer != nullptr)
{
	for (const tmx::TileLayer::Tile& tile : collisionLayer->getTiles())
	{
		// Inspect tile.ID and tile.flipFlags here.
	}
}
```

Use `getLayer("LayerName")` when the layer can be a tile, object, image, or group layer. The parsed object data remains available through `getMap()` and the returned tmxlite layer.

## Supported rendering

- Orthogonal finite and infinite tile layers.
- Multiple tilesets and external `.tsx` files.
- Collection-of-images tilesets.
- Tile horizontal, vertical, and diagonal flips.
- Layer visibility, opacity, tint, offsets, and nested group layers.
- Image layers, including repeated image layers.

Object layers are parsed and available for gameplay code but are not automatically drawn because their rectangles, polygons, polylines, and text are game/editor data rather than a single texture. Isometric, staggered, and hexagonal maps are rejected with an error instead of being rendered with incorrect coordinates.

## Visual Studio setup

The project includes the tmxlite `.cpp` files in `ConsoleApplication1.vcxproj` and adds `tmxlite/tmxlite/include` to the include path. Build the x64 configuration with the existing SFML 2.6.1 libraries. The matching SFML DLLs must be beside the executable at runtime, as with the rest of the SFML project.

The sample integration in `Main.cpp` looks for `Maps/level.tmx`. Change `tiledMapPath` to your map, or remove that optional integration and use `TiledMapRenderer` from another game state.

## Dependency notice

The parser source in `tmxlite/` is tmxlite v1.4.5 and retains its original zlib license in `tmxlite/LICENSE`.
