#include "TiledMapRenderer.h"

#include <SFML/Graphics/Image.hpp>
#include <SFML/Graphics/Sprite.hpp>

#include <tmxlite/ImageLayer.hpp>
#include <tmxlite/LayerGroup.hpp>
#include <tmxlite/ObjectGroup.hpp>
#include <tmxlite/Tileset.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <utility>

namespace
{
	sf::Vector2f toVector2f(const tmx::Vector2i& value)
	{
		return sf::Vector2f(static_cast<float>(value.x), static_cast<float>(value.y));
	}

	sf::Color multiplyColor(const sf::Color& left, const sf::Color& right)
	{
		return sf::Color(
			static_cast<sf::Uint8>((static_cast<unsigned>(left.r) * right.r) / 255u),
			static_cast<sf::Uint8>((static_cast<unsigned>(left.g) * right.g) / 255u),
			static_cast<sf::Uint8>((static_cast<unsigned>(left.b) * right.b) / 255u),
			static_cast<sf::Uint8>((static_cast<unsigned>(left.a) * right.a) / 255u));
	}
}

bool TiledMapRenderer::load(const std::string& mapPath)
{
	clear();

	if (!m_map.load(mapPath))
	{
		m_lastError = "Could not load TMX map: " + mapPath;
		return false;
	}

	if (m_map.getOrientation() != tmx::Orientation::Orthogonal)
	{
		const std::string error = "Only orthogonal Tiled maps are supported by TiledMapRenderer: " + mapPath;
		clear();
		m_lastError = error;
		return false;
	}

	if (!buildRenderLayers())
	{
		return false;
	}

	m_loaded = true;
	return true;
}

void TiledMapRenderer::clear()
{
	m_loaded = false;
	m_renderLayers.clear();
	m_textureLookup.clear();
	m_textures.clear();
	m_map = tmx::Map();
	m_lastError.clear();
}

const tmx::Layer* TiledMapRenderer::getLayer(const std::string& layerName) const
{
	return findLayer(m_map.getLayers(), layerName);
}

const tmx::TileLayer* TiledMapRenderer::getTileLayer(const std::string& layerName) const
{
	const tmx::Layer* layer = getLayer(layerName);
	if (layer == nullptr || layer->getType() != tmx::Layer::Type::Tile)
	{
		return nullptr;
	}

	return &layer->getLayerAs<tmx::TileLayer>();
}

void TiledMapRenderer::forEachTileInLayer(const std::string& layerName,
	std::function<void(const tmx::TileLayer::Tile&, int cellX, int cellY)> callback)
{
	if (!m_loaded || !callback)
	{
		return;
	}

	const tmx::Layer* layer = getLayer(layerName);
	if (layer == nullptr || layer->getType() != tmx::Layer::Type::Tile)
	{
		return;
	}

	const tmx::TileLayer& tileLayer = layer->getLayerAs<tmx::TileLayer>();
	const std::vector<tmx::TileLayer::Tile>& tiles = tileLayer.getTiles();
	if (!tiles.empty())
	{
		const unsigned int columns = layer->getSize().x > 0 ? layer->getSize().x : m_map.getTileCount().x;
		if (columns == 0)
		{
			return;
		}

		for (std::size_t index = 0; index < tiles.size(); ++index)
		{
			const int cellX = static_cast<int>(index % columns);
			const int cellY = static_cast<int>(index / columns);
			callback(tiles[index], cellX, cellY);
		}
		return;
	}

	for (const tmx::TileLayer::Chunk& chunk : tileLayer.getChunks())
	{
		for (std::size_t index = 0; index < chunk.tiles.size(); ++index)
		{
			const int cellX = chunk.position.x + static_cast<int>(index % chunk.size.x);
			const int cellY = chunk.position.y + static_cast<int>(index / chunk.size.x);
			callback(chunk.tiles[index], cellX, cellY);
		}
	}
}

void TiledMapRenderer::forEachObjectInLayer(const std::string& layerName,
	std::function<void(const tmx::Object&)> callback)
{
	if (!m_loaded || !callback)
	{
		return;
	}

	const tmx::Layer* layer = getLayer(layerName);
	if (layer == nullptr || layer->getType() != tmx::Layer::Type::Object)
	{
		return;
	}

	const tmx::ObjectGroup& objectGroup = layer->getLayerAs<tmx::ObjectGroup>();
	for (const tmx::Object& object : objectGroup.getObjects())
	{
		callback(object);
	}
}

void TiledMapRenderer::draw(sf::RenderTarget& target, sf::RenderStates states) const
{
	if (!m_loaded)
	{
		return;
	}

	for (const RenderLayer& layer : m_renderLayers)
	{
		for (const TileBatch& batch : layer.tileBatches)
		{
			if (batch.textureIndex >= m_textures.size() ||
				!m_textures[batch.textureIndex].texture || batch.vertices.getVertexCount() == 0)
			{
				continue;
			}

			sf::RenderStates tileStates = states;
			tileStates.texture = m_textures[batch.textureIndex].texture.get();
			target.draw(batch.vertices, tileStates);
		}

		for (const ShapeBatch& batch : layer.shapeBatches)
		{
			if (batch.fill.getVertexCount() > 0)
			{
				target.draw(batch.fill, states);
			}
			if (batch.outline.getVertexCount() > 0)
			{
				target.draw(batch.outline, states);
			}
		}

		if (layer.hasImage && layer.imageTextureIndex < m_textures.size() &&
			m_textures[layer.imageTextureIndex].texture)
		{
			const sf::Texture& texture = *m_textures[layer.imageTextureIndex].texture;
			const sf::Vector2u textureSize = texture.getSize();
			if (textureSize.x == 0 || textureSize.y == 0)
			{
				continue;
			}

			sf::Sprite sprite(texture);
			sprite.setColor(layer.imageColor);

			const tmx::FloatRect mapBounds = m_map.getBounds();
			const unsigned int xCount = layer.repeatX
				? (std::max)(1u, static_cast<unsigned int>(std::ceil(
					mapBounds.width / static_cast<float>(textureSize.x))))
				: 1u;
			const unsigned int yCount = layer.repeatY
				? (std::max)(1u, static_cast<unsigned int>(std::ceil(
					mapBounds.height / static_cast<float>(textureSize.y))))
				: 1u;

			sf::RenderStates imageStates = states;
			imageStates.texture = &texture;
			for (unsigned int y = 0; y < yCount; ++y)
			{
				for (unsigned int x = 0; x < xCount; ++x)
				{
					sprite.setPosition(
						layer.imagePosition.x + static_cast<float>(x * textureSize.x),
						layer.imagePosition.y + static_cast<float>(y * textureSize.y));
					target.draw(sprite, imageStates);
					if (!layer.repeatX)
					{
						break;
					}
				}
				if (!layer.repeatY)
				{
					break;
				}
			}
		}
	}
}

bool TiledMapRenderer::buildRenderLayers()
{
	const sf::Vector2f offset;
	const sf::Color color = sf::Color::White;

	for (const auto& layer : m_map.getLayers())
	{
		if (!appendLayer(*layer, offset, color))
		{
			return false;
		}
	}

	return true;
}

bool TiledMapRenderer::appendLayer(const tmx::Layer& layer, const sf::Vector2f& parentOffset,
	const sf::Color& parentColor)
{
	if (!layer.getVisible())
	{
		return true;
	}

	const sf::Vector2f offset = parentOffset + toVector2f(layer.getOffset());
	const sf::Color color = combineColor(parentColor, layer.getTintColour(), layer.getOpacity());

	switch (layer.getType())
	{
	case tmx::Layer::Type::Tile:
		return appendTileLayer(layer, layer.getLayerAs<tmx::TileLayer>(), offset, color);

	case tmx::Layer::Type::Image:
		return appendImageLayer(layer, offset, color);

	case tmx::Layer::Type::Object:
		return appendObjectLayer(layer, layer.getLayerAs<tmx::ObjectGroup>(), offset, color);

	case tmx::Layer::Type::Group:
	{
		const tmx::LayerGroup& group = layer.getLayerAs<tmx::LayerGroup>();
		for (const auto& child : group.getLayers())
		{
			if (!appendLayer(*child, offset, color))
			{
				return false;
			}
		}
		return true;
	}

	}

	return true;
}

bool TiledMapRenderer::appendObjectLayer(const tmx::Layer& sourceLayer,
	const tmx::ObjectGroup& objectLayer, const sf::Vector2f& offset, const sf::Color& color)
{
	RenderLayer renderLayer;
	renderLayer.sourceLayer = &sourceLayer;

	const auto addObjectTile = [this, &renderLayer, &offset, &color](const tmx::Object& object)
	{
		const std::uint32_t tileID = object.getTileID();
		if (!object.visible() || tileID == 0)
		{
			return;
		}

		const tmx::Tileset* tileset = findTileset(tileID);
		if (tileset == nullptr || tileset->getTileCount() == 0 ||
			tileset->getTiles().empty() || tileset->getLastGID() < tileID)
		{
			return;
		}

		const tmx::Tileset::Tile* tileInfo = tileset->getTile(tileID);
		if (tileInfo == nullptr || tileInfo->imagePath.empty())
		{
			return;
		}

		const std::size_t textureIndex = loadTexture(tileInfo->imagePath);
		if (textureIndex == InvalidTexture || textureIndex >= m_textures.size() ||
			!m_textures[textureIndex].texture)
		{
			return;
		}

		tmx::Vector2u imageSize = tileInfo->imageSize;
		if (imageSize.x == 0 || imageSize.y == 0)
		{
			imageSize = tileset->getTileSize();
		}
		if (imageSize.x == 0 || imageSize.y == 0)
		{
			return;
		}

		const sf::Texture& texture = *m_textures[textureIndex].texture;
		const sf::Vector2u textureSize = texture.getSize();
		const unsigned int right = tileInfo->imagePosition.x + imageSize.x;
		const unsigned int bottom = tileInfo->imagePosition.y + imageSize.y;
		if (right > textureSize.x || bottom > textureSize.y)
		{
			return;
		}

		TileBatch* batch = nullptr;
		if (!renderLayer.tileBatches.empty() &&
			renderLayer.tileBatches.back().textureIndex == textureIndex)
		{
			batch = &renderLayer.tileBatches.back();
		}
		else
		{
			renderLayer.tileBatches.emplace_back();
			renderLayer.tileBatches.back().textureIndex = textureIndex;
			batch = &renderLayer.tileBatches.back();
		}

		const tmx::FloatRect objectBounds = object.getAABB();
		const float objectWidth = objectBounds.width > 0.f
			? objectBounds.width
			: static_cast<float>(imageSize.x);
		const float objectHeight = objectBounds.height > 0.f
			? objectBounds.height
			: static_cast<float>(imageSize.y);
		const sf::Vector2f anchor(
			object.getPosition().x + offset.x,
			object.getPosition().y + offset.y);
		const sf::Vector2f position(
			anchor.x + static_cast<float>(tileset->getTileOffset().x),
			anchor.y - objectHeight + static_cast<float>(tileset->getTileOffset().y));
		const sf::Vector2f tileSize(objectWidth, objectHeight);
		const sf::Vector2f texturePosition(
			static_cast<float>(tileInfo->imagePosition.x),
			static_cast<float>(tileInfo->imagePosition.y));

		const float radians = object.getRotation() * 0.01745329251994329577f;
		const float cosine = std::cos(radians);
		const float sine = std::sin(radians);
		const auto transformPoint = [anchor, cosine, sine](const sf::Vector2f& point)
		{
			const sf::Vector2f relative = point - anchor;
			return anchor + sf::Vector2f(
				relative.x * cosine - relative.y * sine,
				relative.x * sine + relative.y * cosine);
		};

		const sf::Vector2f topLeft = transformPoint(position);
		const sf::Vector2f topRight = transformPoint(position + sf::Vector2f(tileSize.x, 0.f));
		const sf::Vector2f bottomRight = transformPoint(position + tileSize);
		const sf::Vector2f bottomLeft = transformPoint(position + sf::Vector2f(0.f, tileSize.y));

		sf::Vertex vertices[6] =
		{
			sf::Vertex(topLeft, color, texturePosition),
			sf::Vertex(topRight, color,
				texturePosition + sf::Vector2f(static_cast<float>(imageSize.x), 0.f)),
			sf::Vertex(bottomRight, color, texturePosition + sf::Vector2f(
			static_cast<float>(imageSize.x), static_cast<float>(imageSize.y))),
			sf::Vertex(topLeft, color, texturePosition),
			sf::Vertex(bottomRight, color, texturePosition + sf::Vector2f(
			static_cast<float>(imageSize.x), static_cast<float>(imageSize.y))),
			sf::Vertex(bottomLeft, color,
				texturePosition + sf::Vector2f(0.f, static_cast<float>(imageSize.y)))
		};

		applyTileFlips(object.getFlipFlags(), &vertices[0], &vertices[1], &vertices[2],
			&vertices[3], &vertices[4], &vertices[5]);
		for (const sf::Vertex& vertex : vertices)
		{
			batch->vertices.append(vertex);
		}
	};

	const auto addObjectRectangle = [&renderLayer, &offset, &color, &objectLayer](
		const tmx::Object& object)
	{
		if (!object.visible() || object.getTileID() != 0 ||
			object.getShape() != tmx::Object::Shape::Rectangle)
		{
			return;
		}

		const tmx::FloatRect bounds = object.getAABB();
		if (bounds.width <= 0.f || bounds.height <= 0.f)
		{
			return;
		}

		const sf::Vector2f topLeft(bounds.left + offset.x, bounds.top + offset.y);
		const sf::Vector2f size(bounds.width, bounds.height);
		const sf::Vector2f center = topLeft + size * 0.5f;
		const float radians = object.getRotation() * 0.01745329251994329577f;
		const float cosine = std::cos(radians);
		const float sine = std::sin(radians);
		const auto rotatePoint = [center, cosine, sine](const sf::Vector2f& point)
		{
			const sf::Vector2f relative = point - center;
			return center + sf::Vector2f(
				relative.x * cosine - relative.y * sine,
				relative.x * sine + relative.y * cosine);
		};

		const sf::Vector2f corners[4] =
		{
			rotatePoint(topLeft),
			rotatePoint(topLeft + sf::Vector2f(size.x, 0.f)),
			rotatePoint(topLeft + size),
			rotatePoint(topLeft + sf::Vector2f(0.f, size.y))
		};

		const tmx::Colour& objectLayerColour = objectLayer.getColour();
		const sf::Color outlineColor = multiplyColor(color,
			sf::Color(objectLayerColour.r, objectLayerColour.g, objectLayerColour.b,
				objectLayerColour.a));
		sf::Color fillColor = outlineColor;
		fillColor.a = static_cast<sf::Uint8>(outlineColor.a / 4u);

		ShapeBatch shapeBatch;
		for (const sf::Vector2f& corner : corners)
		{
			shapeBatch.fill.append(sf::Vertex(corner, fillColor));
		}
		shapeBatch.outline.append(sf::Vertex(corners[0], outlineColor));
		shapeBatch.outline.append(sf::Vertex(corners[1], outlineColor));
		shapeBatch.outline.append(sf::Vertex(corners[2], outlineColor));
		shapeBatch.outline.append(sf::Vertex(corners[3], outlineColor));
		shapeBatch.outline.append(sf::Vertex(corners[0], outlineColor));
		renderLayer.shapeBatches.push_back(std::move(shapeBatch));
	};

	std::vector<const tmx::Object*> objects;
	objects.reserve(objectLayer.getObjects().size());
	for (const tmx::Object& object : objectLayer.getObjects())
	{
		objects.push_back(&object);
	}

	if (objectLayer.getDrawOrder() == tmx::ObjectGroup::DrawOrder::TopDown)
	{
		std::stable_sort(objects.begin(), objects.end(),
			[](const tmx::Object* left, const tmx::Object* right)
			{
				return left->getPosition().y < right->getPosition().y;
			});
	}

	for (const tmx::Object* object : objects)
	{
		addObjectTile(*object);
		addObjectRectangle(*object);
	}

	if (!renderLayer.tileBatches.empty() || !renderLayer.shapeBatches.empty())
	{
		m_renderLayers.push_back(std::move(renderLayer));
	}
	return true;
}

bool TiledMapRenderer::appendTileLayer(const tmx::Layer& sourceLayer,
	const tmx::TileLayer& tileLayer, const sf::Vector2f& offset, const sf::Color& color)
{
	RenderLayer renderLayer;
	renderLayer.sourceLayer = &sourceLayer;

	const tmx::Vector2u mapTileSize = m_map.getTileSize();
	if (mapTileSize.x == 0 || mapTileSize.y == 0)
	{
		m_lastError = "The TMX map has an invalid tile size.";
		return false;
	}

	const auto addTile = [this, &renderLayer, &offset, &color, mapTileSize](
		const tmx::TileLayer::Tile& tile, int cellX, int cellY) -> bool
	{
		if (tile.ID == 0)
		{
			return true;
		}

		const tmx::Tileset* tileset = findTileset(tile.ID);
		if (tileset == nullptr || tileset->getTileCount() == 0 ||
			tileset->getTiles().empty() || tileset->getLastGID() < tile.ID)
		{
			m_lastError = "No tileset contains global tile ID " + std::to_string(tile.ID) + ".";
			return true;
		}

		const tmx::Tileset::Tile* tileInfo = tileset->getTile(tile.ID);
		if (tileInfo == nullptr)
		{
			m_lastError = "Could not resolve global tile ID " + std::to_string(tile.ID) + ".";
			return true;
		}

		const std::string& imagePath = tileInfo->imagePath.empty()
			? tileset->getImagePath()
			: tileInfo->imagePath;
		if (imagePath.empty())
		{
			m_lastError = "Tile ID " + std::to_string(tile.ID) + " has no image.";
			return true;
		}

		const std::size_t textureIndex = loadTexture(imagePath);
		if (textureIndex == InvalidTexture)
		{
			return true;
		}

		tmx::Vector2u imageSize = tileInfo->imageSize;
		if (imageSize.x == 0 || imageSize.y == 0)
		{
			imageSize = tileset->getTileSize();
		}

		if (textureIndex >= m_textures.size() || !m_textures[textureIndex].texture)
		{
			m_lastError = "Could not access texture for tile ID " + std::to_string(tile.ID) + ".";
			return true;
		}

		const sf::Texture& texture = *m_textures[textureIndex].texture;
		const sf::Vector2u textureSize = texture.getSize();
		const unsigned int right = tileInfo->imagePosition.x + imageSize.x;
		const unsigned int bottom = tileInfo->imagePosition.y + imageSize.y;
		if (imageSize.x == 0 || imageSize.y == 0 || right > textureSize.x || bottom > textureSize.y)
		{
			m_lastError = "Tile image rectangle is outside texture '" + imagePath + "'.";
			return true;
		}

		TileBatch* batch = nullptr;
		if (!renderLayer.tileBatches.empty() &&
			renderLayer.tileBatches.back().textureIndex == textureIndex)
		{
			batch = &renderLayer.tileBatches.back();
		}
		else
		{
			renderLayer.tileBatches.emplace_back();
			renderLayer.tileBatches.back().textureIndex = textureIndex;
			batch = &renderLayer.tileBatches.back();
		}

		const float tileWidth = static_cast<float>(imageSize.x);
		const float tileHeight = static_cast<float>(imageSize.y);
		const float x = static_cast<float>(cellX) * static_cast<float>(mapTileSize.x) + offset.x +
			static_cast<float>(tileset->getTileOffset().x);
		const float y = static_cast<float>(cellY) * static_cast<float>(mapTileSize.y) + offset.y +
			static_cast<float>(mapTileSize.y) - tileHeight +
			static_cast<float>(tileset->getTileOffset().y);

		const sf::Vector2f position(x, y);
		const sf::Vector2f texturePosition(
			static_cast<float>(tileInfo->imagePosition.x),
			static_cast<float>(tileInfo->imagePosition.y));
		const sf::Vector2f textureSizeFloat(tileWidth, tileHeight);

		sf::Vertex vertices[6] =
		{
			sf::Vertex(position, color, texturePosition),
			sf::Vertex(position + sf::Vector2f(tileWidth, 0.f), color,
				texturePosition + sf::Vector2f(tileWidth, 0.f)),
			sf::Vertex(position + textureSizeFloat, color, texturePosition + textureSizeFloat),
			sf::Vertex(position, color, texturePosition),
			sf::Vertex(position + textureSizeFloat, color, texturePosition + textureSizeFloat),
			sf::Vertex(position + sf::Vector2f(0.f, tileHeight), color,
				texturePosition + sf::Vector2f(0.f, tileHeight))
		};

		applyTileFlips(tile.flipFlags, &vertices[0], &vertices[1], &vertices[2],
			&vertices[3], &vertices[4], &vertices[5]);

		for (const sf::Vertex& vertex : vertices)
		{
			batch->vertices.append(vertex);
		}

		return true;
	};

	const std::vector<tmx::TileLayer::Tile>& tiles = tileLayer.getTiles();
	if (!tiles.empty())
	{
		unsigned int columns = sourceLayer.getSize().x;
		if (columns == 0)
		{
			columns = m_map.getTileCount().x;
		}
		if (columns == 0)
		{
			m_lastError = "The TMX tile layer has no usable width.";
			return false;
		}

		for (std::size_t index = 0; index < tiles.size(); ++index)
		{
			const int cellX = static_cast<int>(index % columns);
			const int cellY = static_cast<int>(index / columns);
			if (!addTile(tiles[index], cellX, cellY))
			{
				return false;
			}
		}
	}
	else
	{
		for (const tmx::TileLayer::Chunk& chunk : tileLayer.getChunks())
		{
			for (std::size_t index = 0; index < chunk.tiles.size(); ++index)
			{
				const int cellX = chunk.position.x + static_cast<int>(index % chunk.size.x);
				const int cellY = chunk.position.y + static_cast<int>(index / chunk.size.x);
				if (!addTile(chunk.tiles[index], cellX, cellY))
				{
					return false;
				}
			}
		}
	}

	m_renderLayers.push_back(std::move(renderLayer));
	return true;
}

bool TiledMapRenderer::appendImageLayer(const tmx::Layer& sourceLayer,
	const sf::Vector2f& offset, const sf::Color& color)
{
	const tmx::ImageLayer& imageLayer = sourceLayer.getLayerAs<tmx::ImageLayer>();
	if (imageLayer.getImagePath().empty())
	{
		return true;
	}

	const std::size_t textureIndex = loadTexture(imageLayer.getImagePath());
	if (textureIndex == InvalidTexture)
	{
		return true;
	}

	RenderLayer renderLayer;
	renderLayer.sourceLayer = &sourceLayer;
	renderLayer.hasImage = true;
	renderLayer.imageTextureIndex = textureIndex;
	renderLayer.imagePosition = offset;
	renderLayer.imageColor = color;
	renderLayer.repeatX = imageLayer.hasRepeatX();
	renderLayer.repeatY = imageLayer.hasRepeatY();
	m_renderLayers.push_back(std::move(renderLayer));
	return true;
}

std::size_t TiledMapRenderer::loadTexture(const std::string& path)
{
	const auto existing = m_textureLookup.find(path);
	if (existing != m_textureLookup.end())
	{
		return existing->second;
	}

	TextureResource resource;
	resource.texture.reset(new sf::Texture());
	if (!resource.texture->loadFromFile(path))
	{
		m_lastError = "Could not load map texture: " + path;
		return InvalidTexture;
	}

	resource.texture->setSmooth(false);
	const std::size_t index = m_textures.size();
	m_textures.push_back(std::move(resource));
	m_textureLookup[path] = index;
	return index;
}

const tmx::Tileset* TiledMapRenderer::findTileset(std::uint32_t globalTileID) const
{
	const auto& tilesets = m_map.getTilesets();
	for (auto iterator = tilesets.rbegin(); iterator != tilesets.rend(); ++iterator)
	{
		if (iterator->getFirstGID() == 0 || iterator->getTileCount() == 0 ||
			iterator->getTiles().empty())
		{
			continue;
		}

		if (globalTileID >= iterator->getFirstGID() &&
			globalTileID <= iterator->getLastGID())
		{
			return &(*iterator);
		}
	}

	return nullptr;
}

const tmx::Layer* TiledMapRenderer::findLayer(const std::vector<tmx::Layer::Ptr>& layers,
	const std::string& layerName) const
{
	for (const auto& layer : layers)
	{
		if (layer->getName() == layerName)
		{
			return layer.get();
		}

		if (layer->getType() == tmx::Layer::Type::Group)
		{
			const tmx::LayerGroup& group = layer->getLayerAs<tmx::LayerGroup>();
			const tmx::Layer* nestedLayer = findLayer(group.getLayers(), layerName);
			if (nestedLayer != nullptr)
			{
				return nestedLayer;
			}
		}
	}

	return nullptr;
}

sf::Color TiledMapRenderer::combineColor(const sf::Color& parent, const tmx::Colour& tint,
	float opacity)
{
	const sf::Color tintColor(tint.r, tint.g, tint.b, tint.a);
	sf::Color result = multiplyColor(parent, tintColor);
	const float clampedOpacity = (std::max)(0.f, (std::min)(1.f, opacity));
	result.a = static_cast<sf::Uint8>(result.a * clampedOpacity);
	return result;
}

void TiledMapRenderer::applyTileFlips(std::uint8_t flags, sf::Vertex* v0, sf::Vertex* v1,
	sf::Vertex* v2, sf::Vertex* v3, sf::Vertex* v4, sf::Vertex* v5)
{
	const auto flipY = [](sf::Vertex* a, sf::Vertex* b, sf::Vertex* c,
		sf::Vertex* d, sf::Vertex* e, sf::Vertex* f)
	{
		const float first = a->texCoords.y;
		a->texCoords.y = f->texCoords.y;
		d->texCoords.y = f->texCoords.y;
		f->texCoords.y = first;

		const float third = c->texCoords.y;
		c->texCoords.y = b->texCoords.y;
		e->texCoords.y = b->texCoords.y;
		b->texCoords.y = third;
	};

	const auto flipX = [](sf::Vertex* a, sf::Vertex* b, sf::Vertex* c,
		sf::Vertex* d, sf::Vertex* e, sf::Vertex* f)
	{
		const float first = a->texCoords.x;
		a->texCoords.x = b->texCoords.x;
		d->texCoords.x = b->texCoords.x;
		b->texCoords.x = first;

		const float third = c->texCoords.x;
		c->texCoords.x = f->texCoords.x;
		e->texCoords.x = f->texCoords.x;
		f->texCoords.x = third;
	};

	const auto flipDiagonal = [](sf::Vertex* a, sf::Vertex* b, sf::Vertex* c,
		sf::Vertex* d, sf::Vertex* e, sf::Vertex* f)
	{
		std::swap(c->texCoords, e->texCoords);
		std::swap(a->texCoords, d->texCoords);
		std::swap(b->texCoords, f->texCoords);
	};

	const bool horizontal = (flags & tmx::TileLayer::FlipFlag::Horizontal) != 0;
	const bool vertical = (flags & tmx::TileLayer::FlipFlag::Vertical) != 0;
	const bool diagonal = (flags & tmx::TileLayer::FlipFlag::Diagonal) != 0;

	if (vertical && !horizontal && !diagonal)
	{
		flipY(v0, v1, v2, v3, v4, v5);
	}
	else if (horizontal && !vertical && !diagonal)
	{
		flipX(v0, v1, v2, v3, v4, v5);
	}
	else if (horizontal && vertical && !diagonal)
	{
		flipY(v0, v1, v2, v3, v4, v5);
		flipX(v0, v1, v2, v3, v4, v5);
	}
	else if (diagonal && !horizontal && !vertical)
	{
		flipDiagonal(v0, v1, v2, v3, v4, v5);
	}
	else if (diagonal && vertical && !horizontal)
	{
		flipX(v0, v1, v2, v3, v4, v5);
		flipDiagonal(v0, v1, v2, v3, v4, v5);
	}
	else if (diagonal && horizontal && !vertical)
	{
		flipY(v0, v1, v2, v3, v4, v5);
		flipDiagonal(v0, v1, v2, v3, v4, v5);
	}
	else if (diagonal && horizontal && vertical)
	{
		flipY(v0, v1, v2, v3, v4, v5);
		flipX(v0, v1, v2, v3, v4, v5);
		flipDiagonal(v0, v1, v2, v3, v4, v5);
	}
}
