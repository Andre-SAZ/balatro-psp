cmake_minimum_required(VERSION 3.16)
project(balatro_psp LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Ensure PSP toolchain/macros are loaded if invoked without psp-cmake
if(NOT DEFINED PLATFORM_PSP)
    if(DEFINED ENV{PSPDEV} AND EXISTS "$ENV{PSPDEV}/psp/share/pspdev.cmake")
        include("$ENV{PSPDEV}/psp/share/pspdev.cmake")
    elseif(DEFINED ENV{PSPDEV} AND EXISTS "$ENV{PSPDEV}/psp/share/pspsdk.cmake")
        include("$ENV{PSPDEV}/psp/share/pspsdk.cmake")
    endif()
endif()

add_executable(${PROJECT_NAME}
    src/main.cpp
    src/core/joker.cpp
    src/core/consumable.cpp
    src/core/poker_hand.cpp
    src/core/blind.cpp
    src/core/game_state.cpp
    src/core/localization.cpp
    src/core/save_manager.cpp
    src/platform/native_save.cpp
    src/ui/assets.cpp
    src/ui/audio.cpp
    src/ui/animator.cpp
    src/ui/renderer.cpp
)

target_compile_options(${PROJECT_NAME} PRIVATE
    -O2
    -Wall
    -Wextra
)

target_link_options(${PROJECT_NAME} PRIVATE
    "-Wl,-T,${CMAKE_SOURCE_DIR}/tools/psp_balatro.ld"
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    SDL2_image
    SDL2_ttf
    SDL2_mixer
    SDL2main
    SDL2
    vorbisfile
    vorbis
    ogg
    modplug
    harfbuzz
    freetype
    png16
    jpeg
    bz2
    z
    GL
    pspvram
    pspvfpu
    pspgu
    pspge
    pspgum
    pspdisplay
    pspaudio
    pspaudiocodec
    psphprm
    pspctrl
    psppower
    psputility
    pthread
    m
)

set(PBP_EXTRA_ARGS)
if(EXISTS "${CMAKE_SOURCE_DIR}/assets/xmb/ICON0.PNG")
    list(APPEND PBP_EXTRA_ARGS ICON_PATH "${CMAKE_SOURCE_DIR}/assets/xmb/ICON0.PNG")
endif()
if(EXISTS "${CMAKE_SOURCE_DIR}/assets/xmb/PIC1.PNG")
    list(APPEND PBP_EXTRA_ARGS BACKGROUND_PATH "${CMAKE_SOURCE_DIR}/assets/xmb/PIC1.PNG")
endif()

create_pbp_file(
    TARGET ${PROJECT_NAME}
    TITLE "Balatro PSP"
    VERSION "01.20"
    ${PBP_EXTRA_ARGS}
)

# Copy resized PSP assets next to EBOOT.PBP
add_custom_command(
    TARGET ${PROJECT_NAME}
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/assets"
    COMMENT "Copying PSP assets to build directory"
)
