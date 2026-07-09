clear
clear
CXX=clang++

#output files as imbeded header files
#xxd -i my_file.bin > my_file.h


RELEASE="-DNDEBUG -O2"
DEBUG="-g"
WARNINGS="-Wno-deprecated-declarations -Wno-writable-strings -Wno-c++11-compat-deprecated-writable-strings -Wno-tautological-compare"

SDL_FRAMEWORK_SLICE="/Library/Frameworks/SDL3.xcframework/macos-arm64_x86_64"

ARM="-arch arm64"
x86="-arch x86_64"
ADDRESS_SANTIZER="-fsanitize=address -fsanitize=undefined -fno-omit-frame-pointer"

# codesign --force --deep --sign - JungleRunner.app

# clang++ -std=c++17 -dynamiclib \
#     -install_name @rpath/libimgui.dylib \
#     -arch x86_64 -arch arm64 \
#     -I ~/dev/imgui \
#     ~/dev/imgui/imgui.cpp \
#     ~/dev/imgui/imgui_draw.cpp \
#     ~/dev/imgui/imgui_tables.cpp \
#     ~/dev/imgui/imgui_widgets.cpp \
#     ~/dev/imgui/imgui_demo.cpp \
#     ~/dev/imgui/backends/imgui_impl_opengl3.cpp \
#     ~/dev/imgui/backends/imgui_impl_sdl3.cpp \
#     -iframework "$SDL_FRAMEWORK_SLICE" \
#     -F "$SDL_FRAMEWORK_SLICE" \
#     -F/Library/Frameworks \
#     -framework OpenGL \
#     -framework SDL3 \
#     -rpath /Library/Frameworks \
#     -o ./bin/libimgui.dylib

# Ensure output directory exists
# mkdir -p ./bin

$CXX ./platform_backends/sdl_platform_layer.cpp \
  -std=c++11 \
  $DEBUG \
  $ARM \
  $WARNINGS \
  -I ../imgui \
  -I ../imgui/backends \
  -I ./libs/GLAD/include \
  -iframework "$SDL_FRAMEWORK_SLICE" \
  -F "$SDL_FRAMEWORK_SLICE" \
  -L ./bin \
  -limgui \
  -framework SDL3 \
  -framework OpenGL \
  -Wl,-rpath,@executable_path/../Frameworks \
  -Wl,-rpath,@loader_path/../bin \
  -Wl,-rpath,"$SDL_FRAMEWORK_SLICE" \
  -o ./bin/JungleRunner
