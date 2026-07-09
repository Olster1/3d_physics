
void editorModeButton(char* label, EditorStateMode mode, EditorStateMode *currentState)
{
    bool isActive = (*currentState == mode);

    // If this button is the active one, highlight it (e.g., use the active header color)
    if (isActive)
    {
        ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyle().Colors[ImGuiCol_HeaderActive]);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGui::GetStyle().Colors[ImGuiCol_HeaderActive]);
    }

    if (ImGui::Button(label))
    {
        *currentState = mode;
    }

    // Clean up the style stack if we pushed colors
    if (isActive)
    {
        ImGui::PopStyleColor(2);
    }
}

  void imgui_deleteConfirmation(GameState *gameState) {
    // BeginPopupModal blocks interaction with all other windows
    if (ImGui::BeginPopupModal("Delete Confirmation", NULL, ImGuiWindowFlags_AlwaysAutoResize)) {

        ImGui::Text("Are you sure you want to delete this file?\nThis action cannot be undone.");
        ImGui::Separator();

        // "Yes" button
        if (ImGui::Button("Yes", ImVec2(120, 0))) {
            platformDeleteFile(gameState->editorState.levelToDelete);

            //NOTE: Remove from the files list
            assert(gameState->editorState.selectedLevelFileNameIndex >= 0);
            gameState->editorState.allLevelMetadata.removeAt(gameState->editorState.selectedLevelFileNameIndex);

            addIMGUIToast("Level Deleted", 2);

            ImGui::CloseCurrentPopup(); // Close the modal
        }

        ImGui::SetItemDefaultFocus(); // Highlights "Yes" as the default action
        ImGui::SameLine();

        // "Cancel" button
        if (ImGui::Button("Cancel", ImVec2(120, 0))) {
            ImGui::CloseCurrentPopup(); // Close the modal without doing anything
            gameState->editorState.levelToDelete = 0;
        }

        ImGui::EndPopup();
        }
    }



  void imgui_saveConfirmation(GameState *gameState) {
    // BeginPopupModal blocks interaction with all other windows
    if (ImGui::BeginPopupModal("Save Confirmation", NULL, ImGuiWindowFlags_AlwaysAutoResize)) {

        ImGui::Text("This file already exists.\nAre you sure you want to overwrite it?\nThis action cannot be undone.");
        ImGui::Separator();

        // "Yes" button
        if (ImGui::Button("Yes", ImVec2(120, 0))) {

            char *levelPath = easy_createString_printf(&globalPerFrameArena, "%s../levels/%s", gameState->exePath, gameState->editorState.levelNameToSave);
            saveLevel_version1_json(gameState, &gameState->entities, levelPath);
            addIMGUIToast("Level Saved", 2);
            ImGui::CloseCurrentPopup(); // Close the modal
        }

        ImGui::SetItemDefaultFocus(); // Highlights "Yes" as the default action
        ImGui::SameLine();

        // "Cancel" button
        if (ImGui::Button("Cancel", ImVec2(120, 0))) {
            ImGui::CloseCurrentPopup(); // Close the modal without doing anything
        }

        ImGui::EndPopup();
        }
    }

void imguiUpdateFrame(GameState *gameState) {

      // Start the Dear ImGui frame
      ImGui_ImplOpenGL3_NewFrame();
      ImGui_ImplSDL3_NewFrame();
      ImGui::NewFrame();

    if(gameState->editorState.gameEditorIsOpen) {
      // 1. Define your data (static so it persists between frames)
        char* names[] = {
            "Grunt", "Barrell", "Explosive", "Chest Time",
            "Chest Key", "Spinner", "Ammo", "Locked Door", "Vase"
        };


        // 2. Create the window
        ImGui::Begin("Entity Properties");

        // 3. Create the Dropdown (Combo)
        // Parameters: Label, Pointer to selection index, Array of strings, Items count
        if (ImGui::Combo("Entity Type", &gameState->editorState.editorSelectionType, names, IM_ARRAYSIZE(names)))
        {

        }

        char* brightNames[] = {
            "None", "Dark", "Bright",
        };
        char* terrainNames[] = {
            "Grass", "Cave",
        };

        if (ImGui::Combo("Room Brightness", (int *)(&gameState->editorState.editorRoomData.lightType), brightNames, IM_ARRAYSIZE(brightNames)))
        {
            setBrightnessValueForRoom(gameState, gameState->editorState.editorRoomData);
        }

        if (ImGui::Combo("Terrain Type", (int *)(&gameState->editorState.editorRoomData.terrainType), terrainNames, IM_ARRAYSIZE(terrainNames)))
        {
            Room *mostRecentRoom = getMostRecentlyAddedRoom(&gameState->roomManager);
            setTerrainTypeForRoom(mostRecentRoom, gameState->editorState.editorRoomData.terrainType);
        }

        if (ImGui::Combo("Room Category", (int *)(&gameState->editorState.editorRoomData.roomType), global_roomTypeNames, IM_ARRAYSIZE(global_roomTypeNames)))
        {
        }

        {
            bool d = gameState->gameplayFlags & GAME_PLAY_CAMERA_AUTO_SCROLL;
            if (ImGui::Checkbox("Auto Scroll Camera", &d)) {
                if(gameState->gameplayFlags & GAME_PLAY_CAMERA_AUTO_SCROLL) {
                    gameState->gameplayFlags &= ~(GAME_PLAY_CAMERA_AUTO_SCROLL);
                } else {
                    gameState->gameplayFlags |= (GAME_PLAY_CAMERA_AUTO_SCROLL);
                }
            }
        }

        //NOTE: Only show if the auto scroll option is off
          if(!(gameState->gameplayFlags & GAME_PLAY_CAMERA_AUTO_SCROLL)){
            bool d = gameState->gameplayFlags & GAME_PLAY_CAMERA_FOLLOW_PLAYER;
            if (ImGui::Checkbox("Follow Player", &d)) {
                if(gameState->gameplayFlags & GAME_PLAY_CAMERA_FOLLOW_PLAYER) {
                    gameState->gameplayFlags &= ~(GAME_PLAY_CAMERA_FOLLOW_PLAYER);
                } else {
                    gameState->gameplayFlags |= (GAME_PLAY_CAMERA_FOLLOW_PLAYER);
                }
            }
        }

        {
            bool d = gameState->gameplayFlags & GAME_PLAY_AUTO_CREATE_ROOMS;
            if (ImGui::Checkbox("Auto Create Room", &d)) {
                if(gameState->gameplayFlags & GAME_PLAY_AUTO_CREATE_ROOMS) {
                    gameState->gameplayFlags &= ~(GAME_PLAY_AUTO_CREATE_ROOMS);
                } else {
                    gameState->gameplayFlags |= (GAME_PLAY_AUTO_CREATE_ROOMS);
                }
            }
        }

        {
            bool d = gameState->editorState.flags & EDITOR_STATE_FLAG_ROOM_LIGHTING;
            if (ImGui::Checkbox("Room Lighting", &d)) {
                if(gameState->editorState.flags & EDITOR_STATE_FLAG_ROOM_LIGHTING) {
                    gameState->editorState.flags &= ~(EDITOR_STATE_FLAG_ROOM_LIGHTING);
                } else {
                    gameState->editorState.flags |= (EDITOR_STATE_FLAG_ROOM_LIGHTING);

                    Room *mostRecentRoom = getMostRecentlyAddedRoom(&gameState->roomManager);
                    if(mostRecentRoom) {
                        setBrightnessValueForRoom (gameState, mostRecentRoom->attributes);
                    }
                }
            }
        }

        bool d = gameState->gameplayFlags & GAME_PLAY_GRUNTS_ATTACK;
        if (ImGui::Checkbox("Grunt Attack", &d)) {
            if(gameState->gameplayFlags & GAME_PLAY_GRUNTS_ATTACK) {
                gameState->gameplayFlags &= ~(GAME_PLAY_GRUNTS_ATTACK);
            } else {
                gameState->gameplayFlags |= (GAME_PLAY_GRUNTS_ATTACK);
            }
        }

        editorModeButton("Create", EDITOR_STATE_CREATE, &gameState->editorState.editorStateMode);
        ImGui::SameLine();

        editorModeButton("Delete", EDITOR_STATE_DELETE, &gameState->editorState.editorStateMode);
        ImGui::SameLine();

        editorModeButton("Play", EDITOR_STATE_PLAY, &gameState->editorState.editorStateMode);

        if (ImGui::Button("Reset Game"))
        {
            setGameMode(gameState, GAME_MODE_PLAY_MODE);

            easyPlatform_clearMemory(&gameState->roomLevels, sizeof(RoomLevels));
            loadAllLevelFiles(gameState);
            clearWorld(gameState, &gameState->roomManager, &gameState->entities, false);
            startGame(gameState);
            gameState->camera.T.pos.x = 0.5f*ROOM_HEIGHT;
            gameState->camera.T.pos.y = 0.5f*ROOM_HEIGHT;
            gameState->gameplayFlags |= (GAME_PLAY_CAMERA_AUTO_SCROLL | GAME_PLAY_AUTO_CREATE_ROOMS | GAME_PLAY_GRUNTS_ATTACK);
            gameState->editorState.gameEditorIsOpen = false;
        }


              // 1. Define table flags: Enable borders, alternating row colors, and vertical scrolling
        ImGuiTableFlags tableFlags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY;

        // 2. Begin table. Outer size height of 200 replaces your previous BeginChild height
        if (ImGui::BeginTable("LevelNamesTable", 2, tableFlags, ImVec2(0, 200)))
        {
            // Setup the two requested columns
            ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("Room Type", ImGuiTableColumnFlags_WidthFixed, 120.0f); // Adjust width as needed
            ImGui::TableHeadersRow();

            for (int i = 0; i < gameState->editorState.allLevelMetadata.count; ++i)
            {
                ImGui::TableNextRow();

                // Track if this item is the currently selected one
                bool isSelected = (gameState->editorState.selectedLevelFileNameIndex == i);
                char* roomType = global_roomTypeNames[(int)gameState->editorState.allLevelMetadata[i].roomType];

                // --- Column 1: Name (Clickable) ---
                ImGui::TableSetColumnIndex(0);

                // Ensure selection highlight covers both columns and won't conflict with duplicate names
                ImGuiSelectableFlags selectableFlags = ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap | ImGuiSelectableFlags_AllowDoubleClick;

                ImGui::PushID(i);
                if (ImGui::Selectable(gameState->editorState.allLevelMetadata[i].name, isSelected, selectableFlags))
                {
                        if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                            gameState->editorState.selectedLevelFileNameIndex = i;
                            char *fileName = gameState->editorState.allLevelMetadata[gameState->editorState.selectedLevelFileNameIndex].name;

                            easyPlatform_copyMemory(gameState->editorState.levelNameToSave, fileName, MathMin(easyString_getSizeInBytes_utf8(fileName), arrayCount(gameState->editorState.levelNameToSave)));

                            char *levelPath = easy_createString_printf(&globalPerFrameArena, "%s../levels/%s", gameState->exePath, fileName);
                            loadSaveLevelAndCreateRoom(gameState, &gameState->entities, &gameState->roomManager, levelPath);
                            addIMGUIToast("Level Loaded", 2);
                        } else {
                            gameState->editorState.selectedLevelFileNameIndex = i;
                        }
                }
                ImGui::PopID();

                // Optional: Keyboard/Gamepad navigation focus tracking
                if (isSelected)
                {
                    ImGui::SetItemDefaultFocus();
                }

                // --- Column 2: Room Type ---
                ImGui::TableSetColumnIndex(1);
                ImGui::TextUnformatted(roomType);
            }

            ImGui::EndTable();
        }

        if (ImGui::InputText("New Level Name", gameState->editorState.levelNameToSave, IM_ARRAYSIZE(gameState->editorState.levelNameToSave))) {
        }

        if (ImGui::Button("New Level")) {
            clearWorld(gameState, &gameState->roomManager, &gameState->entities);
            addIMGUIToast("Created Empty World", 2);
        }
        ImGui::SameLine();
        if (ImGui::Button("Save Level")) {
            if(easyString_getStringLength_utf8(gameState->editorState.levelNameToSave) == 0) {
                addIMGUIToast("Enter a level name", 2);
            } else {
                char *levelPath = easy_createString_printf(&globalPerFrameArena, "%s../levels/%s", gameState->exePath, gameState->editorState.levelNameToSave);
                if(platformDoesFileExist(levelPath)) {
                    ImGui::OpenPopup("Save Confirmation");
                } else {

                    LevelMetaData levelMetaData = {};
                    levelMetaData.name = easy_createString_printf(&globalLongTermArena, "%s", gameState->editorState.levelNameToSave);
                    levelMetaData.roomType = gameState->editorState.editorRoomData.roomType;
                    gameState->editorState.allLevelMetadata.push(levelMetaData);

                    saveLevel_version1_json(gameState, &gameState->entities, levelPath);
                    addIMGUIToast("Level Saved", 2);
                }
            }
        }

         if (gameState->editorState.selectedLevelFileNameIndex >= 0 && ImGui::Button("Load Level")) {
            char *fileName = gameState->editorState.allLevelMetadata[gameState->editorState.selectedLevelFileNameIndex].name;

            easyPlatform_copyMemory(gameState->editorState.levelNameToSave, fileName, MathMin(easyString_getSizeInBytes_utf8(fileName), arrayCount(gameState->editorState.levelNameToSave)));

            char *levelPath = easy_createString_printf(&globalPerFrameArena, "%s../levels/%s", gameState->exePath, fileName);
            loadSaveLevelAndCreateRoom(gameState, &gameState->entities, &gameState->roomManager, levelPath);
            addIMGUIToast("Level Loaded", 2);
        }
        ImGui::SameLine();
         if (gameState->editorState.selectedLevelFileNameIndex >= 0 && ImGui::Button("Delete Level")) {
            char *fileName = gameState->editorState.allLevelMetadata[gameState->editorState.selectedLevelFileNameIndex].name;
            char *levelPath = easy_createString_printf(0, "%s../levels/%s", gameState->exePath, fileName);
            gameState->editorState.levelToDelete = levelPath;
            ImGui::OpenPopup("Delete Confirmation");
         }


        ImGui::NewLine();
        if (ImGui::Button("New Overworld")) {
            clearWorld(gameState, &gameState->roomManager, &gameState->entities, false);
            gameState->gameplayFlags |= (GAME_PLAY_OVERWORLD_MODE);

            for(int y = 0; y < 50; y++) {
                for(int x = 0; x < 50; x++) {
                    int2 p = {.x = x, .y = y};
                    float2 worldP = {.x = (float)p.x * ROOM_WIDTH, .y =  (float)p.y * ROOM_HEIGHT};
                    Room *room = pushStruct(&globalLongTermArena, Room);
                    RoomLevelData roomData = getEmptyRoom();
                    Room::init(&gameState->roomManager, room, &gameState->entities,  &gameState->entityAnimations, &gameState->animationState, roomData.roomStr, worldP, gameState->roomManager.roomCount, roomData.attributes, &gameState->imageFiles);
                    gameState->overworldRooms.insert(p, room);
                }
            }
            addStartingPlayers(gameState);
        }
        ImGui::SameLine();
        if (ImGui::Button("Save Overworld")) {
            char *levelPath = easy_createString_printf(&globalPerFrameArena, "%s../overworld/overworld", gameState->exePath);
            saveOverworld(gameState, &gameState->entities, levelPath);
        }
        ImGui::SameLine();
        if (ImGui::Button("Open Overworld")) {
            clearWorld(gameState, &gameState->roomManager, &gameState->entities, false);
            gameState->gameplayFlags |= (GAME_PLAY_OVERWORLD_MODE);
            // saveOverworld(GameState *gameState, Entities *entities, char *fileName);
        }

        {
        ImVec2 center = ImGui::GetMainViewport()->GetCenter();
        ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

        imgui_deleteConfirmation(gameState);

        imgui_saveConfirmation(gameState);

        renderIMGUIToasts(gameState->dt);

        }
        ImGui::End();
    }
}