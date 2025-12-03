cmake_minimum_required(VERSION 3.20)
project(Ant_Algorithm_TSP) # Tu może być inna nazwa Twojego projektu, zostaw swoją

set(CMAKE_CXX_STANDARD 17)

# --- 1. Konfiguracja Głównej Aplikacji (z Menu) ---
add_executable(MainApp
        main.cpp
        Menu.cpp
        Menu.h
        Mrowkowy.cpp
        Mrowkowy.h
        Graf.cpp
        Graf.h
        )

# --- 2. Konfiguracja TestRunnera (Bez main.cpp i Menu.cpp!) ---
add_executable(TestRunnerApp
        TestRunner.cpp
        Mrowkowy.cpp
        Mrowkowy.h
        Graf.cpp
        Graf.h
        )