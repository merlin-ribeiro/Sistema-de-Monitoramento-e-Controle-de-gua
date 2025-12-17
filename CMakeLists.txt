cmake_minimum_required(VERSION 3.10)
project(SistemaSMCA)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# 1. CAMINHO DO QT 6 (Verifique se a versão é exatamente 6.10.1 no seu PC)
set(CMAKE_PREFIX_PATH "C:/Qt/6.10.1/mingw_64")

# 2. CAMINHO DO SISTEMA DE HIDROMETRO
set(PASTA_HIDROMETRO "C:/Users/merlin/CLionProjects/SistemaHidrometro")

find_package(Qt6 COMPONENTS Widgets REQUIRED)

# Isso ajuda a IDE a encontrar os ficheiros .h para remover o erro de "Project Target"
include_directories(${PASTA_HIDROMETRO})
include_directories(${CMAKE_CURRENT_SOURCE_DIR})

# Adicionamos os .cpp E os .h aqui para a IDE indexar corretamente
add_executable(SistemaSMCA
        main.cpp
        SistemaSMCA.h
        "${PASTA_HIDROMETRO}/Hidrometro.cpp"
        "${PASTA_HIDROMETRO}/Hidrometro.h"
        "${PASTA_HIDROMETRO}/MainWindow.cpp"
        "${PASTA_HIDROMETRO}/MainWindow.h"
)

target_link_libraries(SistemaSMCA PRIVATE Qt6::Widgets)