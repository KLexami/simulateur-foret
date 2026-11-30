# reference.cmake : tests de caractérisation, lancés par CTest
#
# Chaque scénario exécute le programme foret, puis compare ses fichiers, octet par octet, aux références
# de tests/reference/ (produites par le projet TI301 d'origine, ou fournies par le cours pour arbre_*.txt).
#
# usage : cmake -DSCENARIO=nom -DFORET=chemin/foret -DREF=tests/reference -DSORTIE=dossier -P reference.cmake

# ---------------------------------------------------------------- outils

# exécute foret avec les arguments donnés ; échoue si le code de retour n'est pas 0
# (STDOUT fichier : la sortie standard est écrite dans ce fichier)
function(executer)
    cmake_parse_arguments(E "" "STDOUT" "ARGS" ${ARGN})
    if (E_STDOUT)
        execute_process(COMMAND "${FORET}" ${E_ARGS} RESULT_VARIABLE code OUTPUT_FILE "${E_STDOUT}")
    else ()
        execute_process(COMMAND "${FORET}" ${E_ARGS} RESULT_VARIABLE code OUTPUT_QUIET)
    endif ()
    if (NOT code EQUAL 0)
        message(FATAL_ERROR "foret ${E_ARGS} : code de retour ${code}")
    endif ()
endfunction()

# exécute foret avec les arguments donnés ; échoue si le code de retour est 0 (la commande devait être refusée)
function(refuser)
    execute_process(COMMAND "${FORET}" ${ARGN} RESULT_VARIABLE code OUTPUT_QUIET ERROR_QUIET)
    if (code EQUAL 0)
        message(FATAL_ERROR "foret ${ARGN} : acceptee, alors qu'elle devait etre refusee")
    endif ()
endfunction()

# compare le fichier produit au fichier de référence, sans tenir compte des fins de ligne :
# les références ont été produites sous Windows (\r\n), le programme écrit des \n sous Linux et macOS
function(comparer produit reference)
    execute_process(COMMAND "${CMAKE_COMMAND}" -E compare_files --ignore-eol "${produit}" "${reference}"
                    RESULT_VARIABLE diff)
    if (NOT diff EQUAL 0)
        message(FATAL_ERROR "${produit} differe de ${reference}")
    endif ()
endfunction()

# ---------------------------------------------------------------- scénarios

file(MAKE_DIRECTORY "${SORTIE}")
set(S "${SORTIE}/${SCENARIO}")
file(GLOB anciens "${S}.*" "${S}_*")                # les fichiers d'un passage précédent ne comptent pas
if (anciens)
    file(REMOVE ${anciens})
endif ()

if (SCENARIO STREQUAL "arbre_petit")              # arbres du cours : règles standard, en pleine lumière
    executer(ARGS arbre --S 3 --graine 5 --sortie "${S}")
    comparer("${S}.txt" "${REF}/arbre_petit.txt")
elseif (SCENARIO STREQUAL "arbre_moyen")
    executer(ARGS arbre --S 8 --graine 3 --sortie "${S}")
    comparer("${S}.txt" "${REF}/arbre_moyen.txt")
elseif (SCENARIO STREQUAL "arbre_grand")
    executer(ARGS arbre --S 30 --graine 4 --sortie "${S}")
    comparer("${S}.txt" "${REF}/arbre_grand.txt")
elseif (SCENARIO MATCHES "^essence_(.+)$")          # bonus : cyprès, saule pleureur, cèdre
    executer(ARGS arbre --essence "${CMAKE_MATCH_1}" --S 22 --graine 7 --sortie "${S}")
    comparer("${S}.txt" "${REF}/${SCENARIO}.txt")
elseif (SCENARIO STREQUAL "dessin")                 # lecture d'un arbre, dessin, animation et page HTML
    executer(ARGS dessiner "${REF}/exemple1.txt" --duree 0.5 --sortie "${S}")
    comparer("${S}.svg" "${REF}/exemple1.svg")
    comparer("${S}_animation.svg" "${REF}/exemple1_animation.svg")
    comparer("${S}.html" "${REF}/exemple1.html")
    if (EXISTS "${S}.txt")                          # l'arbre lu n'est pas réécrit
        message(FATAL_ERROR "dessiner a ecrit ${S}.txt")
    endif ()
elseif (SCENARIO STREQUAL "foret_sauvee")           # forêt de validation du cours, sauvegardée
    executer(ARGS simuler --K 24 --E 3 --A 0.25 --S 32 --R 1 --graine 1 --sauver 1 --sortie "${S}")
    comparer("${S}_foret_0.txt" "${REF}/foret_k24_s32_g1.txt")
elseif (SCENARIO STREQUAL "campagne_base")          # paramètres du projet de probabilités
    executer(ARGS simuler --K 500 --S 60 --A 0.25 --E 3 --R 1 --graine 1 --sortie "${S}")
    comparer("${S}_arbres.csv" "${REF}/campagne_base_arbres.csv")
    comparer("${S}_forets.csv" "${REF}/campagne_base_forets.csv")
elseif (SCENARIO STREQUAL "campagne_variee")        # plusieurs forêts, pieds identiques, autres paramètres
    executer(ARGS simuler --K 50 --S 40 --A 0.1 --E 2 --R 3 --graine 7 --identique 1 --sortie "${S}")
    comparer("${S}_arbres.csv" "${REF}/campagne_variee_arbres.csv")
    comparer("${S}_forets.csv" "${REF}/campagne_variee_forets.csv")
elseif (SCENARIO STREQUAL "stats")                  # résumé, histogramme console et SVG
    executer(ARGS stats "${REF}/campagne_base_arbres.csv" cime --classes 24 --svg "${S}.svg" STDOUT "${S}.txt")
    comparer("${S}.txt" "${REF}/stats_cime.txt")
    comparer("${S}.svg" "${REF}/stats_cime.svg")
elseif (SCENARIO STREQUAL "erreurs")                # les entrées invalides sont refusées
    refuser()
    refuser(inconnue)
    refuser(simuler --K abc)
    refuser(simuler --K 0)
    refuser(simuler --A 2)
    refuser(simuler --identique 3)
    refuser(simuler --Z 1)
    refuser(simuler --K)
    refuser(arbre --essence baobab)
    refuser(arbre --duree 0)
    refuser(arbre --S 2 --sortie "${SORTIE}/dossier_absent/a")
    refuser(dessiner)
    refuser(afficher "${SORTIE}/absent.txt")
    refuser(stats "${REF}/campagne_base_arbres.csv" inconnue)
    refuser(stats "${REF}/campagne_base_arbres.csv" cime --classes 0)
    refuser(simuler --K 2 --S 1 --sortie "${SORTIE}/dossier_absent/c")
else ()
    message(FATAL_ERROR "scenario inconnu : ${SCENARIO}")
endif ()
