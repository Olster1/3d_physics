
static void loadImageStripFromAtlas(Animation *animation, TextureAtlas *atlas, AtlasAsset *asset, int widthPerImage) {
    assert(atlas);
    assert(asset);

    Texture texOnStack = *atlas->texture;
    texOnStack.uv = asset->uv;
    // texOnStack.aspectRatio_h_over_w = asset->aspectRatio_h_over_w;
    texOnStack.width =round((double)atlas->texture->width * (double)(asset->uv.z - asset->uv.x));
    texOnStack.height = round((double)atlas->texture->height * (double)(asset->uv.w - asset->uv.y));

    int count = 0;
    float xAt = 0;
    float startX = (float)atlas->texture->width * asset->uv.x;
    float startY = (float)atlas->texture->height * asset->uv.y;

    float widthTruncated = ((int)(texOnStack.width / widthPerImage))*widthPerImage;
    while(xAt < widthTruncated) {
        Texture *tex = pushStruct(&globalLongTermArena, Texture);
        easyPlatform_copyMemory(tex, &texOnStack, sizeof(Texture));

        tex->uv.x = (xAt + startX) / (double)atlas->texture->width;
        tex->uv.z = ((xAt + startX)  +  (double)widthPerImage) / (double)atlas->texture->width;
        // tex->aspectRatio_h_over_w = ((float)(tex->uvCoords.w - tex->uvCoords.y)*(float)texOnStack.height) / ((float)(tex->uvCoords.z - tex->uvCoords.x)*(float)texOnStack.width);

        easyAnimation_pushFrame(animation, tex);

        xAt += widthPerImage;
        count++;
    }
    assert(animation->frameCount > 0);
}

struct DefaultEntityAnimations {
    Animation idle;
	Animation run;

    Animation runLeft;
    Animation runRight;

    Animation runUp;
    Animation runDown;

    Animation idleLeft;
    Animation idleRight;

    Animation idleUp;
    Animation idleDown;

    Animation hurt;
    Animation death;
    Animation completeDeath; //NOTE: THe animation after it's done a death animation to just static death

    //NOTE: ATTACK
	Animation shoot;
	Animation shootMoving;
};

struct EntityAnimations {
    DefaultEntityAnimations player;
    DefaultEntityAnimations player2;
    DefaultEntityAnimations player3;
    DefaultEntityAnimations player4;
    DefaultEntityAnimations grunt;
    DefaultEntityAnimations boss;
    DefaultEntityAnimations barrell;
    DefaultEntityAnimations explosiveBarrell;
    DefaultEntityAnimations ammo;
    DefaultEntityAnimations playerBullet;
    DefaultEntityAnimations bossBullet;
    DefaultEntityAnimations explosion;
    DefaultEntityAnimations vase;
    DefaultEntityAnimations chest;
    DefaultEntityAnimations key;
    DefaultEntityAnimations clock;
    DefaultEntityAnimations heart;
    DefaultEntityAnimations lockDoor;
    DefaultEntityAnimations spinner;

};

void initEntityAnimations(EntityAnimations *a, TextureAtlas *atlas) {
    ////////// Player Animations ////////////
    loadImageStripFromAtlas(&a->player.idle, atlas, textureAtlas_getItem(atlas, "player_idle.png"), 26);
    loadImageStripFromAtlas(&a->player.run, atlas, textureAtlas_getItem(atlas, "player_run.png"), 26);
    loadImageStripFromAtlas(&a->player.hurt, atlas, textureAtlas_getItem(atlas, "player_hit.png"), 26);
    loadImageStripFromAtlas(&a->player.death, atlas, textureAtlas_getItem(atlas, "player_defeat.png"), 26);
    loadImageStripFromAtlas(&a->player.shootMoving, atlas, textureAtlas_getItem(atlas, "player_run_shoot.png"), 26);
    loadImageStripFromAtlas(&a->player.shoot, atlas, textureAtlas_getItem(atlas, "player_stand_shoot.png"), 26);
    loadImageStripFromAtlas(&a->player.completeDeath, atlas, textureAtlas_getItem(atlas, "player_completeDeath.png"), 26);

    ////////// Player 2 Animations ////////////
    loadImageStripFromAtlas(&a->player2.idle, atlas, textureAtlas_getItem(atlas, "player_idle_yellow.png"), 26);
    loadImageStripFromAtlas(&a->player2.run, atlas, textureAtlas_getItem(atlas, "player_run_yellow.png"), 26);
    loadImageStripFromAtlas(&a->player2.hurt, atlas, textureAtlas_getItem(atlas, "player_hit_yellow.png"), 26);
    loadImageStripFromAtlas(&a->player2.death, atlas, textureAtlas_getItem(atlas, "player_defeat_yellow.png"), 26);
    loadImageStripFromAtlas(&a->player2.shootMoving, atlas, textureAtlas_getItem(atlas, "player_run_shoot_yellow.png"), 26);
    loadImageStripFromAtlas(&a->player2.shoot, atlas, textureAtlas_getItem(atlas, "player_stand_shoot_yellow.png"), 26);
    loadImageStripFromAtlas(&a->player2.completeDeath, atlas, textureAtlas_getItem(atlas, "player_completeDeath_yellow.png"), 26);

    ////////// Grunt Animations ////////////
    loadImageStripFromAtlas(&a->grunt.idle, atlas, textureAtlas_getItem(atlas, "grunt_idle.png"), 26);
    loadImageStripFromAtlas(&a->grunt.run, atlas, textureAtlas_getItem(atlas, "grunt_run.png"), 26);
    loadImageStripFromAtlas(&a->grunt.hurt, atlas, textureAtlas_getItem(atlas, "grunt_hurt.png"), 26);
    loadImageStripFromAtlas(&a->grunt.death, atlas, textureAtlas_getItem(atlas, "grunt_death.png"), 26);
    loadImageStripFromAtlas(&a->grunt.shootMoving, atlas, textureAtlas_getItem(atlas, "grunt_shoot.png"), 26);
    loadImageStripFromAtlas(&a->grunt.shoot, atlas, textureAtlas_getItem(atlas, "grunt_shoot.png"), 26);

    ////////// Boss Animations ////////////
    loadImageStripFromAtlas(&a->boss.idle, atlas, textureAtlas_getItem(atlas, "boss.png"), 64);
    loadImageStripFromAtlas(&a->boss.run, atlas, textureAtlas_getItem(atlas, "boss.png"), 64);
    loadImageStripFromAtlas(&a->boss.hurt, atlas, textureAtlas_getItem(atlas, "boss.png"), 64);
    loadImageStripFromAtlas(&a->boss.death, atlas, textureAtlas_getItem(atlas, "boss.png"), 64);
    loadImageStripFromAtlas(&a->boss.shootMoving, atlas, textureAtlas_getItem(atlas, "boss.png"), 64);
    loadImageStripFromAtlas(&a->boss.shoot, atlas, textureAtlas_getItem(atlas, "boss.png"), 64);

    // loadImageStripFromAtlas(&a->boss.idle, atlas, textureAtlas_getItem(atlas, "storm.png"), 254);
    // loadImageStripFromAtlas(&a->boss.run, atlas, textureAtlas_getItem(atlas, "storm.png"), 254);
    // loadImageStripFromAtlas(&a->boss.hurt, atlas, textureAtlas_getItem(atlas, "storm.png"), 254);
    // loadImageStripFromAtlas(&a->boss.death, atlas, textureAtlas_getItem(atlas, "storm.png"), 254);
    // loadImageStripFromAtlas(&a->boss.shootMoving, atlas, textureAtlas_getItem(atlas, "storm.png"), 254);
    // loadImageStripFromAtlas(&a->boss.shoot, atlas, textureAtlas_getItem(atlas, "storm.png"), 254);

    ///////// Props //////////
    loadImageStripFromAtlas(&a->ammo.idle, atlas, textureAtlas_getItem(atlas, "ammo.png"), 16);
    loadImageStripFromAtlas(&a->barrell.idle, atlas, textureAtlas_getItem(atlas, "barrel.png"), 13);
    loadImageStripFromAtlas(&a->explosiveBarrell.idle, atlas, textureAtlas_getItem(atlas, "red_barrel.png"), 13);
    loadImageStripFromAtlas(&a->playerBullet.idle, atlas, textureAtlas_getItem(atlas, "weapon_bullet.png"), 8);
    loadImageStripFromAtlas(&a->bossBullet.idle, atlas, textureAtlas_getItem(atlas, "boss_bullet.png"), 32);
    loadImageStripFromAtlas(&a->explosion.idle, atlas, textureAtlas_getItem(atlas, "explosion.png"), 48);
    loadImageStripFromAtlas(&a->vase.idle, atlas, textureAtlas_getItem(atlas, "vase.png"), 16);
    loadImageStripFromAtlas(&a->vase.hurt, atlas, textureAtlas_getItem(atlas, "vase.png"), 16);
    loadImageStripFromAtlas(&a->vase.death, atlas, textureAtlas_getItem(atlas, "vase_break.png"), 16);
    loadImageStripFromAtlas(&a->key.idle, atlas, textureAtlas_getItem(atlas, "key_float.png"), 16);
    loadImageStripFromAtlas(&a->clock.idle, atlas, textureAtlas_getItem(atlas, "clock.png"), 23);
    loadImageStripFromAtlas(&a->heart.idle, atlas, textureAtlas_getItem(atlas, "heart.png"), 32);

    //NOTE: Chest animations
    loadImageStripFromAtlas(&a->chest.idle, atlas, textureAtlas_getItem(atlas, "chest.png"), 16);
    loadImageStripFromAtlas(&a->chest.run, atlas, textureAtlas_getItem(atlas, "chest_opening.png"), 16);
    loadImageStripFromAtlas(&a->chest.hurt, atlas, textureAtlas_getItem(atlas, "chest_open.png"), 16);

    //NOTE: Spinner animations
    loadImageStripFromAtlas(&a->spinner.idle, atlas, textureAtlas_getItem(atlas, "spinner.png"), 32);
    loadImageStripFromAtlas(&a->spinner.hurt, atlas, textureAtlas_getItem(atlas, "spinner_hurt.png"), 32);
    loadImageStripFromAtlas(&a->spinner.death, atlas, textureAtlas_getItem(atlas, "spinner_death.png"), 32);

    //NOTE: Locked Door animations
    loadImageStripFromAtlas(&a->lockDoor.idle, atlas, textureAtlas_getItem(atlas, "ironGate.png"), 32);
    loadImageStripFromAtlas(&a->lockDoor.run, atlas, textureAtlas_getItem(atlas, "ironGate_open.png"), 32);
    loadImageStripFromAtlas(&a->lockDoor.hurt, atlas, textureAtlas_getItem(atlas, "ironGate_open.png"), 32);




}