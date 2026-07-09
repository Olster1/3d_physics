enum KeyTypes {
  KEY_UP,
  KEY_DOWN,
  KEY_E,
  KEY_O,
  KEY_Q,
  KEY_X,
  KEY_Z,
  KEY_N,
  KEY_S,
  KEY_C,
  KEY_V,
  KEY_A,
  KEY_F,
  KEY_R,
  KEY_B,
  KEY_D,
  KEY_G,
  KEY_H,
  KEY_I,
  KEY_J,
  KEY_K,
  KEY_L,
  KEY_M,
  KEY_P,
  KEY_T,
  KEY_U,
  KEY_W,
  KEY_Y,
  KEY_LEFT,
  KEY_RIGHT,
  KEY_SPACE,
  KEY_SHIFT,
  KEY_ESCAPE,
  KEY_DELETE,
  KEY_ENTER,
  KEY_BACKSPACE,
  KEY_CURSOR_RIGHT,
  KEY_CURSOR_LEFT,
  KEY_1,
  KEY_2,
  KEY_3,
  KEY_4,
  KEY_5,
  KEY_6,
  KEY_7,
  KEY_8,
  KEY_9,
  KEY_0,
  KEY_COMMAND,

  ///////////
  KEY_COUNTS
};

enum MouseButtonType {
  MOUSE_BUTTON_LEFT_CLICK,
  MOUSE_BUTTON_RIGHT_CLICK,
  MOUSE_BUTTON_MIDDLE_CLICK,

  MOUSE_BUTTON_TYPE_COUNT,
};

enum MyKeyState {
  MY_KEY_STATE_NONE,
  MY_KEY_STATE_PRESSED,
  MY_KEY_STATE_DOWN,
  MY_KEY_STATE_RELEASED,
};

struct KeyStates {
  MyKeyState keys[KEY_COUNTS];
  char *textInput_utf8;
};

enum GamePadButtons {
  CONTROLLER_BTN_SOUTH,
  CONTROLLER_BTN_NORTH,
  CONTROLLER_BTN_EAST,
  CONTROLLER_BTN_WEST,

  CONTROLLER_BTN_SHOULDER_LEFT,
  CONTROLLER_BTN_SHOULDER_RIGHT,

  CONTROLLER_BTN_COUNT
};

struct GamePad {
  //NOTE: The first position in the array can be a keyboard state acting as a controller if no controller is set.
  //      That way we don't have to have two different sets of logic for whether the user using keyboard or controller.
  bool isKeyboard;

  SDL_Gamepad* gamepad;
  float2 sticks[2];
  MyKeyState btns[CONTROLLER_BTN_COUNT];
};

inline bool isKeyPressedOrDown(MyKeyState keyState) {
    return (keyState == MY_KEY_STATE_DOWN || keyState == MY_KEY_STATE_PRESSED);
}

inline bool wasKeyPressed(MyKeyState keyState) {
    return (keyState == MY_KEY_STATE_PRESSED);
}
