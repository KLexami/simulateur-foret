/* croissance.c : les tirages au hasard, les essences et la pousse d'un arbre seul en pleine lumière */

/* ---------------------------------------------------------------- inclusions */

#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "croissance.h"
#include "alea.h"

/* ---------------------------------------------------------------- constantes locales */

#define NB_ESSENCES 4

/* ---------------------------------------------------------------- prototypes locaux */

static t_essence createSpecies(const char *nom);
static int isOnTrunk(t_arbre *a, t_rameau *b);
static float attractDirection(float dir, const t_essence *e);
static float clampDirection(float dir, double limite);
static float limitToGround(t_rameau *b, float dir, float longueur);

/* ---------------------------------------------------------------- fonctions locales */

/* une essence aux règles standard, que chaque essence modifie ensuite */
static t_essence createSpecies(const char *nom)
{
    t_essence e;

    strncpy(e.nom, nom, LONGUEUR_NOM_ESSENCE - 1);
    e.nom[LONGUEUR_NOM_ESSENCE - 1] = '\0';
    e.p_pousse = 95;
    e.p_fils[0] = 70;
    e.p_fils[1] = 25;
    e.p_fils[2] = 5;
    e.ecart_prolongement = 10;
    e.angle_min = 30;
    e.angle_max = 60;
    e.longueur_min = 0.7;
    e.longueur_max = 1.3;
    e.dir_limite = 80;
    e.dir_cible = 0;
    e.attirance = 0;

    return e;
}

/* 1 si b est sur le tronc, la chaîne des prolongements (1ers fils) qui part du pied */
static int isOnTrunk(t_arbre *a, t_rameau *b)
{
    t_rameau *r = a->pied;

    while (r != b && r->nb_fils > 0)
    {
        r = r->p_fils[0];
    }

    return r == b;
}

/* rapproche dir de la direction cible, du côté où le rameau penche ;
   ecart est l'écart à la verticale, compté positivement */
static float attractDirection(float dir, const t_essence *e)
{
    float signe = (dir < 0) ? -1.0f : 1.0f;
    double ecart = signe * dir;

    ecart = ecart + e->attirance * (e->dir_cible - ecart);

    return (float) (signe * ecart);
}

/* ramène dir dans [-limite ; limite] */
static float clampDirection(float dir, double limite)
{
    float res = dir;

    if (res < -limite)
    {
        res = (float) -limite;
    }
    else if (res > limite)
    {
        res = (float) limite;
    }

    return res;
}

/* raccourcit le rameau qui part de b dans la direction dir pour qu'il s'arrête au sol au lieu de le traverser
   (cela n'arrive que si c, le cosinus de la direction, est négatif : le rameau descend) */
static float limitToGround(t_rameau *b, float dir, float longueur)
{
    float res = longueur;
    float c = (float) cos(dir * PI / 180);

    if (b->y + res * c < 0)
    {
        res = -b->y / c;
    }

    return res;
}

/* ---------------------------------------------------------------- tirages */

/* un seul tirage u, comparé aux pourcentages cumulés ; si u ne tombe dans aucune des n - 1 premières tranches,
   c'est la dernière */
int drawFromTable(const float pourcentages[], int n)
{
    int res = n - 1;
    float cumul = 0;
    double u = randomReal();

    for (int i = 0; i < n - 1 && res == n - 1; i++)
    {
        cumul += pourcentages[i];
        if (u < cumul / 100.0)
        {
            res = i;
        }
    }

    return res;
}

int canGrow(float probabilite)
{
    return randomReal() < probabilite / 100.0;
}

/* sous 0,15, le bourgeon est en dormance (probabilité 0), mais le tirage est fait quand même :
   la suite des nombres tirés ne dépend pas de la lumière */
int canGrowInLight(double lumiere)
{
    float probabilite = 0;

    if (lumiere >= 0.7)
    {
        probabilite = 95;
    }
    else if (lumiere >= 0.4)
    {
        probabilite = 70;
    }
    else if (lumiere >= 0.15)
    {
        probabilite = 40;
    }

    return canGrow(probabilite);
}

int howManyBranchesInLight(double lumiere)
{
    /* une table par niveau de lumière : la tranche tirée + 1 donne le nombre de rameaux */
    float pleine[3] = {70, 25, 5};
    float moyenne[2] = {85, 15};
    float faible[1] = {100};

    if (lumiere >= 0.7)
    {
        return drawFromTable(pleine, 3) + 1;
    }
    if (lumiere >= 0.4)
    {
        return drawFromTable(moyenne, 2) + 1;
    }
    return drawFromTable(faible, 1) + 1;
}

/* ---------------------------------------------------------------- essences */

t_essence createStandard(void)
{
    return createSpecies("standard");
}

t_essence createCypress(void)
{
    t_essence e = createSpecies("cypres");

    /* beaucoup de pousses vers le haut : les rameaux latéraux, vite redressés, deviennent des tiges verticales */
    e.p_fils[0] = 55;
    e.p_fils[1] = 40;
    e.p_fils[2] = 5;
    /* rameaux latéraux presque parallèles au tronc, courts : un feuillage serré */
    e.ecart_prolongement = 3;
    e.angle_min = 10;
    e.angle_max = 20;
    e.longueur_min = 0.5;
    e.longueur_max = 0.9;
    /* forte attirance vers la verticale, jamais plus de 20° d'écart */
    e.dir_limite = 20;
    e.dir_cible = 0;
    e.attirance = 0.6;

    return e;
}

t_essence createWeepingWillow(void)
{
    t_essence e = createSpecies("saule_pleureur");

    e.p_fils[0] = 60;
    e.p_fils[1] = 32;
    e.p_fils[2] = 8;
    e.ecart_prolongement = 6;
    e.angle_min = 25;
    e.angle_max = 50;
    /* rameaux longs, attirés vers le bas : ils s'écartent de la verticale jusqu'à retomber, sans dépasser 165° */
    e.longueur_min = 1.0;
    e.longueur_max = 1.8;
    e.dir_limite = 165;
    e.dir_cible = 180;
    e.attirance = 0.12;

    return e;
}

t_essence createCedar(void)
{
    t_essence e = createSpecies("cedre");

    e.p_fils[0] = 55;
    e.p_fils[1] = 35;
    e.p_fils[2] = 10;
    /* une flèche bien verticale, des rameaux latéraux presque perpendiculaires */
    e.ecart_prolongement = 3;
    e.angle_min = 70;
    e.angle_max = 90;
    e.longueur_min = 0.6;
    e.longueur_max = 1.2;
    /* branches fortement ramenées à l'horizontale : des étages plats, à peine retombants */
    e.dir_limite = 95;
    e.dir_cible = 90;
    e.attirance = 0.85;

    return e;
}

int findSpecies(const char *nom, t_essence *p_e)
{
    t_essence essences[NB_ESSENCES] = {createStandard(), createCypress(), createWeepingWillow(), createCedar()};

    for (int i = 0; i < NB_ESSENCES; i++)
    {
        if (strcmp(essences[i].nom, nom) == 0)
        {
            *p_e = essences[i];
            return 1;
        }
    }

    return 0;
}

/* ---------------------------------------------------------------- pousse */

/* le rameau k = 0 est le prolongement de b ; les autres sont latéraux, à gauche (cote 0) ou à droite (cote 1).
   fleche vaut 1 si le prolongement de b est la flèche, qui n'est pas soumise à la tendance de l'essence ;
   la question ne se pose que si l'essence a une attirance. */
void growBud(t_arbre *a, t_rameau *b, int n, int saison, const t_essence *e, double facteur_longueur)
{
    int fleche = (e->attirance != 0) && isOnTrunk(a, b);

    b->p_fils = malloc(n * sizeof(t_rameau *));
    if (b->p_fils == NULL)
    {
        perror("growBud");
        exit(EXIT_FAILURE);
    }
    b->nb_fils = 0;

    for (int k = 0; k < n; k++)
    {
        float dir, longueur;

        if (k == 0)
        {
            dir = b->dir + randomBetween(-e->ecart_prolongement, e->ecart_prolongement);
        }
        else
        {
            int cote = randomInt(2);
            double angle = randomBetween(e->angle_min, e->angle_max);

            dir = (cote == 0) ? b->dir - angle : b->dir + angle;
        }
        longueur = facteur_longueur * randomBetween(e->longueur_min, e->longueur_max);

        if (e->attirance != 0 && !(k == 0 && fleche))
        {
            dir = attractDirection(dir, e);
        }
        dir = clampDirection(dir, e->dir_limite);
        longueur = limitToGround(b, dir, longueur);

        b->p_fils[k] = growBranch(a, b, saison, dir, longueur);
        b->nb_fils++;
    }
}

/* F contient les bourgeons de la saison en cours, G ceux de la saison suivante. Chaque bourgeon de F :
   posé au sol, il quitte la file ; s'il ne pousse pas, il reste bourgeon et passe dans G ;
   s'il pousse, ses nouveaux rameaux passent dans G. */
void growTree(t_arbre *a, int nbSaisons, const t_essence *e)
{
    t_queue F = createEmptyQueue();

    enqueue(&F, a->pied);
    for (int s = 1; s <= nbSaisons && !isEmptyQueue(F); s++)
    {
        t_queue G = createEmptyQueue();

        while (!isEmptyQueue(F))
        {
            t_rameau *b = dequeue(&F);

            if (b->y < ALTITUDE_SOL)
            {
                continue;
            }
            if (!canGrow(e->p_pousse))
            {
                enqueue(&G, b);
                continue;
            }
            growBud(a, b, drawFromTable(e->p_fils, NB_FILS_MAX) + 1, s, e, 1.0);
            for (int k = 0; k < b->nb_fils; k++)
            {
                enqueue(&G, b->p_fils[k]);
            }
        }
        F = G;
    }
    clearQueue(&F);
}
