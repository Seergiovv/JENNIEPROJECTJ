cmake_minimum_required(VERSION 3.20)

project(PROYECTJ)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ==============================================================================
# 1. OPTIMIZACIONES PARA EVITAR "FILE TOO BIG" EN MINGW
# ==============================================================================
# Desactivar instrucciones AVX2 pesadas en D++ que revientan el ensamblador de MinGW
set(DPP_NO_AVX ON CACHE BOOL "" FORCE)
set(DPP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(DPP_INSTALL OFF CACHE BOOL "" FORCE)
set(BUILD_VOICE_SUPPORT OFF CACHE BOOL "" FORCE)

# Inyección de soporte para archivos objeto grandes en MinGW y MSVC
if(WIN32 AND NOT MSVC)
    add_compile_options(-Wa,-mbig-obj)
elseif(MSVC)
    add_compile_options(/bigobj)
endif()

# ==============================================================================
# 2. OPENSSL NATIVO
# ==============================================================================
set(OPENSSL_ROOT_DIR "C:/Program Files/OpenSSL-Win64")
find_package(OpenSSL REQUIRED)

# ==============================================================================
# 3. ZLIB LOCAL (Alias global para D++ y tu proyecto)
# ==============================================================================
file(GLOB ZLIB_SOURCES "${CMAKE_SOURCE_DIR}/zlib/*.c")
add_library(zlibstatic STATIC ${ZLIB_SOURCES})
target_include_directories(zlibstatic PUBLIC "${CMAKE_SOURCE_DIR}/zlib")

if(NOT TARGET ZLIB::ZLIB)
    add_library(ZLIB::ZLIB ALIAS zlibstatic)
endif()

set(ZLIB_FOUND TRUE CACHE BOOL "" FORCE)
set(ZLIB_INCLUDE_DIR "${CMAKE_SOURCE_DIR}/zlib" CACHE PATH "" FORCE)
set(ZLIB_INCLUDE_DIRS "${CMAKE_SOURCE_DIR}/zlib" CACHE PATH "" FORCE)
set(ZLIB_LIBRARY zlibstatic CACHE STRING "" FORCE)
set(ZLIB_LIBRARIES zlibstatic CACHE STRING "" FORCE)

# ==============================================================================
# 4. SUBDIRECTORIO DE D++
# ==============================================================================
add_subdirectory(DPP)

if(TARGET dpp AND WIN32 AND NOT MSVC)
    target_compile_options(dpp PRIVATE -Wa,-mbig-obj)
endif()

# ==============================================================================
# 5. TU EJECUTABLE
# ==============================================================================
add_executable(PROYECTJ
        code/CCODE/Jugador.cpp
        code/CCODE/Jugador.h
        code/CCODE/Carta.cpp
        code/CCODE/Carta.h
        code/CCODE/Inventario.cpp
        code/CCODE/Inventario.h
        code/CCODE/Stock.cpp
        code/CCODE/Stock.h
        code/CCODE/CodeGenerator.cpp
        code/CCODE/CodeGenerator.h
        code/CCODE/CardFactory.cpp
        code/CCODE/CardFactory.h

        "code/DATABASE(CODE)/Database.cpp"
        "code/DATABASE(CODE)/Database.h"
        "code/DATABASE(CODE)/JugadorDB.cpp"
        "code/DATABASE(CODE)/JugadorDB.h"
        "code/DATABASE(CODE)/StockDB.cpp"
        "code/DATABASE(CODE)/StockDB.h"
        "code/DATABASE(CODE)/InventarioDB.cpp"
        "code/DATABASE(CODE)/InventarioDB.h"
        "code/DATABASE(CODE)/CatalogoDB.h"
        "code/DATABASE(CODE)/CatalogoDB.cpp"
        "code/DATABASE(CODE)/CollectionsDB.cpp"
        "code/DATABASE(CODE)/CollectionsDB.h"

        "code/EXCEPTION/BotException.h"
        "code/EXCEPTION/CommandRunner.h"

        Main.cpp

        SQL/sqlite3.c

        code/EMBEDS/UIHelpers.h
        code/EMBEDS/UIHelpers.cpp

        code/COMANDOS/Start.cpp
        code/COMANDOS/Start.h
        code/COMANDOS/Drop.cpp
        code/COMANDOS/Drop.h
        code/COMANDOS/Inventory.cpp
        code/COMANDOS/Inventory.h
        code/COMANDOS/Daily.cpp
        code/COMANDOS/Daily.h
        code/COMANDOS/Trade.cpp
        code/COMANDOS/Trade.h
        code/COMANDOS/Profile.cpp
        code/COMANDOS/Profile.h
        code/COMANDOS/Cooldown.cpp
        code/COMANDOS/Cooldown.h
        code/COMANDOS/Pack.cpp
        code/COMANDOS/Pack.h
        code/COMANDOS/Collections.h
        code/COMANDOS/Collections.cpp
        code/COMANDOS/CollectionAdmin.h
        code/COMANDOS/CollectionAdmin.cpp
        code/COMANDOS/Card.cpp
        code/COMANDOS/Card.h
        code/COMANDOS/CommandManager.cpp
        code/COMANDOS/CommandManager.h
        code/COMANDOS/Refresh.cpp
        code/COMANDOS/Refresh.h
        code/COMANDOS/Refresh.h
        code/RENDERING/stb_image.h
        code/RENDERING/stb_image_write.h
        code/RENDERING/ImageUtils.cpp
        code/RENDERING/ImageUtils.h
        code/RENDERING/DownloadUtils.h
        code/COMANDOS/Train.cpp
        code/COMANDOS/Train.h
        code/COMANDOS/Performance.cpp
        code/COMANDOS/Performance.h
        code/COMANDOS/Comeback.cpp
        code/COMANDOS/Comeback.h
        code/CCODE/Caja.cpp
        code/CCODE/Caja.h
        code/CCODE/Caja.h
        code/COMANDOS/Bazaar.cpp
        code/COMANDOS/Bazaar.h
        code/COMANDOS/Box.cpp
        code/COMANDOS/Box.h
        code/COMANDOS/Adds.cpp
        code/COMANDOS/Adds.h
        code/CCODE/Logro.cpp
        code/CCODE/Logro.h
        "code/DATABASE(CODE)/LogrosDB.cpp"
        "code/DATABASE(CODE)/LogrosDB.h"
        code/COMANDOS/Badges.cpp
        code/COMANDOS/Badges.h
        code/COMANDOS/Allcommands.h
        code/CCODE/Cofre.cpp
        code/CCODE/Cofre.h
        code/COMANDOS/chest.cpp
        code/COMANDOS/chest.h
        code/COMANDOS/TriviaDrop.cpp
        code/COMANDOS/TriviaDrop.h
        code/RENDERING/stb_image_resize.h
        code/COMANDOS/Stats.cpp
        code/COMANDOS/Stats.h
        code/COMANDOS/Help.cpp
        code/COMANDOS/Help.h
        "code/DATABASE(CODE)/RankingDB.cpp"
        "code/DATABASE(CODE)/RankingDB.h"
        code/COMANDOS/Leaderboards.cpp
        code/COMANDOS/Leaderboards.h
        "code/DATABASE(CODE)/DisplayDB.cpp"
        "code/DATABASE(CODE)/DisplayDB.h"
        code/COMANDOS/Display.cpp
        code/COMANDOS/Display.h
        code/CCODE/Fan.cpp
        code/CCODE/Fan.h
        code/CCODE/LevelRewards.cpp
        code/CCODE/LevelRewards.h
        code/COMANDOS/Fame.cpp
        code/COMANDOS/Fame.h
        code/EMBEDS/ProgressBar.cpp
        code/EMBEDS/ProgressBar.h
)

set_target_properties(PROYECTJ PROPERTIES
        OUTPUT_NAME "app"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}"
)

# Forzar bandera de objeto grande en el ejecutable si usas MinGW
if(WIN32 AND NOT MSVC)
    target_compile_options(PROYECTJ PRIVATE -Wa,-mbig-obj)
endif()

# Directorios de inclusión para tu ejecutable
target_include_directories(PROYECTJ PRIVATE
        "${CMAKE_SOURCE_DIR}/DPP/include"
        "${CMAKE_SOURCE_DIR}/zlib"
        "${CMAKE_SOURCE_DIR}/SQL"
        OPENSSL_INCLUDE_DIR
)

# Enlace ÚNICO y limpio de librerías
target_link_libraries(PROYECTJ PRIVATE
        dpp
        zlibstatic
        OpenSSL::SSL
        OpenSSL::Crypto
        ws2_32
        crypt32
        iphlpapi
)

