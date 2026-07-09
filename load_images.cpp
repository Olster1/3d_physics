struct ImageFiles {
    Texture *whiteImage;
    Texture *ammo;
    Texture *clock;
    Texture *heart;
    Texture *shadow;

    Texture *bgTrees1;
    Texture *bgTrees2;
    Texture *bgTrees3;
    Texture *bgTrees4;
    Texture *bgTrees5;
    Texture *bgTrees6;
};

void loadImages(ImageFiles *imageFiles, TextureAtlas *textureAtlas) {
    imageFiles->ammo = textureAtlas_getItemAsTexture(textureAtlas, "ammo.png", &globalLongTermArena);
    imageFiles->clock = textureAtlas_getItemAsTexture(textureAtlas, "clock.png", &globalLongTermArena);
    imageFiles->shadow = textureAtlas_getItemAsTexture(textureAtlas, "shadow.png", &globalLongTermArena);
    imageFiles->heart = textureAtlas_getItemAsTexture(textureAtlas, "heart.png", &globalLongTermArena);

    //NOTE: Background parralax images
    imageFiles->bgTrees1 = textureAtlas_getItemAsTexture(textureAtlas, "jungle_paralax_bg1.png", &globalLongTermArena);
    imageFiles->bgTrees2 = textureAtlas_getItemAsTexture(textureAtlas, "jungle_bg_trees.png", &globalLongTermArena);
    imageFiles->bgTrees3 = textureAtlas_getItemAsTexture(textureAtlas, "jungle_tree1_bg.png", &globalLongTermArena);
    imageFiles->bgTrees4 = textureAtlas_getItemAsTexture(textureAtlas, "jungle_tree1.png", &globalLongTermArena);
    imageFiles->bgTrees5 = textureAtlas_getItemAsTexture(textureAtlas, "jungle_tree2_bg.png", &globalLongTermArena);
    imageFiles->bgTrees6 = textureAtlas_getItemAsTexture(textureAtlas, "jungle_tree2.png", &globalLongTermArena);

    imageFiles->whiteImage = platform_loadImage("./assets/images/white.png", &globalLongTermArena);

    global_white_image = imageFiles->whiteImage;
}