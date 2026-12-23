#pragma once

#include <SFML/Graphics/Drawable.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/RenderStates.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/Graphics/VertexArray.hpp>

#include <tmxlite/Map.hpp>
#include <tmxlite/ObjectGroup.hpp>
#include <tmxlite/TileLayer.hpp>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <string>
#include <vector>

class TiledMapRenderer final : public sf::Drawable
{
public:
	TiledMapRenderer() = default;
	~TiledMapRenderer() override = default;

	TiledMapRenderer(const TiledMapRenderer&) = delete;
	TiledMapRenderer& operator=(const TiledMapRenderer&) = delete;

	// Loads a TMX map and all image files referenced by its tilesets and image layers.
	bool load(const std::string& mapPath);
	void clear();

	bool isLoaded() const { return m_loaded; }
	const std::string& getLastError() const { return m_lastError; }

	const tmx::Map& getMap() const { return m_map; }

	// Returns a parsed layer by name. Nested group layers are searched recursively.
	// Example for collision or other whole-layer logic:
	// const tmx::Layer* layer = tiledMap.getLayer("Collision");
	// if (layer && layer->getType() == tmx::Layer::Type::Tile)
	// {
	//     const auto& tiles = layer->getLayerAs<tmx::TileLayer>().getTiles();
	//     // Inspect every tile in this layer here.
	// }
	const tmx::Layer* getLayer(const std::string& layerName) const;

	// Convenience lookup when the named layer is known to be a tile layer.
	const tmx::TileLayer* getTileLayer(const std::string& layerName) const;

	// Iterates every tile in a named tile layer and calls callback(tile, cellX, cellY).
	// Example:
	// tiledMap.forEachTileInLayer("Ground", [](const tmx::TileLayer::Tile& tile, int x, int y)
	// {
	//     if (tile.ID != 0 && x > 3 && y > 3)
	//     {
	//         std::cout << "tile at (" << x << ", " << y << ") has ID " << tile.ID << '\n';
	//     }
	// });
	void forEachTileInLayer(const std::string& layerName,
		std::function<void(const tmx::TileLayer::Tile&, int cellX, int cellY)> callback);

	// Iterates every object in a named object layer and calls callback(object).
	// Example:
	// tiledMap.forEachObjectInLayer("NPCs", [](const tmx::Object& object)
	// {
	//     if (object.getName() == "Tree")
	//     {
	//         std::cout << "Tree at " << object.getPosition().x << ", " << object.getPosition().y << '\n';
	//     }
	// });
	void forEachObjectInLayer(const std::string& layerName,
		std::function<void(const tmx::Object&)> callback);

	// The class can be passed directly to sf::RenderWindow::draw().
	void draw(sf::RenderTarget& target, sf::RenderStates states = sf::RenderStates::Default) const override;

private:
	struct TextureResource final
	{
		std::unique_ptr<sf::Texture> texture;
	};

	struct TileBatch final
	{
		std::size_t textureIndex = 0;
		sf::VertexArray vertices{ sf::Triangles };
	};

	struct ShapeBatch final
	{
		sf::VertexArray fill{ sf::Quads };
		sf::VertexArray outline{ sf::LineStrip };
	};

	struct RenderLayer final
	{
		const tmx::Layer* sourceLayer = nullptr;
		std::vector<TileBatch> tileBatches;
		std::vector<ShapeBatch> shapeBatches;

		bool hasImage = false;
		std::size_t imageTextureIndex = 0;
		sf::Vector2f imagePosition;
		sf::Color imageColor = sf::Color::White;
		bool repeatX = false;
		bool repeatY = false;
	};

	static constexpr std::size_t InvalidTexture = (std::numeric_limits<std::size_t>::max)();

	tmx::Map m_map;
	std::vector<TextureResource> m_textures;
	std::map<std::string, std::size_t> m_textureLookup;
	std::vector<RenderLayer> m_renderLayers;
	std::string m_lastError;
	bool m_loaded = false;

	bool buildRenderLayers();
	bool appendLayer(const tmx::Layer& layer, const sf::Vector2f& parentOffset,
		const sf::Color& parentColor);
	bool appendTileLayer(const tmx::Layer& sourceLayer, const tmx::TileLayer& tileLayer,
		const sf::Vector2f& offset, const sf::Color& color);
	bool appendObjectLayer(const tmx::Layer& sourceLayer, const tmx::ObjectGroup& objectLayer,
		const sf::Vector2f& offset, const sf::Color& color);
	bool appendImageLayer(const tmx::Layer& sourceLayer, const sf::Vector2f& offset,
		const sf::Color& color);

	std::size_t loadTexture(const std::string& path);
	const tmx::Tileset* findTileset(std::uint32_t globalTileID) const;
	const tmx::Layer* findLayer(const std::vector<tmx::Layer::Ptr>& layers,
		const std::string& layerName) const;

	static sf::Color combineColor(const sf::Color& parent, const tmx::Colour& tint, float opacity);
	static void applyTileFlips(std::uint8_t flags, sf::Vertex* v0, sf::Vertex* v1,
		sf::Vertex* v2, sf::Vertex* v3, sf::Vertex* v4, sf::Vertex* v5);
};
