struct TileMapCoords {
    int x;
    int y;
};


static TileMapCoords global_tileLookup[16] = {
    {3, 3}, // 0000 - No beach tiles
    {3, 2}, // 0001 - Top
    {3, 0}, // 0010 - Bottom
    {3, 1}, // 0011 - Top & Bottom
    {0, 3}, // 0100 - Right
    {0, 2}, // 0101 - Top & Right
    {0, 0}, // 0110 - Bottom & Right
    {0, 1}, // 0111 - Top, Bottom, Right
    {2, 3}, // 1000 - Left
    {2, 2}, // 1001 - Top & Left
    {2, 0}, // 1010 - Bottom & Left
    {2, 1}, // 1011 - Top, Bottom, Left
    {1, 3}, // 1100 - Left & Right
    {1, 2}, // 1101 - Top, Right, Left
    {1, 0}, // 1110 - Bottom, Right, Left
    {1, 1}  // 1111 - Surrounded by beach tiles
};

static TileMapCoords global_tileLookup_elevated[16] = {
    {3, 4}, // 0000 - No beach tiles
    {3, 2}, // 0001 - Top
    {3, 0}, // 0010 - Bottom
    {3, 1}, // 0011 - Top & Bottom
    {0, 4}, // 0100 - Right
    {0, 2}, // 0101 - Top & Right
    {0, 0}, // 0110 - Bottom & Right
    {0, 1}, // 0111 - Top, Bottom, Right
    {2, 4}, // 1000 - Left
    {2, 2}, // 1001 - Top & Left
    {2, 0}, // 1010 - Bottom & Left
    {2, 1}, // 1011 - Top, Bottom, Left
    {1, 4}, // 1100 - Left & Right
    {1, 2}, // 1101 - Top, Right, Left
    {1, 0}, // 1110 - Bottom, Right, Left
    {1, 1}  // 1111 - Surrounded by beach tiles
};

struct TileSet {
	Texture **tiles;
	int count;

	int countX;
	int countY;

	int tileSizeX;
	int tileSizeY;
};

struct MapTileSets {
    TileSet grass;
    TileSet cave;
};

TileSet buildTileSet(Texture **tiles, int count, int countX, int countY, int tileSizeX, int tileSizeY) {
	TileSet result = {};

	result.tiles = tiles;
	result.count = count;

	result.countX = countX;
	result.countY = countY;

	result.tileSizeX = tileSizeX;
	result.tileSizeY = tileSizeY;

	return result;
}

Texture *getTileTexture(TileSet *tileSet, TileMapCoords t) {

	int indexIntoArray = t.x + (tileSet->countX*t.y);
	assert(indexIntoArray < tileSet->count);
	assert(indexIntoArray >= 0);
	Texture *sprite = tileSet->tiles[indexIntoArray];

	return sprite;
}

Texture ** loadTileSet(char *filename_full_utf8, int widthPerImage, int heightPerImage, Arena *arena, int *finalCount, int *countX, int *countY) {
	Texture *texOnStack = platform_loadImage(filename_full_utf8, &globalLongTermArena);

	int count = 0;

	float xAt = 0;
    float yAt = 0;

    int bestCountX = 0;

    int maxTileCount = 128;
    Texture **tileSet = pushArray(arena, maxTileCount, Texture *);

	float widthTruncated = ((int)(texOnStack->width / widthPerImage))*widthPerImage;
    float heightTruncated = ((int)(texOnStack->height / heightPerImage))*heightPerImage;
    while(yAt < heightTruncated) {
        while(xAt < widthTruncated) {
            Texture *tex = pushStruct(&globalLongTermArena, Texture);
            easyPlatform_copyMemory(tex, texOnStack, sizeof(Texture));

            tex->uv.x = xAt / texOnStack->width;
            tex->uv.y = yAt / texOnStack->height;

            xAt += widthPerImage;

            tex->uv.z = xAt / texOnStack->width;
            tex->uv.w = (yAt + heightPerImage) / texOnStack->height;

            assert(count < maxTileCount);

            tileSet[count] = tex;

            count++;

            (*countX)++;
        }
        yAt += heightPerImage;
        xAt = 0;
        if(*countX > bestCountX) {
            bestCountX = *countX;
        }
        *countX = 0;

        (*countY)++;
    }

    *countX = bestCountX;

    *finalCount = count;

    return tileSet;
}

TileSet loadTileSet(char *fileName, int size) {
    int tileCount = 0;
	int countX = 0;
	int countY = 0;
	Texture ** tiles = loadTileSet(fileName, size, size, &globalLongTermArena, &tileCount, &countX, &countY);
	return buildTileSet(tiles, tileCount, countX, countY, size, size);
}