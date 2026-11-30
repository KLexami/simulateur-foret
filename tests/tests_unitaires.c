/* tests_unitaires.c : tests du comportement des modules, par leurs fonctions publiques
   lancé par CTest depuis le dossier de construction (fichiers lus dans donnees/, écrits dans le dossier courant) */

/* ---------------------------------------------------------------- inclusions */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "alea.h"
#include "arbre.h"
#include "croissance.h"
#include "foret.h"
#include "statistiques.h"

/* ---------------------------------------------------------------- vérifications */

#define VERIFIER(condition) verifier((condition), #condition, __FILE__, __LINE__)
#define PROCHE(a, b) (fabs((double) (a) - (double) (b)) < 1e-9)

/* ---------------------------------------------------------------- variables */

static int nb_verifications = 0;
static int nb_echecs = 0;

/* ---------------------------------------------------------------- prototypes */

static void verifier(int ok, const char *texte, const char *fichier, int ligne);
static void testAlea(void);
static void testFile(void);
static void testTirages(void);
static void testEssences(void);
static void testGrowBud(void);
static void testGrowTree(void);
static void testFichiersArbre(void);
static void testGrille(void);
static void testMesuresForet(void);
static void testReproductibilite(void);
static void testStatistiques(void);
static void testHistogramme(void);

/* ---------------------------------------------------------------- fonctions */

static void verifier(int ok, const char *texte, const char *fichier, int ligne)
{
    nb_verifications++;
    if (!ok)
    {
        nb_echecs++;
        fprintf(stderr, "%s:%d: echec : %s\n", fichier, ligne, texte);
    }
}

/* même graine, même suite ; bornes respectées */
static void testAlea(void)
{
    double suite[5];
    int dans_bornes = 1;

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
    for (int i = 0; i < 10000; i++)
    {
        double x = randomBetween(2, 3);
        int k = randomInt(7);

        dans_bornes = dans_bornes && x >= 2 && x < 3 && k >= 0 && k < 7;
    }
    VERIFIER(dans_bornes);
}

/* premier entré, premier sorti ; vider une file la laisse vide */
static void testFile(void)
{
    t_rameau r1 = {0}, r2 = {0}, r3 = {0};
    t_queue q = createEmptyQueue();

    VERIFIER(isEmptyQueue(q));
    VERIFIER(dequeue(&q) == NULL);
    enqueue(&q, &r1);
    enqueue(&q, &r2);
    enqueue(&q, &r3);
    VERIFIER(dequeue(&q) == &r1);
    VERIFIER(dequeue(&q) == &r2);
    enqueue(&q, &r1);
    VERIFIER(dequeue(&q) == &r3);
    VERIFIER(dequeue(&q) == &r1);
    VERIFIER(isEmptyQueue(q));
    enqueue(&q, &r1);
    enqueue(&q, &r2);
    clearQueue(&q);
    VERIFIER(isEmptyQueue(q));
}

/* une tranche à 100 % est toujours tirée ; une probabilité de 0 % ou 100 % est toujours respectée ;
   les fréquences suivent la table */
static void testTirages(void)
{
    float certain_dernier[3] = {0, 0, 100};
    float certain_premier[2] = {100, 0};
    float table[3] = {70, 25, 5};
    int compte[3] = {0, 0, 0};
    int toujours = 1;

    randomInit(1);
    for (int i = 0; i < 1000; i++)
    {
        toujours = toujours && drawFromTable(certain_dernier, 3) == 2 && drawFromTable(certain_premier, 2) == 0
                   && canGrow(100) == 1 && canGrow(0) == 0 && canGrowInLight(0.1) == 0
                   && howManyBranchesInLight(0.2) == 1;
    }
    VERIFIER(toujours);
    for (int i = 0; i < 100000; i++)
    {
        compte[drawFromTable(table, 3)]++;
    }
    VERIFIER(abs(compte[0] - 70000) < 1000);
    VERIFIER(abs(compte[1] - 25000) < 1000);
    VERIFIER(abs(compte[2] - 5000) < 500);
}

/* les essences se trouvent par leur nom ; leurs tables de rameaux font 100 % */
static void testEssences(void)
{
    const char *noms[4] = {"standard", "cypres", "saule_pleureur", "cedre"};
    t_essence e;

    for (int i = 0; i < 4; i++)
    {
        VERIFIER(findSpecies(noms[i], &e));
        VERIFIER(strcmp(e.nom, noms[i]) == 0);
        VERIFIER(PROCHE(e.p_fils[0] + e.p_fils[1] + e.p_fils[2], 100));
    }
    VERIFIER(!findSpecies("baobab", &e));
}

/* le bourgeon devient du bois et porte n rameaux de la génération suivante */
static void testGrowBud(void)
{
    t_essence e = createStandard();
    t_arbre a = createTree(0, 1);

    randomInit(1);
    growBud(&a, a.pied, 3, 1, &e, 1.0);
    VERIFIER(a.nb_rameaux == 4);
    VERIFIER(a.pied->etat == BOIS);
    VERIFIER(a.pied->nb_fils == 3);
    for (int k = 0; k < 3; k++)
    {
        t_rameau *r = a.pied->p_fils[k];

        VERIFIER(r->gen == 1 && r->saison == 1 && r->etat == BOURGEON && r->num == k + 1);
        VERIFIER(r->dir >= -80 && r->dir <= 80);
        VERIFIER(r->longueur >= 0.7f && r->longueur < 1.3f);
        VERIFIER(r->y > a.pied->y);
    }
    freeBranches(a.pied);
}

/* un arbre seul : le compte tenu par l'arbre est celui de ses rameaux ; aucun rameau sous le sol */
static void testGrowTree(void)
{
    t_essence saule;
    t_arbre a;
    float xmin, xmax;

    findSpecies("saule_pleureur", &saule);
    randomInit(7);
    a = createTree(0, 1);
    growTree(&a, 22, &saule);
    VERIFIER(a.nb_rameaux == countBranches(a.pied));
    VERIFIER(computeHeight(a.pied) <= 22);
    computeExtension(a.pied, &xmin, &xmax);
    VERIFIER(xmin < 0 && xmax > 0);         // le saule retombe des deux côtés
    VERIFIER(computeTop(a.pied) > 1);
    freeBranches(a.pied);
}

/* écrire, relire, réécrire : le même fichier, le même arbre */
static void testFichiersArbre(void)
{
    t_essence e = createStandard();
    t_arbre a, b;
    char ligne_a[256], ligne_b[256];
    FILE *fa, *fb;
    int identiques = 1;

    randomInit(4);
    a = createTree(0, 1);
    growTree(&a, 12, &e);
    VERIFIER(saveTree(a, "test_arbre_a.txt"));
    b = readTree("test_arbre_a.txt");
    VERIFIER(b.nb_rameaux == a.nb_rameaux);
    VERIFIER(countBuds(b.pied) == countBuds(a.pied));
    VERIFIER(computeHeight(b.pied) == computeHeight(a.pied));
    VERIFIER(saveTree(b, "test_arbre_b.txt"));

    fa = fopen("test_arbre_a.txt", "rt");
    fb = fopen("test_arbre_b.txt", "rt");
    while (fa != NULL && fb != NULL && fgets(ligne_a, sizeof ligne_a, fa) != NULL)
    {
        identiques = identiques && fgets(ligne_b, sizeof ligne_b, fb) != NULL && strcmp(ligne_a, ligne_b) == 0;
    }
    VERIFIER(fa != NULL && fb != NULL && identiques);
    if (fa) fclose(fa);
    if (fb) fclose(fb);

    VERIFIER(!saveTree(a, "dossier_inexistant/arbre.txt"));
    freeBranches(a.pied);
    freeBranches(b.pied);
}

/* la forêt fait le tour ; l'altitude est plafonnée ; sans ombre, la lumière vaut 1 partout */
static void testGrille(void)
{
    t_foret f = createForest(4, 3, 10, 0.0, 1000);
    int plein = 1;

    VERIFIER(f.C == 12);
    VERIFIER(columnOf(&f, -0.5f) == 11);
    VERIFIER(columnOf(&f, 12.0f) == 0);
    VERIFIER(columnOf(&f, 25.5f) == 1);
    VERIFIER(rowOf(&f, 3.7f) == 3);
    VERIFIER(rowOf(&f, 50.0f) == 9);

    plantForest(&f, 1, 1);
    simulateForest(&f, 5);
    computeLight(&f);
    for (int r = 0; r < f.HMAX; r++)
    {
        for (int c = 0; c < f.C; c++)
        {
            plein = plein && f.lumiere[r][c] == 1.0;
        }
    }
    VERIFIER(plein);
    freeForest(&f);
}

/* les mesures tenues à jour pendant la pousse sont celles qu'on recalcule sur l'arbre ;
   la grille compte une extrémité par rameau */
static void testMesuresForet(void)
{
    t_foret f = createForest(24, 3, 160, 0.25, 20000);
    long total = 0, occupees = 0;

    plantForest(&f, 1, 0);
    simulateForest(&f, 32);
    for (int k = 0; k < f.K; k++)
    {
        t_arbre_foret *a = &f.arbres[k];
        float xmin, xmax;

        computeExtension(a->arbre.pied, &xmin, &xmax);
        VERIFIER(a->arbre.nb_rameaux == countBranches(a->arbre.pied));
        VERIFIER(a->nb_bourgeons == countBuds(a->arbre.pied));
        VERIFIER(a->hauteur == computeHeight(a->arbre.pied));
        VERIFIER(a->cime == computeTop(a->arbre.pied));
        VERIFIER(a->xmin == xmin && a->xmax == xmax);
        VERIFIER(a->hauteur <= f.saison);
        total += a->arbre.nb_rameaux;
    }
    for (int r = 0; r < f.HMAX; r++)
    {
        for (int c = 0; c < f.C; c++)
        {
            occupees += f.occupation[r][c];
        }
    }
    VERIFIER(occupees == total);
    VERIFIER(total == 6809);            // forêt de validation du cours (data/foret_exemple.txt)
    freeForest(&f);
}

/* même graine, même forêt ; autre graine, autre forêt */
static void testReproductibilite(void)
{
    long totaux[3] = {0, 0, 0};
    int graines[3] = {5, 5, 6};

    for (int i = 0; i < 3; i++)
    {
        t_foret f = createForest(12, 3, 160, 0.25, 20000);

        plantForest(&f, graines[i], 0);
        simulateForest(&f, 20);
        for (int k = 0; k < f.K; k++)
        {
            totaux[i] += f.arbres[k].arbre.nb_rameaux;
        }
        freeForest(&f);
    }
    VERIFIER(totaux[0] == totaux[1]);
    VERIFIER(totaux[0] != totaux[2]);
}

/* les indicateurs des entiers de 1 à 10, calculables à la main */
static void testStatistiques(void)
{
    int n;
    double *v = readColumn("donnees/test_analyse.csv", "valeur", &n);

    VERIFIER(v != NULL && n == 10);
    if (v != NULL)
    {
        VERIFIER(PROCHE(computeMean(v, n), 5.5));
        VERIFIER(PROCHE(computeStdDev(v, n), sqrt(8.25)));
        VERIFIER(PROCHE(computeSkewness(v, n), 0));
        sortValues(v, n);
        VERIFIER(PROCHE(computeMedian(v, n), 5.5));
        VERIFIER(PROCHE(computeQuartile(v, n, 1), 3));
        VERIFIER(PROCHE(computeQuartile(v, n, 3), 8));
        free(v);
    }
    VERIFIER(readColumn("donnees/test_analyse.csv", "absente", &n) == NULL);
    VERIFIER(readColumn("donnees/fichier_absent.csv", "valeur", &n) == NULL);
}

/* les effectifs attendus des fichiers de test du cours */
static void testHistogramme(void)
{
    int n;
    double min, largeur;
    double *v = readColumn("donnees/test_analyse.csv", "valeur", &n);
    double *w = readColumn("donnees/test_histo.csv", "note", &n);
    int attendu_histo[10] = {9, 7, 18, 25, 36, 40, 23, 26, 12, 4};
    int *eff;

    eff = computeHistogram(v, 10, 3, &min, &largeur);
    VERIFIER(PROCHE(min, 1) && PROCHE(largeur, 3));
    VERIFIER(eff[0] == 3 && eff[1] == 3 && eff[2] == 4);    // le maximum est dans la dernière classe
    free(eff);

    eff = computeHistogram(w, n, 10, &min, &largeur);
    for (int i = 0; i < 10; i++)
    {
        VERIFIER(eff[i] == attendu_histo[i]);
    }
    free(eff);

    v[0] = v[1] = v[2] = 4;                                 // toutes égales : une seule classe
    eff = computeHistogram(v, 3, 5, &min, &largeur);
    VERIFIER(eff[0] == 3 && PROCHE(largeur, 0));
    free(eff);
    free(v);
    free(w);
}

/* ---------------------------------------------------------------- programme */

int main(void)
{
    testAlea();
    testFile();
    testTirages();
    testEssences();
    testGrowBud();
    testGrowTree();
    testFichiersArbre();
    testGrille();
    testMesuresForet();
    testReproductibilite();
    testStatistiques();
    testHistogramme();

    printf("%d verifications, %d echec(s)\n", nb_verifications, nb_echecs);
    return nb_echecs == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
