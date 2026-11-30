/*
 * foret.c
 * Grilles d'occupation et de lumière, pousse de la forêt, sauvegarde et campagnes de simulations.
 */

/* === Inclusions === */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

#include "foret.h"
#include "croissance.h"
#include "alea.h"

/* === Constantes === */

/* Hauteur des pieds : identique pour tous, ou tirée au hasard entre deux bornes. */
#define HAUTEUR_PIED 1
#define HAUTEUR_PIED_MIN 0.5
#define HAUTEUR_PIED_MAX 1.5

/* Dans le noir complet, un rameau ne mesure plus que cette part de sa longueur en pleine lumière. */
#define PART_LONGUEUR_DANS_LE_NOIR 0.5

/* Par défaut, une campagne simule la forêt du sujet et l'écrit là où l'analyse statistique la lit. */
#define K_PAR_DEFAUT 500
#define E_PAR_DEFAUT 3
#define A_PAR_DEFAUT 0.25
#define S_PAR_DEFAUT 60
#define R_PAR_DEFAUT 1
#define GRAINE_PAR_DEFAUT 1
#define PREFIXE_PAR_DEFAUT "analyse/data/foret_base"

/* === Prototypes locaux === */

static void *allocate(size_t taille);
static t_arbre_foret createForestTree(int numero, float x, float y);
static void freeForestTree(t_arbre_foret *arbre_foret);
static void addToGrid(t_foret *foret, t_rameau *rameau);
static double getLight(t_foret *foret, t_rameau *rameau);
static void updateMeasures(t_arbre_foret *arbre_foret, t_rameau *nouveau);
static void growSeasonInForest(t_foret *foret, t_arbre_foret *arbre_foret, const t_essence *essence);
static void writeCampaignSettings(FILE *fichier, t_campagne campagne);
static void writeForestMeasures(FILE *fichier_arbres, FILE *fichier_forets, t_foret *foret, int numero_foret);

/* === Fonctions locales === */

/* malloc qui arrête le programme si la mémoire manque */
static void *allocate(size_t taille)
{
    void *zone = malloc(taille);

    if (zone == NULL)
    {
        fprintf(stderr, "foret : plus assez de memoire\n");
        exit(EXIT_FAILURE);
    }

    return zone;
}

/* un arbre réduit à son pied, qui est son seul bourgeon */
static t_arbre_foret createForestTree(int numero, float x, float y)
{
    t_arbre_foret arbre_foret;

    arbre_foret.arbre = createTree(x, y);
    arbre_foret.bourgeons = createEmptyQueue();
    enqueue(&arbre_foret.bourgeons, arbre_foret.arbre.pied);
    arbre_foret.saison = 0;
    arbre_foret.numero = numero;
    arbre_foret.hauteur = 0;
    arbre_foret.cime = y;
    arbre_foret.xmin = x;
    arbre_foret.xmax = x;
    arbre_foret.nb_feuilles = 1;
    arbre_foret.tronque = 0;

    return arbre_foret;
}

/* libère d'abord les cellules de la file de bourgeons, puis les rameaux */
static void freeForestTree(t_arbre_foret *arbre_foret)
{
    clearQueue(&arbre_foret->bourgeons);
    freeBranches(arbre_foret->arbre.pied);
    arbre_foret->arbre.pied = NULL;
    arbre_foret->arbre.nb_rameaux = 0;
    arbre_foret->nb_feuilles = 0;
}

/* compte l'extrémité du rameau dans la grille d'occupation */
static void addToGrid(t_foret *foret, t_rameau *rameau)
{
    foret->occupation[rowOf(foret, rameau->y)][columnOf(foret, rameau->x)]++;
}

/* lumière reçue à l'extrémité du rameau */
static double getLight(t_foret *foret, t_rameau *rameau)
{
    return foret->lumiere[rowOf(foret, rameau->y)][columnOf(foret, rameau->x)];
}

/* élargit les mesures de l'arbre au rameau qui vient de pousser */
static void updateMeasures(t_arbre_foret *arbre_foret, t_rameau *nouveau)
{
    if (nouveau->generation > arbre_foret->hauteur)
    {
        arbre_foret->hauteur = nouveau->generation;
    }
    if (nouveau->y > arbre_foret->cime)
    {
        arbre_foret->cime = nouveau->y;
    }
    if (nouveau->x < arbre_foret->xmin)
    {
        arbre_foret->xmin = nouveau->x;
    }
    if (nouveau->x > arbre_foret->xmax)
    {
        arbre_foret->xmax = nouveau->x;
    }
}

/*
 * Une saison pour un arbre de la forêt. Chaque bourgeon pousse selon la lumière de sa case, avec la géométrie
 * de l'essence, et ses rameaux sont d'autant plus courts qu'il reçoit peu de lumière. Un bourgeon qui pousse
 * n'est plus une feuille, mais ses fils le sont : l'arbre gagne nb_fils - 1 feuilles.
 * Un arbre tronqué ne pousse plus.
 */
static void growSeasonInForest(t_foret *foret, t_arbre_foret *arbre_foret, const t_essence *essence)
{
    t_file bourgeons_suivants = createEmptyQueue();

    arbre_foret->saison++;
    if (arbre_foret->tronque)
    {
        return;
    }

    while (!isEmptyQueue(arbre_foret->bourgeons))
    {
        t_rameau *bourgeon = dequeue(&arbre_foret->bourgeons);
        double lumiere = getLight(foret, bourgeon);
        double facteur_longueur;
        int nb_fils;

        if (!canGrowInLight(lumiere))
        {
            enqueue(&bourgeons_suivants, bourgeon);
            continue;
        }

        nb_fils = howManyBranchesInLight(lumiere);
        facteur_longueur = PART_LONGUEUR_DANS_LE_NOIR + (1 - PART_LONGUEUR_DANS_LE_NOIR) * lumiere;
        growBud(&arbre_foret->arbre, bourgeon, nb_fils, arbre_foret->saison, essence, facteur_longueur);
        arbre_foret->nb_feuilles += nb_fils - 1;

        for (int i = 0; i < bourgeon->nb_fils; i++)
        {
            updateMeasures(arbre_foret, bourgeon->fils[i]);
            addToGrid(foret, bourgeon->fils[i]);
            enqueue(&bourgeons_suivants, bourgeon->fils[i]);
        }
    }
    arbre_foret->bourgeons = bourgeons_suivants;

    if (arbre_foret->arbre.nb_rameaux >= foret->rameaux_max)
    {
        arbre_foret->tronque = 1;
    }
}

/* les réglages de la campagne, en commentaire au début de chaque fichier CSV */
static void writeCampaignSettings(FILE *fichier, t_campagne campagne)
{
    fprintf(fichier, "# K=%d E=%d A=%.3f S=%d R=%d graine=%d identique=%d HMAX=%d P_max=%d\n",
            campagne.K, campagne.E, campagne.A, campagne.S, campagne.R, campagne.graine, campagne.identique,
            NB_RANGEES, RAMEAUX_MAX);
}

/* une ligne par arbre dans le fichier des arbres, une ligne pour toute la forêt dans le fichier des forêts */
static void writeForestMeasures(FILE *fichier_arbres, FILE *fichier_forets, t_foret *foret, int numero_foret)
{
    int nb_rameaux = 0;
    double somme_cimes = 0;
    double somme_extensions = 0;
    double cime_moyenne, extension_moyenne;

    for (int i = 0; i < foret->K; i++)
    {
        t_arbre_foret *arbre_foret = &foret->arbres[i];
        float extension = arbre_foret->xmax - arbre_foret->xmin;

        fprintf(fichier_arbres, "%d;%d;%d;%d;%.3f;%.3f;%d;%d\n",
                numero_foret, i, arbre_foret->arbre.nb_rameaux, arbre_foret->hauteur, arbre_foret->cime,
                extension, arbre_foret->tronque, arbre_foret->nb_feuilles);
        nb_rameaux += arbre_foret->arbre.nb_rameaux;
        somme_cimes += arbre_foret->cime;
        somme_extensions += extension;
    }

    cime_moyenne = somme_cimes / foret->K;
    extension_moyenne = somme_extensions / foret->K;
    fprintf(fichier_forets, "%d;%d;%.4f;%.4f\n", numero_foret, nb_rameaux, cime_moyenne, extension_moyenne);
    printf("Foret %d : %d rameaux, cime moyenne %.2f, extension moyenne %.2f\n",
           numero_foret, nb_rameaux, cime_moyenne, extension_moyenne);
}

/* === Grille === */

/* En C, le reste d'une division d'un nombre négatif est négatif (-1 % 12 vaut -1) : on le ramène dans la grille. */
int columnOf(t_foret *foret, float x)
{
    int colonne = (int) floorf(x) % foret->nb_colonnes;

    if (colonne < 0)
    {
        colonne += foret->nb_colonnes;
    }

    return colonne;
}

int rowOf(t_foret *foret, float y)
{
    int rangee = (int) floorf(y);

    if (rangee >= foret->nb_rangees)
    {
        return foret->nb_rangees - 1;
    }
    if (rangee < 0)
    {
        return 0;
    }
    return rangee;
}

/* Chaque colonne part de la pleine lumière, au-dessus de la forêt, et chaque extrémité en arrête une part A. */
void computeLight(t_foret *foret)
{
    for (int colonne = 0; colonne < foret->nb_colonnes; colonne++)
    {
        double lumiere = PLEINE_LUMIERE;

        for (int rangee = foret->nb_rangees - 1; rangee >= 0; rangee--)
        {
            foret->lumiere[rangee][colonne] = lumiere;
            for (int i = 0; i < foret->occupation[rangee][colonne]; i++)
            {
                lumiere *= (1 - foret->A);
            }
        }
    }
}

/* === Forêt === */

t_foret createForest(int K, int E, int nb_rangees, double A, int rameaux_max)
{
    t_foret foret;

    foret.K = K;
    foret.E = E;
    foret.A = A;
    foret.nb_colonnes = K * E;
    foret.nb_rangees = nb_rangees;
    foret.rameaux_max = rameaux_max;
    foret.saison = 0;
    foret.arbres = allocate(K * sizeof(t_arbre_foret));
    foret.occupation = allocate(nb_rangees * sizeof(int *));
    foret.lumiere = allocate(nb_rangees * sizeof(double *));

    for (int rangee = 0; rangee < nb_rangees; rangee++)
    {
        foret.occupation[rangee] = allocate(foret.nb_colonnes * sizeof(int));
        foret.lumiere[rangee] = allocate(foret.nb_colonnes * sizeof(double));
        for (int colonne = 0; colonne < foret.nb_colonnes; colonne++)
        {
            foret.occupation[rangee][colonne] = 0;
            foret.lumiere[rangee][colonne] = PLEINE_LUMIERE;
        }
    }

    return foret;
}

void plantForest(t_foret *foret, int graine, int identique)
{
    for (int i = 0; i < foret->K; i++)
    {
        float milieu_des_colonnes = i * foret->E + foret->E / 2.0f;

        foret->arbres[i] = createForestTree(i, milieu_des_colonnes, HAUTEUR_PIED);
    }

    randomInit(graine);
    if (!identique)
    {
        for (int i = 0; i < foret->K; i++)
        {
            float hauteur = randomBetween(HAUTEUR_PIED_MIN, HAUTEUR_PIED_MAX);
            t_rameau *pied = foret->arbres[i].arbre.pied;

            pied->y = hauteur;
            pied->longueur = hauteur;
            foret->arbres[i].cime = hauteur;
        }
    }

    for (int i = 0; i < foret->K; i++)
    {
        addToGrid(foret, foret->arbres[i].arbre.pied);
    }
    foret->saison = 0;
}

/*
 * La lumière est calculée une seule fois par saison, avant que les arbres poussent :
 * aucun arbre n'est avantagé par son rang.
 */
void growForestSeason(t_foret *foret)
{
    t_essence essence = createStandard();

    computeLight(foret);
    for (int i = 0; i < foret->K; i++)
    {
        growSeasonInForest(foret, &foret->arbres[i], &essence);
    }
    foret->saison++;
}

void simulateForest(t_foret *foret, int S)
{
    for (int saison = 0; saison < S; saison++)
    {
        growForestSeason(foret);
    }
}

void freeForest(t_foret *foret)
{
    for (int i = 0; i < foret->K; i++)
    {
        freeForestTree(&foret->arbres[i]);
    }
    free(foret->arbres);
    foret->arbres = NULL;

    for (int rangee = 0; rangee < foret->nb_rangees; rangee++)
    {
        free(foret->occupation[rangee]);
        free(foret->lumiere[rangee]);
    }
    free(foret->occupation);
    free(foret->lumiere);
    foret->occupation = NULL;
    foret->lumiere = NULL;
}

int saveForest(t_foret *foret, const char *nom_fichier)
{
    FILE *fichier = fopen(nom_fichier, "wt");

    if (fichier == NULL)
    {
        perror(nom_fichier);
        return 0;
    }

    fprintf(fichier, "FORET %d %d %d %d %.3f %d %d\n",
            foret->K, foret->E, foret->nb_colonnes, foret->nb_rangees, foret->A, foret->rameaux_max, foret->saison);
    for (int i = 0; i < foret->K; i++)
    {
        t_arbre_foret *arbre_foret = &foret->arbres[i];

        fprintf(fichier, "ARBRE %d %d %d\n", arbre_foret->numero, arbre_foret->tronque, arbre_foret->arbre.nb_rameaux);
        writeTree(fichier, arbre_foret->arbre.pied);
    }
    fclose(fichier);

    return 1;
}

/* === Campagne === */

t_campagne createCampaign(void)
{
    t_campagne campagne;

    campagne.K = K_PAR_DEFAUT;
    campagne.E = E_PAR_DEFAUT;
    campagne.A = A_PAR_DEFAUT;
    campagne.S = S_PAR_DEFAUT;
    campagne.R = R_PAR_DEFAUT;
    campagne.graine = GRAINE_PAR_DEFAUT;
    campagne.identique = 0;
    campagne.sauver = 0;
    strcpy(campagne.prefixe, PREFIXE_PAR_DEFAUT);

    return campagne;
}

int runCampaign(t_campagne campagne)
{
    clock_t debut = clock();
    char nom_fichier[LONGUEUR_NOM_FICHIER];
    FILE *fichier_arbres;
    FILE *fichier_forets;
    int tout_est_ecrit = 1;

    snprintf(nom_fichier, sizeof nom_fichier, "%s_arbres.csv", campagne.prefixe);
    fichier_arbres = fopen(nom_fichier, "w");
    snprintf(nom_fichier, sizeof nom_fichier, "%s_forets.csv", campagne.prefixe);
    fichier_forets = fopen(nom_fichier, "w");
    if (fichier_arbres == NULL || fichier_forets == NULL)
    {
        if (fichier_arbres != NULL)
        {
            fclose(fichier_arbres);
        }
        if (fichier_forets != NULL)
        {
            fclose(fichier_forets);
        }
        return 0;
    }

    writeCampaignSettings(fichier_arbres, campagne);
    writeCampaignSettings(fichier_forets, campagne);
    fprintf(fichier_arbres, "foret;arbre;rameaux;hauteur;cime;extension;tronque;feuilles\n");
    fprintf(fichier_forets, "foret;rameaux;cime_moy;extension_moy\n");

    for (int numero_foret = 0; numero_foret < campagne.R; numero_foret++)
    {
        t_foret foret = createForest(campagne.K, campagne.E, NB_RANGEES, campagne.A, RAMEAUX_MAX);

        plantForest(&foret, campagne.graine + numero_foret, campagne.identique);
        simulateForest(&foret, campagne.S);
        writeForestMeasures(fichier_arbres, fichier_forets, &foret, numero_foret);
        if (campagne.sauver)
        {
            snprintf(nom_fichier, sizeof nom_fichier, "%s_foret_%d.txt", campagne.prefixe, numero_foret);
            if (!saveForest(&foret, nom_fichier))
            {
                tout_est_ecrit = 0;
            }
        }
        freeForest(&foret);
    }

    fclose(fichier_arbres);
    fclose(fichier_forets);
    printf("Duree : %.2f s\n", (double) (clock() - debut) / CLOCKS_PER_SEC);

    return tout_est_ecrit;
}
