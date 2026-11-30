/* foret.c : la forêt, ses grilles d'occupation et de lumière, sa pousse, sa sauvegarde et les campagnes */

/* ---------------------------------------------------------------- inclusions */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

#include "foret.h"
#include "croissance.h"
#include "alea.h"

/* ---------------------------------------------------------------- prototypes locaux */

static void *allocate(size_t taille);
static t_arbre_foret createForestTree(int id, float x, float y);
static void freeForestTree(t_arbre_foret *a);
static void addToGrid(t_foret *f, t_rameau *r);
static double getLight(t_foret *f, t_rameau *r);
static void updateMeasures(t_arbre_foret *a, t_rameau *r);
static void growSeasonInForest(t_foret *f, t_arbre_foret *a, const t_essence *e);
static void writeCampaignHeader(FILE *fich, t_campagne c);
static void writeForestMeasures(FILE *fa, FILE *ff, t_foret *f, int r);

/* ---------------------------------------------------------------- fonctions locales */

/* malloc qui arrête le programme en cas d'échec */
static void *allocate(size_t taille)
{
    void *p = malloc(taille);

    if (p == NULL)
    {
        fprintf(stderr, "foret : allocation impossible\n");
        exit(EXIT_FAILURE);
    }

    return p;
}

/* un arbre réduit à son pied, dont le pied est le seul bourgeon */
static t_arbre_foret createForestTree(int id, float x, float y)
{
    t_arbre_foret a;

    a.arbre = createTree(x, y);
    a.bourgeons = createEmptyQueue();
    enqueue(&a.bourgeons, a.arbre.pied);
    a.saison = 0;
    a.id = id;
    a.hauteur = 0;
    a.cime = y;
    a.xmin = x;
    a.xmax = x;
    a.nb_bourgeons = 1;
    a.tronque = 0;

    return a;
}

/* libère les cellules de la file de bourgeons d'abord, puis les rameaux */
static void freeForestTree(t_arbre_foret *a)
{
    clearQueue(&a->bourgeons);
    freeBranches(a->arbre.pied);
    a->arbre.pied = NULL;
    a->arbre.nb_rameaux = 0;
    a->nb_bourgeons = 0;
}

/* compte l'extrémité de r dans la grille d'occupation */
static void addToGrid(t_foret *f, t_rameau *r)
{
    f->occupation[rowOf(f, r->y)][columnOf(f, r->x)]++;
}

/* lumière reçue par l'extrémité de r */
static double getLight(t_foret *f, t_rameau *r)
{
    return f->lumiere[rowOf(f, r->y)][columnOf(f, r->x)];
}

/* mesures de l'arbre a, élargies au nouveau rameau r */
static void updateMeasures(t_arbre_foret *a, t_rameau *r)
{
    if (r->gen > a->hauteur)
    {
        a->hauteur = r->gen;
    }
    if (r->y > a->cime)
    {
        a->cime = r->y;
    }
    if (r->x < a->xmin)
    {
        a->xmin = r->x;
    }
    if (r->x > a->xmax)
    {
        a->xmax = r->x;
    }
}

/* une saison pour l'arbre a : chaque bourgeon pousse selon la lumière de sa case, avec la géométrie de l'essence e
   et des rameaux d'autant plus courts qu'il y a peu de lumière.
   Un arbre tronqué ne pousse plus ; un bourgeon qui ne pousse pas reste bourgeon (il passe dans G) ;
   un bourgeon qui pousse n'en est plus un, mais ses n fils le sont : le nombre de bourgeons augmente de n - 1.
   L'arbre est tronqué s'il atteint P_max rameaux. */
static void growSeasonInForest(t_foret *f, t_arbre_foret *a, const t_essence *e)
{
    t_queue G = createEmptyQueue();

    a->saison++;
    if (a->tronque)
    {
        return;
    }

    while (!isEmptyQueue(a->bourgeons))
    {
        t_rameau *b = dequeue(&a->bourgeons);
        double L = getLight(f, b);
        int n;

        if (!canGrowInLight(L))
        {
            enqueue(&G, b);
            continue;
        }
        n = howManyBranchesInLight(L);
        growBud(&a->arbre, b, n, a->saison, e, 0.5 + 0.5 * L);
        a->nb_bourgeons += n - 1;
        for (int k = 0; k < b->nb_fils; k++)
        {
            updateMeasures(a, b->p_fils[k]);
            addToGrid(f, b->p_fils[k]);
            enqueue(&G, b->p_fils[k]);
        }
    }
    a->bourgeons = G;

    if (a->arbre.nb_rameaux >= f->P_max)
    {
        a->tronque = 1;
    }
}

/* les réglages de la campagne, en commentaire au début de chaque fichier CSV */
static void writeCampaignHeader(FILE *fich, t_campagne c)
{
    fprintf(fich, "# K=%d E=%d A=%.3f S=%d R=%d graine=%d identique=%d HMAX=%d P_max=%d\n",
            c.K, c.E, c.A, c.S, c.R, c.graine, c.identique, H_MAX, P_MAX);
}

/* les mesures de la forêt numéro r : une ligne par arbre dans fa, une ligne pour la forêt dans ff */
static void writeForestMeasures(FILE *fa, FILE *ff, t_foret *f, int r)
{
    int total = 0;
    double somCime = 0, somExt = 0;

    for (int i = 0; i < f->K; i++)
    {
        t_arbre_foret *a = &f->arbres[i];
        float ext = a->xmax - a->xmin;

        fprintf(fa, "%d;%d;%d;%d;%.3f;%.3f;%d;%d\n", r, i,
                a->arbre.nb_rameaux, a->hauteur, a->cime, ext, a->tronque, a->nb_bourgeons);
        total += a->arbre.nb_rameaux;
        somCime += a->cime;
        somExt += ext;
    }
    fprintf(ff, "%d;%d;%.4f;%.4f\n", r, total, somCime / f->K, somExt / f->K);
    printf("Foret %d : %d rameaux, cime moyenne %.2f, extension moyenne %.2f\n",
           r, total, somCime / f->K, somExt / f->K);
}

/* ---------------------------------------------------------------- grille */

/* en C, le reste d'un nombre négatif est négatif (-1 % 12 vaut -1) : on le ramène entre 0 et C - 1 */
int columnOf(t_foret *f, float x)
{
    int c = (int) floorf(x) % f->C;

    if (c < 0)
    {
        c += f->C;
    }

    return c;
}

int rowOf(t_foret *f, float y)
{
    int r = (int) floorf(y);

    if (r >= f->HMAX)
    {
        r = f->HMAX - 1;
    }
    else if (r < 0)
    {
        r = 0;
    }

    return r;
}

/* chaque colonne part de la pleine lumière (L = 1) au-dessus de la forêt et se parcourt de haut en bas :
   chaque extrémité d'une case arrête une part A de la lumière qui reste pour les cases du dessous */
void computeLight(t_foret *f)
{
    for (int c = 0; c < f->C; c++)
    {
        double L = 1.0;

        for (int r = f->HMAX - 1; r >= 0; r--)
        {
            f->lumiere[r][c] = L;
            for (int n = 0; n < f->occupation[r][c]; n++)
            {
                L *= (1 - f->A);
            }
        }
    }
}

/* ---------------------------------------------------------------- forêt */

t_foret createForest(int K, int E, int HMAX, double A, int P_max)
{
    t_foret f;

    f.K = K;
    f.E = E;
    f.C = K * E;
    f.HMAX = HMAX;
    f.A = A;
    f.P_max = P_max;
    f.saison = 0;
    f.arbres = allocate(K * sizeof(t_arbre_foret));
    f.occupation = allocate(HMAX * sizeof(int *));
    f.lumiere = allocate(HMAX * sizeof(double *));

    for (int r = 0; r < HMAX; r++)
    {
        f.occupation[r] = calloc(f.C, sizeof(int));
        f.lumiere[r] = allocate(f.C * sizeof(double));
        if (f.occupation[r] == NULL)
        {
            fprintf(stderr, "foret : allocation impossible\n");
            exit(EXIT_FAILURE);
        }
        for (int c = 0; c < f.C; c++)
        {
            f.lumiere[r][c] = 1.0;
        }
    }

    return f;
}

/* l'arbre i est planté au milieu de ses E colonnes ; sauf pieds identiques, la hauteur de chaque pied
   est tirée entre 0,5 et 1,5 */
void plantForest(t_foret *f, int seed, int identique)
{
    for (int i = 0; i < f->K; i++)
    {
        f->arbres[i] = createForestTree(i, i * f->E + f->E / 2.0f, 1);
    }

    randomInit(seed);
    if (!identique)
    {
        for (int i = 0; i < f->K; i++)
        {
            float y = randomBetween(0.5, 1.5);
            t_rameau *pied = f->arbres[i].arbre.pied;

            pied->y = y;
            pied->longueur = y;
            f->arbres[i].cime = y;
        }
    }

    for (int i = 0; i < f->K; i++)
    {
        addToGrid(f, f->arbres[i].arbre.pied);
    }
    f->saison = 0;
}

/* la lumière est calculée une seule fois par saison, avant la pousse de tous les arbres ;
   les arbres de la forêt suivent la géométrie de l'essence standard */
void growForestSeason(t_foret *f)
{
    t_essence e = createStandard();

    computeLight(f);
    for (int k = 0; k < f->K; k++)
    {
        growSeasonInForest(f, &f->arbres[k], &e);
    }
    f->saison++;
}

void simulateForest(t_foret *f, int S)
{
    for (int s = 0; s < S; s++)
    {
        growForestSeason(f);
    }
}

void freeForest(t_foret *f)
{
    for (int k = 0; k < f->K; k++)
    {
        freeForestTree(&f->arbres[k]);
    }
    free(f->arbres);
    f->arbres = NULL;

    for (int r = 0; r < f->HMAX; r++)
    {
        free(f->occupation[r]);
        free(f->lumiere[r]);
    }
    free(f->occupation);
    free(f->lumiere);
    f->occupation = NULL;
    f->lumiere = NULL;
}

int saveForest(t_foret *f, const char *nom_fichier)
{
    FILE *fic = fopen(nom_fichier, "wt");

    if (fic == NULL)
    {
        perror(nom_fichier);
        return 0;
    }
    fprintf(fic, "FORET %d %d %d %d %.3f %d %d\n", f->K, f->E, f->C, f->HMAX, f->A, f->P_max, f->saison);
    for (int k = 0; k < f->K; k++)
    {
        t_arbre_foret *a = &f->arbres[k];

        fprintf(fic, "ARBRE %d %d %d\n", a->id, a->tronque, a->arbre.nb_rameaux);
        writeTree(fic, a->arbre.pied);
    }
    fclose(fic);

    return 1;
}

/* ---------------------------------------------------------------- campagne */

t_campagne createCampaign(void)
{
    t_campagne c;

    c.K = 50;
    c.E = 3;
    c.A = 0.25;
    c.S = 120;
    c.R = 1;
    c.graine = 1;
    c.identique = 0;
    c.sauver = 0;
    strcpy(c.sortie, "campagne");

    return c;
}

/* nom reçoit chaque nom de fichier : le préfixe, plus un suffixe ; la forêt r utilise la graine graine + r */
int runCampaign(t_campagne c)
{
    clock_t debut = clock();
    char nom[LONGUEUR_NOM + 32];
    FILE *fa, *ff;
    int ok = 1;

    snprintf(nom, sizeof nom, "%s_arbres.csv", c.sortie);
    fa = fopen(nom, "w");
    snprintf(nom, sizeof nom, "%s_forets.csv", c.sortie);
    ff = fopen(nom, "w");
    if (fa == NULL || ff == NULL)
    {
        if (fa) fclose(fa);
        if (ff) fclose(ff);
        return 0;
    }

    writeCampaignHeader(fa, c);
    writeCampaignHeader(ff, c);
    fprintf(fa, "foret;arbre;rameaux;hauteur;cime;extension;tronque;feuilles\n");
    fprintf(ff, "foret;rameaux;cime_moy;extension_moy\n");

    for (int r = 0; r < c.R; r++)
    {
        t_foret f = createForest(c.K, c.E, H_MAX, c.A, P_MAX);

        plantForest(&f, c.graine + r, c.identique);
        simulateForest(&f, c.S);
        writeForestMeasures(fa, ff, &f, r);
        if (c.sauver)
        {
            snprintf(nom, sizeof nom, "%s_foret_%d.txt", c.sortie, r);
            ok = saveForest(&f, nom) && ok;
        }
        freeForest(&f);
    }

    fclose(fa);
    fclose(ff);
    printf("Duree : %.2f s\n", (double) (clock() - debut) / CLOCKS_PER_SEC);

    return ok;
}
