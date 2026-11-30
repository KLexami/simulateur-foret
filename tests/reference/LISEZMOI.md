# Fichiers de référence

Les tests `reference_*` (voir `tests/reference.cmake`) comparent les sorties du programme `foret` à ces fichiers,
sans tenir compte des fins de ligne : les références ont été produites sous Windows (`\r\n`), alors que le
programme écrit des `\n` sous Linux et macOS.

| Fichier | Origine |
|---|---|
| `arbre_petit.txt`, `arbre_moyen.txt`, `arbre_grand.txt`, `exemple1.txt` | fournis par le cours TI301 |
| `foret_k24_s32_g1.txt` | forêt de validation du cours (identique à `foret_exemple.txt` fourni) |
| `exemple1.svg`, `exemple1_animation.svg`, `exemple1.html` | projet TI301 d'origine (`etape_1`) |
| `campagne_*.csv`, `stats_cime.*` | projet TI301 d'origine (`p3_etape_1`, `p3_etape_3`) |
| `essence_cypres.txt`, `essence_cedre.txt` | projet TI301 d'origine (`essences`) |
| `essence_saule_pleureur.txt` | **régénéré** par ce projet (voir ci-dessous) |

## Le saule pleureur

Le projet d'origine faisait pousser les rameaux avec trois fonctions presque identiques, de précisions différentes :
`growBudInLight` (forêt) tirait l'angle et la longueur en `double`, `growBudSpecies` (essences) en `float`.
Elles sont réunies en une seule fonction, `growBud`, en `double` : les forêts et les arbres du cours restent
identiques octet par octet. Pour le saule pleureur, l'arbre est le même (2969 rameaux, même structure),
mais une direction sur 2969 change au 2e chiffre après la virgule (`-52.68` devient `-52.69`), parce que la
valeur tombe sur une frontière d'arrondi. Ce fichier est donc celui que produit le nouveau code.
