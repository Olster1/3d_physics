
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#define STB_IMAGE_IMPLEMENTATION
#include "../libs/stb_image.h"


#include <stdbool.h>
#include "../platform.h"
#include "../easy_files.h"

static SDL_Window* window = NULL;
static int global_default_window_size_x = 1920;
static int global_default_window_size_y = 1080;

void platform_setWindowSize(int w, int h) {
  SDL_SetWindowSize(window, w, h);
}
void platform_setWindowPos(int w, int h) {
  SDL_SetWindowPosition(window, w, h);
}

char *platform_getClipBoardText() {
  char *result = SDL_GetClipboardText();

  return result;
}

float2 platform_getScreenSize() {
  int w, h;
  SDL_GetWindowSize(window, &w, &h);
  return make_float2(w, h);
}

void platform_freeClipBoardText(char *txt) {
  SDL_free(txt);
}

char *platform_getExeBasePath() {
    return (char *)SDL_GetBasePath();
}

void platform_startTextEditing() {
  SDL_StartTextInput(window);
}

void platform_stopTextEditing() {
  SDL_StopTextInput(window);
}

#if USE_IMGUI
#include "../my_imgui.cpp"
#endif

#include "../backend_renderer/opengl_backend_renderer.cpp"
#include "../main.cpp"

void updateMouseButton(u32 mouseState, GameState *gameState, MouseButtonType index, u32 sdlButtonType) {
  if(mouseState & SDL_BUTTON_MASK(sdlButtonType)) {
    if(gameState->mouseBtn[index] == MY_KEY_STATE_NONE) {
      gameState->mouseBtn[index] = MY_KEY_STATE_PRESSED;
    } else if(gameState->mouseBtn[index] == MY_KEY_STATE_PRESSED) {
      gameState->mouseBtn[index] = MY_KEY_STATE_DOWN;
    }
  } else {
    if(gameState->mouseBtn[index] == MY_KEY_STATE_DOWN || gameState->mouseBtn[index] == MY_KEY_STATE_PRESSED) {
      gameState->mouseBtn[index] = MY_KEY_STATE_RELEASED;
    } else {
      gameState->mouseBtn[index] = MY_KEY_STATE_NONE;
    }
  }
}

void updateKeyState(GameState *gameState, KeyTypes type, bool value) {
  MyKeyState result = MY_KEY_STATE_NONE;
  MyKeyState state = gameState->keys.keys[type];

  if(value) {
    if(state == MY_KEY_STATE_NONE) {
      gameState->keys.keys[type] = MY_KEY_STATE_PRESSED;
    } else if(state == MY_KEY_STATE_PRESSED) {
      gameState->keys.keys[type] = MY_KEY_STATE_DOWN;
    }
  } else if(gameState->keys.keys[type] == MY_KEY_STATE_DOWN || gameState->keys.keys[type] == MY_KEY_STATE_PRESSED) {
    gameState->keys.keys[type] = MY_KEY_STATE_RELEASED;
  }
}

void updateGamePadButtonState(GameState *gameState, GamePad *gamepad, GamePadButtons type, bool value) {
  MyKeyState result = MY_KEY_STATE_NONE;
  MyKeyState state = gamepad->btns[type];

  if(value) {
    if(state == MY_KEY_STATE_NONE) {
      gamepad->btns[type] = MY_KEY_STATE_PRESSED;
    } else if(state == MY_KEY_STATE_PRESSED) {
      gamepad->btns[type] = MY_KEY_STATE_DOWN;
    }
  } else if(gamepad->btns[type] == MY_KEY_STATE_DOWN || gamepad->btns[type] == MY_KEY_STATE_PRESSED) {
    gamepad->btns[type] = MY_KEY_STATE_RELEASED;
  }
}

void getMouseData(GameState *gameState) {
  int w;
  int h;
  SDL_GetWindowSize(window, &w, &h);

  gameState->aspectRatioWindow_y_over_x = (float)h / (float)w;

  float x;
  float y;
  Uint32 mouseState = SDL_GetMouseState(&x, &y);
  gameState->mouseP_screenSpace.x = (float)x;
  gameState->mouseP_screenSpace.y = (float)(-y); //NOTE: Bottom corner is origin

  gameState->mouseP_01.x = gameState->mouseP_screenSpace.x / w;
  gameState->mouseP_01.y = (gameState->mouseP_screenSpace.y / h) + 1.0f;

  updateMouseButton(mouseState, gameState, MOUSE_BUTTON_LEFT_CLICK, SDL_BUTTON_LEFT);
  updateMouseButton(mouseState, gameState, MOUSE_BUTTON_MIDDLE_CLICK, SDL_BUTTON_MIDDLE);
  updateMouseButton(mouseState, gameState, MOUSE_BUTTON_RIGHT_CLICK, SDL_BUTTON_RIGHT);
}

static Uint32 lastTicks = 0;

struct UpdateLoopData {
  GameState *gameState;
  BackendRenderer *backendRenderer;
  int w;
  int h;
};

static void updateFrame(void* arg) {
  UpdateLoopData *data = (UpdateLoopData *)arg;
  BackendRenderer *backendRenderer = data->backendRenderer;
  GameState *gameState = data->gameState;
  Uint32 now = SDL_GetTicks();
  gameState->dt = (float)(now - lastTicks) / 1000.0f;
  lastTicks = now;
  getMouseData(gameState);

  backendRenderer->shaderParameters.totalTime += gameState->dt;
  updateGame(gameState, backendRenderer);
  processRenderGroup(&gameState->renderer, backendRenderer);
#if USE_IMGUI
  imguiEndFrame();
#endif
  backend_render_swapFrame(window);
}

float platform_updateControllerStick(SDL_Gamepad *gamepad, SDL_GamepadAxis axis) {
    int16_t raw = SDL_GetGamepadAxis(gamepad, axis);
    float x = raw / 32767.0f;
    float deadzone = 0.15f;

    if (get_abs_value(x) < deadzone) {
        x = 0.0f;
    } else {
        // Optional: Rescale the value so it starts at 0.0 outside the deadzone
        // This prevents a "jump" from 0.0 to 0.15
        x = (x - deadzone) / (1.0f - deadzone);
    }

    return x;
}

void platform_updateGamePads(GameState *gameState) {
  for(int i = 0; i < gameState->gamepadCount; i++) {
      GamePad *gamepad = &gameState->gamepads[i];

      if(!gamepad->isKeyboard) {
        for(int j = 0; j < arrayCount(gamepad->btns); ++j) {
          if(gamepad->btns[j] == MY_KEY_STATE_RELEASED) {
            gamepad->btns[j] = MY_KEY_STATE_NONE;
          }
        }
        updateGamePadButtonState(gameState, gamepad, CONTROLLER_BTN_SOUTH, SDL_GetGamepadButton(gamepad->gamepad, SDL_GAMEPAD_BUTTON_SOUTH));
        updateGamePadButtonState(gameState, gamepad, CONTROLLER_BTN_NORTH, SDL_GetGamepadButton(gamepad->gamepad, SDL_GAMEPAD_BUTTON_NORTH));
        updateGamePadButtonState(gameState, gamepad, CONTROLLER_BTN_EAST, SDL_GetGamepadButton(gamepad->gamepad, SDL_GAMEPAD_BUTTON_EAST));
        updateGamePadButtonState(gameState, gamepad, CONTROLLER_BTN_WEST, SDL_GetGamepadButton(gamepad->gamepad, SDL_GAMEPAD_BUTTON_WEST));

        gamepad->sticks[0].x = platform_updateControllerStick(gamepad->gamepad, SDL_GAMEPAD_AXIS_LEFTX);
        gamepad->sticks[0].y = -platform_updateControllerStick(gamepad->gamepad, SDL_GAMEPAD_AXIS_LEFTY);

        gamepad->sticks[1].x = platform_updateControllerStick(gamepad->gamepad, SDL_GAMEPAD_AXIS_RIGHTX);
        gamepad->sticks[1].y = -platform_updateControllerStick(gamepad->gamepad, SDL_GAMEPAD_AXIS_RIGHTY);
      }
  }
}

void updateGamePadFromKeyState(GameState *gameState, GamePad *gamepad) {
      if(gameState->gamepadCount == 0) {
        //NOTE: Make sure there is a 'controller' active for the player
        easyPlatform_clearMemory(&gameState->gamepads[0], sizeof(GamePad));
        gameState->gamepads[0].isKeyboard = true;
        gameState->gamepadCount++;
      }

      if(gameState->gamepads[0].isKeyboard) {

        for(int j = 0; j < arrayCount(gamepad->btns); ++j) {
          if(gamepad->btns[j] == MY_KEY_STATE_RELEASED) {
            gamepad->btns[j] = MY_KEY_STATE_NONE;
          }
        }

        float x, y;
        Uint32 mouseState = SDL_GetMouseState(&x, &y);
        bool leftMouseDown = mouseState & SDL_BUTTON_MASK(SDL_BUTTON_LEFT);
        updateGamePadButtonState(gameState, gamepad, CONTROLLER_BTN_SOUTH, leftMouseDown);

        gamepad->sticks[0] = { .x = 0, .y = 0 };
        gamepad->sticks[1] = { .x = 0, .y = 0 };

        if(isKeyPressedOrDown(gameState->keys.keys[KEY_DOWN])) {
          gamepad->sticks[0].y = -1;
        }
        if(isKeyPressedOrDown(gameState->keys.keys[KEY_UP])) {
          gamepad->sticks[0].y = 1;
        }
        if(isKeyPressedOrDown(gameState->keys.keys[KEY_LEFT])) {
          gamepad->sticks[0].x = -1;
        }
        if(isKeyPressedOrDown(gameState->keys.keys[KEY_RIGHT])) {
          gamepad->sticks[0].x = 1;
        }
      }
}

int main(int argc, char** argv) {
  if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD)) {
    SDL_Log("SDL_Init failed: %s", SDL_GetError());
    return 1;
  }


  int flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;

  if(OPENGL_BUILD) {
    flags |= SDL_WINDOW_OPENGL;
  }

  int w = 1920;
  int h = 1080;

  window = SDL_CreateWindow(DEFINED_FILE_NAME,
    w, h, flags);
  if (!window) {
    SDL_Log("CreateWindow failed: %s", SDL_GetError());
    return 1;
  }

  initMemoryArenas();
  BackendRenderer backendRenderer = {};
  backend_render_init(window, &backendRenderer, w, h);

  backend_render_getOutputSize(&w, &h);
  platform_setWindowSize(w, h);

  global_default_window_size_x = w;
  global_default_window_size_y = h;

  //NOTE: Seed random sequence
  srand((u32)time(NULL));

  GameState *gameState = allocateGameState(&backendRenderer);
  gameState->aspectRatioWindow_y_over_x = (float)h / (float)w;

  SDL_SetWindowRelativeMouseMode(window, true);

  lastTicks = SDL_GetTicks();

  bool running = true;
  while (running && !gameState->quit) {
    refreshPerFrameArena();

    SDL_Event e;
    gameState->relMouseP = {};
    gameState->scrollWheelDelta.x = 0;
    gameState->scrollWheelDelta.y = 0;
    gameState->keys.textInput_utf8 = 0;
    gameState->keys.keys[KEY_BACKSPACE] = MY_KEY_STATE_NONE;
    gameState->keys.keys[KEY_CURSOR_RIGHT] = MY_KEY_STATE_NONE;
    gameState->keys.keys[KEY_CURSOR_LEFT] = MY_KEY_STATE_NONE;

    while (SDL_PollEvent(&e)) {
      if (e.type == SDL_EVENT_QUIT) running = false;
      if (e.type == SDL_EVENT_MOUSE_WHEEL) {
        gameState->scrollWheelDelta.y = e.wheel.y;
        gameState->scrollWheelDelta.x = e.wheel.x;
      }
      else if (e.type == SDL_EVENT_KEY_DOWN) {
          //NOTE: We do these keys because we want the OS lag to control them instead of instant state queries
          if(e.key.key == SDLK_BACKSPACE) {
              gameState->keys.keys[KEY_BACKSPACE] = MY_KEY_STATE_DOWN;
          }
          if(e.key.key == SDLK_RIGHT) {
              gameState->keys.keys[KEY_CURSOR_RIGHT] = MY_KEY_STATE_DOWN;
          }
          if(e.key.key == SDLK_LEFT) {
              gameState->keys.keys[KEY_CURSOR_LEFT] = MY_KEY_STATE_DOWN;
          }
        if(e.key.key == SDLK_V && (e.key.mod & SDL_KMOD_GUI)) {
          // char *text = platform_getClipBoardText();
          // stringBuffer_insertString(&gameState->stringBuffer, text);
          // if(text) {
          //     platform_freeClipBoardText(text);
          // }
        }
        if(e.key.key == SDLK_P && (e.key.mod & SDL_KMOD_GUI)) {
        }
        if(e.key.key == SDLK_ESCAPE) {
        }
        if (e.key.key == SDLK_LEFT) {
          // if(gameState->mode == INTERACTION_MODE_DEFAULT) {
          //   stringBuffer_cursorLeft(&gameState->stringBuffer, 1);
          // }
        }
        if (e.key.key == SDLK_RIGHT) {
          // if(gameState->mode == INTERACTION_MODE_DEFAULT) {
          //   stringBuffer_cursorRight(&gameState->stringBuffer, 1);
          // }
        }
        if (e.key.key == SDLK_DOWN) {

        }
        if (e.key.key == SDLK_UP) {

        }
        if (e.key.key == SDLK_BACKSPACE) {
          // if(gameState->mode == INTERACTION_MODE_DEFAULT) {
          //   stringBuffer_removeCharacter(&gameState->stringBuffer);
          // }
        }
      }

      if (e.type == SDL_EVENT_WINDOW_RESIZED) {
        w = e.window.data1;
        h = e.window.data2;
        gameState->aspectRatioWindow_y_over_x = (float)h / (float)w;
        gameState->settingsToSave.windowX = w;
        gameState->settingsToSave.windowY = h;

        saveSettingsFile(&gameState->settingsToSave);

        SDL_GetWindowSizeInPixels(window, &w, &h);


        backendRenderer_setViewport(0, 0, w, h);
        //NOTE: Delete and recreate the frame buffers
        backendRenderer_recalculateFrameBuffers(&backendRenderer, w, h);
      }

      if (e.type == SDL_EVENT_MOUSE_MOTION) { // or SDL_MOUSEMOTION in SDL2
          gameState->relMouseP.x = e.motion.xrel;
          gameState->relMouseP.y = -e.motion.yrel;
      }

      if (e.type == SDL_EVENT_WINDOW_MOVED) {
        int x = e.window.data1;
        int y = e.window.data2;
        gameState->settingsToSave.windowPosX = x;
        gameState->settingsToSave.windowPosY = y;

        saveSettingsFile(&gameState->settingsToSave);
      }

      if (e.type == SDL_EVENT_TEXT_INPUT) {
        gameState->keys.textInput_utf8 = (char *)e.text.text;
      }

      if (e.type == SDL_EVENT_GAMEPAD_ADDED) {
            if (gameState->gamepadCount < arrayCount(gameState->gamepads)) {
                int index = 0;
                if(gameState->gamepadCount == 1 && gameState->gamepads[0].isKeyboard) {
                  //NOTE: User hasn't actually added a controller yet, and is just using the keyboard
                } else {
                  index = gameState->gamepadCount++;
                }
                easyPlatform_clearMemory(&gameState->gamepads[index], sizeof(GamePad));
                gameState->gamepads[index].gamepad = SDL_OpenGamepad(e.gdevice.which);
            }
        }

        if (e.type == SDL_EVENT_GAMEPAD_REMOVED) {
          for(int i = 0; i < gameState->gamepadCount; i++) {
              SDL_Gamepad *gamepad = gameState->gamepads[i].gamepad;
              if (gamepad && e.gdevice.which == SDL_GetGamepadID(gamepad)) {
                  SDL_CloseGamepad(gamepad);
                  //NOTE: Move all the controllers down
                  gameState->gamepadCount--;
                  for(int j = i; j < gameState->gamepadCount; j++) {
                    gameState->gamepads[j] = gameState->gamepads[j + 1];
                  }
                  break;
                }
            }
        }
#if USE_IMGUI
        ImGui_ImplSDL3_ProcessEvent(&e);
#endif
    }

     for(int i = 0; i < arrayCount(gameState->keys.keys); ++i) {
      if(gameState->keys.keys[i] == MY_KEY_STATE_RELEASED) {
        gameState->keys.keys[i] = MY_KEY_STATE_NONE;
      }
    }

#if USE_IMGUI
    imguiUpdateFrame(gameState);
#endif

    const bool* currentKeyStates = SDL_GetKeyboardState(0);

    updateKeyState(gameState, KEY_UP, currentKeyStates[SDL_SCANCODE_UP] == 1 || currentKeyStates[SDL_SCANCODE_W] == 1);
    updateKeyState(gameState, KEY_DOWN, currentKeyStates[SDL_SCANCODE_DOWN] == 1 || currentKeyStates[SDL_SCANCODE_S] == 1);
    updateKeyState(gameState, KEY_LEFT, currentKeyStates[SDL_SCANCODE_LEFT] == 1 || currentKeyStates[SDL_SCANCODE_A] == 1);
    updateKeyState(gameState, KEY_RIGHT, currentKeyStates[SDL_SCANCODE_RIGHT] == 1 || currentKeyStates[SDL_SCANCODE_D] == 1);
    updateKeyState(gameState, KEY_SPACE, currentKeyStates[SDL_GetScancodeFromKey(SDLK_SPACE, 0)] == 1);
    updateKeyState(gameState, KEY_1, currentKeyStates[SDL_GetScancodeFromKey(SDLK_1, 0)] == 1);
    updateKeyState(gameState, KEY_2, currentKeyStates[SDL_GetScancodeFromKey(SDLK_2, 0)] == 1);
    updateKeyState(gameState, KEY_3, currentKeyStates[SDL_GetScancodeFromKey(SDLK_3, 0)] == 1);
    updateKeyState(gameState, KEY_4, currentKeyStates[SDL_GetScancodeFromKey(SDLK_4, 0)] == 1);
    updateKeyState(gameState, KEY_ESCAPE, currentKeyStates[SDL_GetScancodeFromKey(SDLK_ESCAPE, 0)] == 1);
    updateKeyState(gameState, KEY_ENTER, currentKeyStates[SDL_GetScancodeFromKey(SDLK_RETURN, 0)] == 1);
     #if defined(__APPLE__)
    //NOTE: Command for mac
        updateKeyState(gameState, KEY_COMMAND, currentKeyStates[SDL_GetScancodeFromKey(SDLK_LGUI, 0)] == 1);
    #else
        updateKeyState(gameState, KEY_COMMAND, currentKeyStates[SDL_GetScancodeFromKey(SDLK_LCTRL, 0)] == 1);
    #endif

    platform_updateGamePads(gameState);
    updateGamePadFromKeyState(gameState, &gameState->gamepads[0]);

    UpdateLoopData data = {};
    data.gameState = gameState;
    data.w = w;
    data.h = h;
    data.backendRenderer = &backendRenderer;
    updateFrame(&data);
    gameState->enterPressed = false;
  }
  #if USE_IMGUI
  ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplSDL3_Shutdown();
  ImGui::DestroyContext();
  #endif

  SDL_Quit();

  return 0;
}
