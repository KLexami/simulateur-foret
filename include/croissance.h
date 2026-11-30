/**
 * @file croissance.h
 * @brief La pousse : les tirages au hasard, les essences et la pousse d'un arbre seul en pleine lumière.
 *
 * Une essence regroupe les règles de pousse d'un arbre. L'essence standard reprend les règles du projet :
 * un bourgeon pousse dans 95 % des cas et donne 1, 2 ou 3 rameaux (70 / 25 / 5 %) ; le 1er prolonge son père
 * à ± 10°, les autres partent à gauche ou à droite à 30° à 60° ; longueur entre 0,7 et 1,3 ; direction
 * ramenée dans [-80° ; 80°]. Dans la forêt, la lumière remplace les probabilités de l'essence (foret.h).
 *
 * Constantes :
 * - LONGUEUR_NOM_ESSENCE : longueur maximale du nom d'une essence, '\0' compris ;
 * - ALTITUDE_SOL : en dessous de cette altitude, un rameau est posé au sol et ne pousse plus.
 */

#ifndef CROISSANCE_H
#define CROISSANCE_H

/* ---------------------------------------------------------------- inclusions */

#include "arbre.h"

/* ---------------------------------------------------------------- constantes */

#define LONGUEUR_NOM_ESSENCE 32
#define ALTITUDE_SOL 0.001

/* ---------------------------------------------------------------- types */

/**
 * @brief les règles de pousse d'une essence ; probabilités en %, angles en degrés (0 = vertical)
 *
 * - nom : nom de l'essence, tel qu'on le tape en ligne de commande ;
 * - p_pousse : probabilité qu'un bourgeon pousse pendant une saison ;
 * - p_fils[i] : probabilité d'avoir i + 1 rameaux (la somme vaut 100) ;
 * - ecart_prolongement : le prolongement suit son père à ± ecart_prolongement ;
 * - angle_min, angle_max : angle entre un rameau latéral et son père ;
 * - longueur_min, longueur_max : longueur d'un rameau ;
 * - dir_limite : direction ramenée dans [-dir_limite ; dir_limite] ;
 * - dir_cible : direction vers laquelle les rameaux sont attirés (0 vers le haut, 90 à l'horizontale, 180 vers le bas) ;
 * - attirance : part de l'écart à dir_cible rattrapée à chaque rameau (0 : aucune).
 */
typedef struct s_essence
{
    char nom[LONGUEUR_NOM_ESSENCE];
    float p_pousse;
    float p_fils[NB_FILS_MAX];
    double ecart_prolongement;
    double angle_min, angle_max;
    double longueur_min, longueur_max;
    double dir_limite;
    double dir_cible;
    double attirance;
} t_essence;

/* ---------------------------------------------------------------- tirages */

/**
 * @brief tire une tranche dans une table de pourcentages (un seul tirage)
 * @return le numéro de la tranche, de 0 à n - 1
 */
int drawFromTable(const float pourcentages[], int n);

/**
 * @brief 1 avec la probabilité donnée (en %), 0 sinon
 */
int canGrow(float probabilite);

/**
 * @brief un bourgeon pousse-t-il, selon la lumière reçue (95 % si >= 0,7 ; 70 % si >= 0,4 ; 40 % si >= 0,15 ; 0 sinon)
 */
int canGrowInLight(double lumiere);

/**
 * @brief nombre de rameaux selon la lumière : 70 / 25 / 5 % si >= 0,7 ; 85 / 15 % si >= 0,4 ; 1 sinon
 */
int howManyBranchesInLight(double lumiere);

/* ---------------------------------------------------------------- essences */

/**
 * @brief les règles standard du projet
 */
t_essence createStandard(void);

/**
 * @brief le cyprès : une colonne étroite
 */
t_essence createCypress(void);

/**
 * @brief le saule pleureur : des rameaux longs qui retombent
 */
t_essence createWeepingWillow(void);

/**
 * @brief le cèdre : une flèche verticale et des étages de branches horizontales
 */
t_essence createCedar(void);

/**
 * @brief cherche une essence par son nom : standard, cypres, saule_pleureur ou cedre
 * @return 1 si elle existe (*p_e la reçoit), 0 sinon
 */
int findSpecies(const char *nom, t_essence *p_e);

/* ---------------------------------------------------------------- pousse */

/**
 * @brief fait pousser n rameaux à l'extrémité du bourgeon b, avec la géométrie de l'essence e :
 *        le 1er prolonge b, les autres sont latéraux ; chaque rameau, sauf la flèche (prolongement du tronc),
 *        est attiré vers la direction cible ; direction limitée ; un rameau s'arrête au sol
 * @param facteur_longueur multiplie la longueur tirée (1 en pleine lumière)
 */
void growBud(t_arbre *a, t_rameau *b, int n, int saison, const t_essence *e, double facteur_longueur);

/**
 * @brief fait pousser un arbre seul, en pleine lumière, pendant nbSaisons saisons, selon l'essence e
 *        (parcours en largeur saison par saison ; un bourgeon posé au sol ne pousse plus)
 */
void growTree(t_arbre *a, int nbSaisons, const t_essence *e);

#endif
