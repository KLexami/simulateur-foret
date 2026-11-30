# simulateur-foret : des arbres qui poussent et se disputent la lumière
#
#   cmake -S . -B build
#   cmake --build build
#   ctest --test-dir build --output-on-failure

cmake_minimum_required(VERSION 3.16)
project(simulateur_foret C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# ---------------------------------------------------------------- les modules, partagés par le programme et les tests

add_library(foret_modules STATIC
        src/alea.c
        src/arbre.c
        src/croissance.c
        src/foret.c
        src/statistiques.c
        src/dessin.c)
target_include_directories(foret_modules PUBLIC include)

if (NOT MSVC)
    target_compile_options(foret_modules PRIVATE -Wall -Wextra)
    target_link_libraries(foret_modules PUBLIC m)     # math.h
endif ()

# ---------------------------------------------------------------- le programme

add_executable(foret src/main.c)
target_link_libraries(foret PRIVATE foret_modules)
if (NOT MSVC)
    target_compile_options(foret PRIVATE -Wall -Wextra)
endif ()

# ---------------------------------------------------------------- les tests

enable_testing()

add_executable(tests_unitaires tests/tests_unitaires.c)
target_link_libraries(tests_unitaires PRIVATE foret_modules)
# lancés dans le dossier de construction : ils y lisent donnees/ et y écrivent leurs fichiers
file(COPY tests/donnees DESTINATION ${CMAKE_BINARY_DIR})
add_test(NAME unitaires COMMAND tests_unitaires WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

# caractérisation : les sorties du programme sont identiques, octet par octet, aux références
foreach (scenario arbre_petit arbre_moyen arbre_grand essence_cypres essence_saule_pleureur essence_cedre
                  dessin foret_sauvee campagne_base campagne_variee stats erreurs)
    add_test(NAME reference_${scenario}
             COMMAND ${CMAKE_COMMAND}
                     -DSCENARIO=${scenario}
                     -DFORET=$<TARGET_FILE:foret>
                     -DREF=${CMAKE_SOURCE_DIR}/tests/reference
                     -DSORTIE=${CMAKE_BINARY_DIR}/sorties_tests
                     -P ${CMAKE_SOURCE_DIR}/tests/reference.cmake)
endforeach ()
