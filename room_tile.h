enum RoomTileType {
    ROOM_TILE_TYPE_GRASS,
    ROOM_TILE_TYPE_STONE,
};

char* global_roomTypeNames[] = {
        "Safety", "Cover", "Skirmish", "Hazard",
        "Ambush", "Elite", "Boss Easy", "Boss Hard",
        "Overworld",
    };

enum RoomType {
    ROOM_TYPE_SAFETY,
    ROOM_TYPE_COVER,
    ROOM_TYPE_SKIRMISH,
    ROOM_TYPE_HAZARD,
    ROOM_TYPE_AMBUSH,
    ROOM_TYPE_ELITE,
    ROOM_TYPE_BOSS_EASY,
    ROOM_TYPE_BOSS_HARD,
    ROOM_TYPE_OVERWORLD,
    ROOM_COUNT
};

struct Tile {
    bool useTopTile;
    TileMapCoords topTile;
    TileMapCoords bottomTile;

    List<u32> collisionEntityIds;
    List<u32> allEntityIds;
};