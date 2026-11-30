/*
 * tests_unitaires.c
 * Tests du comportement des modules, à travers leurs fonctions publiques.
 *
 * CTest les lance depuis le dossier de construction : les fichiers de données sont lus dans donnees/,
 * et les fichiers produits par les tests sont écrits dans le dossier courant.
 */

/* === Inclusions === */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "alea.h"
#include "arbre.h"
#include "croissance.h"
#include "foret.h"
#include "statistiques.h"

/* === Constantes === */

#define VERIFIER(condition) verify((condition), #condition, __FILE__, __LINE__)
#define PROCHE(a, b) (fabs((double) (a) - (double) (b)) < 1e-9)

#define NB_TIRAGES 100000
#define TOLERANCE_TIRAGES 1000

/* La forêt de validation du cours : K = 24, E = 3, A = 0,25, graine 1, 32 saisons, 6809 rameaux. */
#define K_VALIDATION 24
#define E_VALIDATION 3
#define A_VALIDATION 0.25
#define S_VALIDATION 32
#define RAMEAUX_VALIDATION 6809

/* === Variables === */

static int nb_verifications = 0;
static int nb_echecs = 0;

/* === Prototypes === */

static void verify(int reussie, const char *texte, const char *fichier, int ligne);
static int sameFiles(const char *nom_a, const char *nom_b);
static void testRandom(void);
static void testQueue(void);
static void testDraws(void);
static void testSpecies(void);
static void testGrowBud(void);
static void testGrowTree(void);
static void testTreeFiles(void);
static void testGrid(void);
static void testForestMeasures(void);
static void testReproducibility(void);
static void testStatistics(void);
static void testHistogram(void);

/* === Outils === */

static void verify(int reussie, const char *texte, const char *fichier, int ligne)
{
    nb_verifications++;
    if (!reussie)
    {
        nb_echecs++;
        fprintf(stderr, "%s:%d: echec : %s\n", fichier, ligne, texte);
    }
}

/* 1 si les deux fichiers existent et ont les mêmes lignes */
static int sameFiles(const char *nom_a, const char *nom_b)
{
    FILE *fichier_a = fopen(nom_a, "rt");
    FILE *fichier_b = fopen(nom_b, "rt");
    char ligne_a[256], ligne_b[256];
    int identiques = (fichier_a != NULL && fichier_b != NULL);

    while (identiques && fgets(ligne_a, sizeof ligne_a, fichier_a) != NULL)
    {
        identiques = fgets(ligne_b, sizeof ligne_b, fichier_b) != NULL && strcmp(ligne_a, ligne_b) == 0;
    }
    if (identiques && fgets(ligne_b, sizeof ligne_b, fichier_b) != NULL)
    {
        identiques = 0;
    }

    if (fichier_a != NULL)
    {
        fclose(fichier_a);
    }
    if (fichier_b != NULL)
    {
        fclose(fichier_b);
    }

    return identiques;
}

/* === Tests === */

/* La même graine redonne la même suite, et les tirages restent dans leurs bornes. */
static void testRandom(void)
{
    double suite[5];
    int dans_les_bornes = 1;

    randomInit(42);
    for (int i = 0; i < 5; i++)
    {
        suite[i] = randomReal();
    }
    randomInit(42);
    for (int i = 0; i < 5; i++)
    {
        VERIFIER(randomReal() == suite[i]);
    }

    for (int i = 0; i < NB_TIRAGES; i++)
    {
        double reel = randomBetween(2, 3);
        int entier = randomInt(7);

        dans_les_bornes = dans_les_bornes && reel >= 2 && reel < 3 && entier >= 0 && entier < 7;
    }
    VERIFIER(dans_les_bornes);
}

/* Premier entré, premier sorti ; une file vidée est vide. */
static void testQueue(void)
{
    t_rameau premier = {0}, deuxieme = {0}, troisieme = {0};
    t_file file = createEmptyQueue();

    VERIFIER(isEmptyQueue(file));
    VERIFIER(dequeue(&file) == NULL);

    enqueue(&file, &premier);
    enqueue(&file, &deuxieme);
    enqueue(&file, &troisieme);
    VERIFIER(dequeue(&file) == &premier);
    VERIFIER(dequeue(&file) == &deuxieme);
    enqueue(&file, &premier);
    VERIFIER(dequeue(&file) == &troisieme);
    VERIFIER(dequeue(&file) == &premier);
    VERIFIER(isEmptyQueue(file));

    enqueue(&file, &premier);
    enqueue(&file, &deuxieme);
    clearQueue(&file);
    VERIFIER(isEmptyQueue(file));
}

/* Ce qui est certain arrive toujours, ce qui est impossible jamais, et les fréquences suivent la table. */
static void testDraws(void)
{
    float toujours_la_derniere[3] = {0, 0, 100};
    float toujours_la_premiere[2] = {100, 0};
    float table_standard[3] = {70, 25, 5};
    int effectifs[3] = {0, 0, 0};
    int toujours_respecte = 1;

    randomInit(1);
    for (int i = 0; i < 1000; i++)
    {
        toujours_respecte = toujours_respecte
                            && drawFromTable(toujours_la_derniere, 3) == 2
                            && drawFromTable(toujours_la_premiere, 2) == 0
                            && canGrow(100) == 1
                            && canGrow(0) == 0
                            && canGrowInLight(0.1) == 0
                            && howManyBranchesInLight(0.2) == 1;
    }
    VERIFIER(toujours_respecte);

    for (int i = 0; i < NB_TIRAGES; i++)
    {
        effectifs[drawFromTable(table_standard, 3)]++;
    }
    VERIFIER(abs(effectifs[0] - 70 * NB_TIRAGES / 100) < TOLERANCE_TIRAGES);
    VERIFIER(abs(effectifs[1] - 25 * NB_TIRAGES / 100) < TOLERANCE_TIRAGES);
    VERIFIER(abs(effectifs[2] - 5 * NB_TIRAGES / 100) < TOLERANCE_TIRAGES / 2);
}

/* Chaque essence se retrouve par son nom, et ses probabilités de fils font 100 %. */
static void testSpecies(void)
{
    const char *noms[] = {"standard", "cypres", "saule_pleureur", "cedre"};
    t_essence essence;

    for (int i = 0; i < 4; i++)
    {
        VERIFIER(findSpecies(noms[i], &essence));
        VERIFIER(strcmp(essence.nom, noms[i]) == 0);
        VERIFIER(PROCHE(essence.proba_fils[0] + essence.proba_fils[1] + essence.proba_fils[2], 100));
    }
    VERIFIER(!findSpecies("baobab", &essence));
}

/* Le bourgeon devient du bois et porte ses rameaux, de la génération suivante. */
static void testGrowBud(void)
{
    t_essence standard = createStandard();
    t_arbre arbre = createTree(0, 1);

    randomInit(1);
    growBud(&arbre, arbre.pied, 3, 1, &standard, PLEINE_LUMIERE);
    VERIFIER(arbre.nb_rameaux == 4);
    VERIFIER(arbre.pied->etat == BOIS);
    VERIFIER(arbre.pied->nb_fils == 3);

    for (int i = 0; i < 3; i++)
    {
        t_rameau *fils = arbre.pied->fils[i];

        VERIFIER(fils->generation == 1 && fils->saison == 1 && fils->etat == BOURGEON && fils->numero == i + 1);
        VERIFIER(fils->direction >= -80 && fils->direction <= 80);
        VERIFIER(fils->longueur >= 0.7f && fils->longueur < 1.3f);
        VERIFIER(fils->y > arbre.pied->y);
    }

    freeBranches(arbre.pied);
}

/* Un arbre seul compte bien ses rameaux, et le saule retombe des deux côtés de son pied. */
static void testGrowTree(void)
{
    t_essence saule;
    t_arbre arbre;
    float xmin, xmax;

    findSpecies("saule_pleureur", &saule);
    randomInit(7);
    arbre = createTree(0, 1);
    growTree(&arbre, 22, &saule);

    VERIFIER(arbre.nb_rameaux == countBranches(arbre.pied));
    VERIFIER(computeHeight(arbre.pied) <= 22);
    computeExtension(arbre.pied, &xmin, &xmax);
    VERIFIER(xmin < 0 && xmax > 0);
    VERIFIER(computeTop(arbre.pied) > 1);

    freeBranches(arbre.pied);
}

/* Un arbre écrit puis relu est le même arbre, et se réécrit à l'identique. */
static void testTreeFiles(void)
{
    t_essence standard = createStandard();
    t_arbre arbre, relu;

    randomInit(4);
    arbre = createTree(0, 1);
    growTree(&arbre, 12, &standard);

    VERIFIER(saveTree(arbre, "test_arbre_ecrit.txt"));
    relu = readTree("test_arbre_ecrit.txt");
    VERIFIER(relu.nb_rameaux == arbre.nb_rameaux);
    VERIFIER(countLeaves(relu.pied) == countLeaves(arbre.pied));
    VERIFIER(computeHeight(relu.pied) == computeHeight(arbre.pied));
    VERIFIER(saveTree(relu, "test_arbre_reecrit.txt"));
    VERIFIER(sameFiles("test_arbre_ecrit.txt", "test_arbre_reecrit.txt"));

    VERIFIER(!saveTree(arbre, "dossier_absent/arbre.txt"));

    freeBranches(arbre.pied);
    freeBranches(relu.pied);
}

/* La forêt fait le tour, l'altitude est plafonnée, et sans ombre la lumière est pleine partout. */
static void testGrid(void)
{
    t_foret foret = createForest(4, 3, 10, 0.0, 1000);
    int pleine_lumiere_partout = 1;

    VERIFIER(foret.nb_colonnes == 12);
    VERIFIER(columnOf(&foret, -0.5f) == 11);
    VERIFIER(columnOf(&foret, 12.0f) == 0);
    VERIFIER(columnOf(&foret, 25.5f) == 1);
    VERIFIER(rowOf(&foret, 3.7f) == 3);
    VERIFIER(rowOf(&foret, 50.0f) == 9);

    plantForest(&foret, 1, 1);
    simulateForest(&foret, 5);
    computeLight(&foret);
    for (int rangee = 0; rangee < foret.nb_rangees; rangee++)
    {
        for (int colonne = 0; colonne < foret.nb_colonnes; colonne++)
        {
            pleine_lumiere_partout = pleine_lumiere_partout && foret.lumiere[rangee][colonne] == PLEINE_LUMIERE;
        }
    }
    VERIFIER(pleine_lumiere_partout);

    freeForest(&foret);
}

/*
 * Les mesures tenues à jour pendant la pousse sont celles qu'on recalcule sur l'arbre fini, la grille compte
 * une extrémité par rameau, et on retrouve le nombre de rameaux de la forêt de validation du cours.
 */
static void testForestMeasures(void)
{
    t_foret foret = createForest(K_VALIDATION, E_VALIDATION, NB_RANGEES, A_VALIDATION, RAMEAUX_MAX);
    long nb_rameaux = 0;
    long nb_extremites = 0;

    plantForest(&foret, 1, 0);
    simulateForest(&foret, S_VALIDATION);

    for (int i = 0; i < foret.K; i++)
    {
        t_arbre_foret *arbre_foret = &foret.arbres[i];
        t_rameau *pied = arbre_foret->arbre.pied;
        float xmin, xmax;

        computeExtension(pied, &xmin, &xmax);
        VERIFIER(arbre_foret->arbre.nb_rameaux == countBranches(pied));
        VERIFIER(arbre_foret->nb_feuilles == countLeaves(pied));
        VERIFIER(arbre_foret->hauteur == computeHeight(pied));
        VERIFIER(arbre_foret->cime == computeTop(pied));
        VERIFIER(arbre_foret->xmin == xmin && arbre_foret->xmax == xmax);
        VERIFIER(arbre_foret->hauteur <= foret.saison);
        nb_rameaux += arbre_foret->arbre.nb_rameaux;
    }
    for (int rangee = 0; rangee < foret.nb_rangees; rangee++)
    {
        for (int colonne = 0; colonne < foret.nb_colonnes; colonne++)
        {
            nb_extremites += foret.occupation[rangee][colonne];
        }
    }
    VERIFIER(nb_extremites == nb_rameaux);
    VERIFIER(nb_rameaux == RAMEAUX_VALIDATION);

    freeForest(&foret);
}

/* La même graine donne la même forêt, une autre graine une autre forêt. */
static void testReproducibility(void)
{
    int graines[3] = {5, 5, 6};
    long nb_rameaux[3] = {0, 0, 0};

    for (int i = 0; i < 3; i++)
    {
        t_foret foret = createForest(12, 3, NB_RANGEES, 0.25, RAMEAUX_MAX);

        plantForest(&foret, graines[i], 0);
        simulateForest(&foret, 20);
        for (int j = 0; j < foret.K; j++)
        {
            nb_rameaux[i] += foret.arbres[j].arbre.nb_rameaux;
        }
        freeForest(&foret);
    }

    VERIFIER(nb_rameaux[0] == nb_rameaux[1]);
    VERIFIER(nb_rameaux[0] != nb_rameaux[2]);
}

/* Les indicateurs des entiers de 1 à 10, qui se calculent à la main. */
static void testStatistics(void)
{
    int nb_valeurs;
    double *valeurs = readColumn("donnees/test_analyse.csv", "valeur", &nb_valeurs);

    VERIFIER(valeurs != NULL && nb_valeurs == 10);
    if (valeurs != NULL)
    {
        VERIFIER(PROCHE(computeMean(valeurs, nb_valeurs), 5.5));
        VERIFIER(PROCHE(computeStdDev(valeurs, nb_valeurs), sqrt(8.25)));
        VERIFIER(PROCHE(computeSkewness(valeurs, nb_valeurs), 0));
        sortValues(valeurs, nb_valeurs);
        VERIFIER(PROCHE(computeMedian(valeurs, nb_valeurs), 5.5));
        VERIFIER(PROCHE(computeQuartile(valeurs, nb_valeurs, 1), 3));
        VERIFIER(PROCHE(computeQuartile(valeurs, nb_valeurs, 3), 8));
        free(valeurs);
    }

    VERIFIER(readColumn("donnees/test_analyse.csv", "absente", &nb_valeurs) == NULL);
    VERIFIER(readColumn("donnees/fichier_absent.csv", "valeur", &nb_valeurs) == NULL);
}

/* Les effectifs attendus des fichiers de test du cours, le cas du maximum, et celui de valeurs toutes égales. */
static void testHistogram(void)
{
    int effectifs_attendus[10] = {9, 7, 18, 25, 36, 40, 23, 26, 12, 4};
    int nb_entiers, nb_notes;
    double *entiers = readColumn("donnees/test_analyse.csv", "valeur", &nb_entiers);
    double *notes = readColumn("donnees/test_histo.csv", "note", &nb_notes);
    double minimum, largeur;
    int *effectifs;

    effectifs = computeHistogram(entiers, nb_entiers, 3, &minimum, &largeur);
    VERIFIER(PROCHE(minimum, 1) && PROCHE(largeur, 3));
    VERIFIER(effectifs[0] == 3 && effectifs[1] == 3 && effectifs[2] == 4);
    free(effectifs);

    effectifs = computeHistogram(notes, nb_notes, 10, &minimum, &largeur);
    for (int i = 0; i < 10; i++)
    {
        VERIFIER(effectifs[i] == effectifs_attendus[i]);
    }
    free(effectifs);

    entiers[0] = 4;
    entiers[1] = 4;
    entiers[2] = 4;
    effectifs = computeHistogram(entiers, 3, 5, &minimum, &largeur);
    VERIFIER(effectifs[0] == 3 && PROCHE(largeur, 0));
    free(effectifs);

    free(entiers);
    free(notes);
}

/* === Programme principal === */

int main(void)
{
    testRandom();
    testQueue();
    testDraws();
    testSpecies();
    testGrowBud();
    testGrowTree();
    testTreeFiles();
    testGrid();
    testForestMeasures();
    testReproducibility();
    testStatistics();
    testHistogram();

    printf("%d verifications, %d echec(s)\n", nb_verifications, nb_echecs);

    return nb_echecs == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
