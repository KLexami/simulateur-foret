/*
 * croissance.c
 * Tirages au hasard, essences, et pousse d'un arbre seul en pleine lumière.
 */

/* === Inclusions === */

#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "croissance.h"
#include "alea.h"

/* === Constantes === */

#define POURCENT 100.0

/* Niveaux de lumière, et probabilité qu'un bourgeon pousse à chacun de ces niveaux. */
#define SEUIL_LUMIERE_FORTE 0.7
#define SEUIL_LUMIERE_MOYENNE 0.4
#define SEUIL_LUMIERE_FAIBLE 0.15
#define PROBA_POUSSE_STANDARD 95
#define PROBA_POUSSE_LUMIERE_MOYENNE 70
#define PROBA_POUSSE_LUMIERE_FAIBLE 40
#define PROBA_POUSSE_DORMANCE 0

/* Un rameau latéral part à gauche ou à droite de son père. */
#define NB_COTES 2
#define GAUCHE 0

#define NB_ELEMENTS(tableau) ((int) (sizeof(tableau) / sizeof((tableau)[0])))

/* === Variables === */

/* Nombre de rameaux d'un bourgeon qui pousse : la case i donne la probabilité d'en avoir i + 1. */
static const float FILS_STANDARD[NB_FILS_MAX] = {70, 25, 5};
static const float FILS_LUMIERE_MOYENNE[] = {85, 15};
static const float FILS_LUMIERE_FAIBLE[] = {100};

/* === Prototypes locaux === */

static t_essence createSpecies(const char *nom);
static int isOnTrunk(t_arbre *arbre, t_rameau *bourgeon);
static float attractDirection(float direction, const t_essence *essence);
static float clampDirection(float direction, double limite);
static float limitToGround(t_rameau *bourgeon, float direction, float longueur);

/* === Fonctions locales === */

/* une essence aux règles standard, que chaque essence ajuste ensuite */
static t_essence createSpecies(const char *nom)
{
    t_essence essence;

    strncpy(essence.nom, nom, LONGUEUR_NOM_ESSENCE - 1);
    essence.nom[LONGUEUR_NOM_ESSENCE - 1] = '\0';
    essence.proba_pousse = PROBA_POUSSE_STANDARD;
    for (int i = 0; i < NB_FILS_MAX; i++)
    {
        essence.proba_fils[i] = FILS_STANDARD[i];
    }
    essence.ecart_prolongement = 10;
    essence.angle_min = 30;
    essence.angle_max = 60;
    essence.longueur_min = 0.7;
    essence.longueur_max = 1.3;
    essence.direction_limite = 80;
    essence.direction_cible = 0;
    essence.attirance = 0;

    return essence;
}

/* 1 si le bourgeon est sur le tronc, c'est-à-dire sur la chaîne des premiers fils qui part du pied */
static int isOnTrunk(t_arbre *arbre, t_rameau *bourgeon)
{
    t_rameau *rameau = arbre->pied;

    while (rameau != bourgeon && rameau->nb_fils > 0)
    {
        rameau = rameau->fils[0];
    }

    return rameau == bourgeon;
}

/*
 * Rapproche la direction de la direction cible de l'essence, du côté où le rameau penche.
 * On travaille sur l'écart à la verticale, compté positivement, puis on remet le signe.
 */
static float attractDirection(float direction, const t_essence *essence)
{
    float signe = (direction < 0) ? -1.0f : 1.0f;
    double ecart = signe * direction;

    ecart = ecart + essence->attirance * (essence->direction_cible - ecart);

    return (float) (signe * ecart);
}

static float clampDirection(float direction, double limite)
{
    if (direction < -limite)
    {
        return (float) -limite;
    }
    if (direction > limite)
    {
        return (float) limite;
    }
    return direction;
}

/* Raccourcit un rameau qui traverserait le sol pour qu'il s'arrête dessus (cela n'arrive que s'il descend). */
static float limitToGround(t_rameau *bourgeon, float direction, float longueur)
{
    float cosinus = (float) cos(direction * PI / DEGRES_PAR_DEMI_TOUR);

    if (bourgeon->y + longueur * cosinus < 0)
    {
        return -bourgeon->y / cosinus;
    }
    return longueur;
}

/* === Tirages === */

/* On compare un seul tirage aux pourcentages cumulés ; s'il ne tombe dans aucune tranche avant, c'est la dernière. */
int drawFromTable(const float pourcentages[], int nb_tranches)
{
    double tirage = randomReal();
    float cumul = 0;

    for (int i = 0; i < nb_tranches - 1; i++)
    {
        cumul += pourcentages[i];
        if (tirage < cumul / POURCENT)
        {
            return i;
        }
    }

    return nb_tranches - 1;
}

int canGrow(float probabilite)
{
    return randomReal() < probabilite / POURCENT;
}

/*
 * En dormance, le bourgeon ne pousse jamais, mais on tire quand même :
 * la suite des tirages ne dépend pas de la lumière.
 */
int canGrowInLight(double lumiere)
{
    float probabilite = PROBA_POUSSE_DORMANCE;

    if (lumiere >= SEUIL_LUMIERE_FORTE)
    {
        probabilite = PROBA_POUSSE_STANDARD;
    }
    else if (lumiere >= SEUIL_LUMIERE_MOYENNE)
    {
        probabilite = PROBA_POUSSE_LUMIERE_MOYENNE;
    }
    else if (lumiere >= SEUIL_LUMIERE_FAIBLE)
    {
        probabilite = PROBA_POUSSE_LUMIERE_FAIBLE;
    }

    return canGrow(probabilite);
}

int howManyBranchesInLight(double lumiere)
{
    if (lumiere >= SEUIL_LUMIERE_FORTE)
    {
        return drawFromTable(FILS_STANDARD, NB_ELEMENTS(FILS_STANDARD)) + 1;
    }
    if (lumiere >= SEUIL_LUMIERE_MOYENNE)
    {
        return drawFromTable(FILS_LUMIERE_MOYENNE, NB_ELEMENTS(FILS_LUMIERE_MOYENNE)) + 1;
    }
    return drawFromTable(FILS_LUMIERE_FAIBLE, NB_ELEMENTS(FILS_LUMIERE_FAIBLE)) + 1;
}

/* === Essences === */

t_essence createStandard(void)
{
    return createSpecies("standard");
}

/*
 * Les rameaux latéraux, courts, presque parallèles au tronc et vite redressés,
 * deviennent autant de tiges verticales.
 */
t_essence createCypress(void)
{
    t_essence cypres = createSpecies("cypres");

    cypres.proba_fils[0] = 55;
    cypres.proba_fils[1] = 40;
    cypres.proba_fils[2] = 5;
    cypres.ecart_prolongement = 3;
    cypres.angle_min = 10;
    cypres.angle_max = 20;
    cypres.longueur_min = 0.5;
    cypres.longueur_max = 0.9;
    cypres.direction_limite = 20;
    cypres.direction_cible = 0;
    cypres.attirance = 0.6;

    return cypres;
}

/*
 * Des rameaux longs, attirés vers le bas : ils s'écartent de la verticale à chaque génération,
 * jusqu'à retomber.
 */
t_essence createWeepingWillow(void)
{
    t_essence saule = createSpecies("saule_pleureur");

    saule.proba_fils[0] = 60;
    saule.proba_fils[1] = 32;
    saule.proba_fils[2] = 8;
    saule.ecart_prolongement = 6;
    saule.angle_min = 25;
    saule.angle_max = 50;
    saule.longueur_min = 1.0;
    saule.longueur_max = 1.8;
    saule.direction_limite = 165;
    saule.direction_cible = 180;
    saule.attirance = 0.12;

    return saule;
}

/*
 * Une flèche bien verticale, et des branches presque perpendiculaires, ramenées à l'horizontale :
 * des étages plats.
 */
t_essence createCedar(void)
{
    t_essence cedre = createSpecies("cedre");

    cedre.proba_fils[0] = 55;
    cedre.proba_fils[1] = 35;
    cedre.proba_fils[2] = 10;
    cedre.ecart_prolongement = 3;
    cedre.angle_min = 70;
    cedre.angle_max = 90;
    cedre.longueur_min = 0.6;
    cedre.longueur_max = 1.2;
    cedre.direction_limite = 95;
    cedre.direction_cible = 90;
    cedre.attirance = 0.85;

    return cedre;
}

int findSpecies(const char *nom, t_essence *p_essence)
{
    t_essence essences[] = {createStandard(), createCypress(), createWeepingWillow(), createCedar()};

    for (int i = 0; i < NB_ELEMENTS(essences); i++)
    {
        if (strcmp(essences[i].nom, nom) == 0)
        {
            *p_essence = essences[i];
            return 1;
        }
    }

    return 0;
}

/* === Pousse === */

/*
 * On ne cherche si le bourgeon est sur le tronc que si l'essence a une attirance :
 * sans attirance, la flèche n'a rien de particulier.
 */
void growBud(t_arbre *arbre, t_rameau *bourgeon, int nb_fils, int saison,
             const t_essence *essence, double facteur_longueur)
{
    int prolonge_la_fleche = (essence->attirance != 0) && isOnTrunk(arbre, bourgeon);

    bourgeon->fils = malloc(nb_fils * sizeof(t_rameau *));
    if (bourgeon->fils == NULL)
    {
        perror("growBud");
        exit(EXIT_FAILURE);
    }
    bourgeon->nb_fils = 0;

    for (int i = 0; i < nb_fils; i++)
    {
        int est_prolongement = (i == 0);
        float direction;
        float longueur;

        if (est_prolongement)
        {
            direction = bourgeon->direction
                        + randomBetween(-essence->ecart_prolongement, essence->ecart_prolongement);
        }
        else
        {
            int cote = randomInt(NB_COTES);
            double angle = randomBetween(essence->angle_min, essence->angle_max);

            direction = (cote == GAUCHE) ? bourgeon->direction - angle : bourgeon->direction + angle;
        }
        longueur = facteur_longueur * randomBetween(essence->longueur_min, essence->longueur_max);

        if (essence->attirance != 0 && !(est_prolongement && prolonge_la_fleche))
        {
            direction = attractDirection(direction, essence);
        }
        direction = clampDirection(direction, essence->direction_limite);
        longueur = limitToGround(bourgeon, direction, longueur);

        bourgeon->fils[i] = growBranch(arbre, bourgeon, saison, direction, longueur);
        bourgeon->nb_fils++;
    }
}

/*
 * Parcours en largeur, saison par saison. Pendant une saison, chaque bourgeon de la saison est retiré de la file :
 * posé au sol, il n'en sort plus ; s'il ne pousse pas, il reste bourgeon pour la saison suivante ;
 * s'il pousse, ce sont ses nouveaux rameaux qui pourront pousser à la saison suivante.
 */
void growTree(t_arbre *arbre, int nb_saisons, const t_essence *essence)
{
    t_file bourgeons = createEmptyQueue();

    enqueue(&bourgeons, arbre->pied);
    for (int saison = 1; saison <= nb_saisons && !isEmptyQueue(bourgeons); saison++)
    {
        t_file bourgeons_suivants = createEmptyQueue();

        while (!isEmptyQueue(bourgeons))
        {
            t_rameau *bourgeon = dequeue(&bourgeons);
            int nb_fils;

            if (bourgeon->y < ALTITUDE_SOL)
            {
                continue;
            }
            if (!canGrow(essence->proba_pousse))
            {
                enqueue(&bourgeons_suivants, bourgeon);
                continue;
            }

            nb_fils = drawFromTable(essence->proba_fils, NB_FILS_MAX) + 1;
            growBud(arbre, bourgeon, nb_fils, saison, essence, PLEINE_LUMIERE);
            for (int i = 0; i < bourgeon->nb_fils; i++)
            {
                enqueue(&bourgeons_suivants, bourgeon->fils[i]);
            }
        }
        bourgeons = bourgeons_suivants;
    }
    clearQueue(&bourgeons);
}
