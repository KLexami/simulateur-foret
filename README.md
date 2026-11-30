# simulateur-foret

Des arbres qui poussent saison par saison et se disputent la lumière.

Chaque arbre est un arbre au sens informatique : chaque rameau est un nœud, ses fils sont les rameaux qui
partent de son extrémité. Dans une forêt, chaque extrémité de rameau arrête une part de la lumière qui tombe
sur les cases du dessous : un bourgeon à l'ombre pousse moins souvent, donne moins de rameaux, et des rameaux
plus courts.

Issu du projet TI301 (Efrei, 2026) de Valat, Fauquet, Richard et Vogin.

## Construire et tester

Il faut un compilateur C11 et CMake 3.16 ou plus.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Sous Windows avec MSYS2, ajouter `-G "MinGW Makefiles"` à la première commande.

## Utilisation

```sh
foret simuler  [--K n] [--E n] [--A x] [--S n] [--R n] [--graine n] [--identique 0|1] [--sauver 0|1] [--sortie prefixe]
foret arbre    [--essence standard|cypres|saule_pleureur|cedre] [--S n] [--graine n] [--duree s] [--sortie prefixe]
foret dessiner fichier.txt [--duree s] [--sortie prefixe]
foret afficher fichier.txt
foret stats    fichier.csv colonne [--classes n] [--svg fichier]
```

| Commande | Ce qu'elle fait | Fichiers écrits |
|---|---|---|
| `simuler` | simule R forêts de K arbres pendant S saisons | `<prefixe>_arbres.csv` (une ligne par arbre), `<prefixe>_forets.csv` (une par forêt), et avec `--sauver 1` chaque forêt en texte |
| `arbre` | fait pousser un arbre seul, en pleine lumière | `<prefixe>.txt`, `.svg`, `_animation.svg`, `.html` |
| `dessiner` | dessine un arbre lu dans un fichier | `<prefixe>.svg`, `_animation.svg`, `.html` |
| `afficher` | liste les rameaux d'un arbre lu dans un fichier | — |
| `stats` | résumé et histogramme d'une colonne d'un CSV | l'histogramme en SVG |

Les SVG et la page HTML s'ouvrent avec un navigateur. La page HTML montre l'arbre informatique et l'arbre de
profil côte à côte : survoler un rameau le met en évidence dans toutes les vues.

### Réglages d'une forêt

| Option | Sens | Défaut |
|---|---|---|
| `--K` | nombre d'arbres | 500 |
| `--E` | écart entre deux arbres, en colonnes | 3 |
| `--A` | part de la lumière arrêtée par chaque extrémité | 0.25 |
| `--S` | nombre de saisons | 60 |
| `--R` | nombre de forêts (la forêt r utilise la graine `graine + r`) | 1 |
| `--graine` | graine du générateur : la même graine redonne la même forêt | 1 |
| `--identique` | 1 : pieds tous de hauteur 1 ; 0 : hauteurs tirées entre 0,5 et 1,5 | 0 |
| `--sortie` | début du nom des fichiers écrits | `analyse/data/foret_base` |

Les valeurs par défaut sont celles de la forêt du projet de probabilités : depuis la racine du dépôt,
`./build/foret simuler` suffit à produire les données de l'analyse.

Colonnes de `_arbres.csv` : `foret;arbre;rameaux;hauteur;cime;extension;tronque;feuilles`.

### Exemples

```sh
foret simuler --R 100 --sortie tcl
foret stats tcl_arbres.csv rameaux --classes 30 --svg rameaux.svg
foret arbre --essence saule_pleureur --S 22 --graine 7 --sortie saule
```

## Analyse statistique

Le dossier `analyse/` contient les analyses du projet de probabilités (SM301), en Python, gérées avec
[uv](https://docs.astral.sh/uv/). Les données viennent du simulateur et ne sont pas versionnées : on les
produit, puis on lance l'analyse.

```sh
./build/foret simuler    # forêt du sujet, écrite dans analyse/data/foret_base_*.csv
cd analyse
uv run main.py           # toutes les questions : résultats dans la console, figures dans analyse/figures/
uv run main.py 3 5       # seulement les questions 3 et 5
uv run pytest            # tests des calculs, et des questions si la forêt de base existe
```

| Fichier | Rôle |
|---|---|
| `main.py` | point d'entrée : une fonction par question du sujet (`question_1`, `question_2`…) |
| `donnees.py` | lecture des CSV du simulateur ; les réglages (K, S, A, E…) sont lus dans leur en-tête |
| `probabilites.py` | calculs : moments, écarts à l'espérance, asymétrie, mode |
| `graphiques.py` | style, couleurs et sauvegarde des figures (PNG et PDF) |
| `lois.py` | figures de la section 2.1 (lois des caractéristiques, loi de la hauteur) |

## Organisation

```
include/            les déclarations (une en-tête par module)
src/alea.c          générateur pseudo-aléatoire reproductible (SplitMix64)
src/arbre.c         rameaux, file, mesures d'un arbre, lecture et écriture des fichiers
src/croissance.c    tirages, essences, pousse d'un arbre seul
src/foret.c         grilles d'occupation et de lumière, pousse de la forêt, sauvegarde, campagnes
src/statistiques.c  lecture d'une colonne CSV, résumé, histogramme
src/dessin.c        dessins SVG et page HTML
src/main.c          le programme : les sous-commandes
tests/              tests unitaires et tests de caractérisation (sorties comparées aux références)
analyse/            analyses statistiques en Python (voir plus haut)
```

## Conventions

- Chaque fichier suit le même ordre : inclusions, constantes, types, variables, prototypes, puis fonctions.
- Les fonctions gardent les noms anglais de l'API du cours (`growTree`, `readColumn`…) ; variables, champs et
  types sont en français (`nb_rameaux`, `t_foret`). Un paramètre de sortie commence par `p_`.
- Les lettres K, E, A, S et R sont celles du sujet ; toute autre valeur fixe est une constante nommée.
- Accolades sur leur propre ligne, toujours, même autour d'une seule instruction.
- Les commentaires sont au-dessus d'une fonction ou en haut d'un fichier, jamais en bout de ligne. Les en-têtes
  documentent ce que fait chaque fonction ; les `.c` expliquent seulement ce que le code ne dit pas.
- Dans `analyse/`, aucune API n'est imposée : tous les noms sont en français, fonctions comprises
  (`calculer_moments`). Chaque module suit l'ordre imports, constantes, types, fonctions, programme principal.
