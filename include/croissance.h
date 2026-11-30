/**
 * @file croissance.h
 * @brief La pousse : les tirages au hasard, les essences et la pousse d'un arbre seul en pleine lumière.
 *
 * Une essence regroupe les règles de pousse d'un arbre. L'essence standard reprend les règles du projet :
 * un bourgeon pousse dans 95 % des cas et donne 1, 2 ou 3 rameaux (70 / 25 / 5 %) ; le 1er prolonge son père
 * à ± 10°, les autres partent à gauche ou à droite à 30° à 60° ; longueur entre 0,7 et 1,3 ; direction
 * ramenée dans [-80° ; 80°]. Dans la forêt, la lumière remplace les probabilités de l'essence (foret.h).
 */

#ifndef CROISSANCE_H
#define CROISSANCE_H

/* ---------------------------------------------------------------- inclusions */

#include "arbre.h"

/* ---------------------------------------------------------------- constantes */

#define LONGUEUR_NOM_ESSENCE 32     /**< longueur maximale du nom d'une essence, '\0' compris */
#define ALTITUDE_SOL 0.001          /**< en dessous, un rameau est posé au sol et ne pousse plus */

/* ---------------------------------------------------------------- types */

/** @brief les règles de pousse d'une essence ; probabilités en %, angles en degrés (0 = vertical) */
typedef struct s_essence
{
    char nom[LONGUEUR_NOM_ESSENCE];     /**< nom, tel qu'on le tape en ligne de commande */
    float p_pousse;                     /**< probabilité qu'un bourgeon pousse pendant une saison */
    float p_fils[NB_FILS_MAX];          /**< p_fils[i] : probabilité d'avoir i + 1 rameaux (somme 100) */
    double ecart_prolongement;          /**< le prolongement suit son père à ± ecart_prolongement */
    double angle_min, angle_max;        /**< angle entre un rameau latéral et son père */
    double longueur_min, longueur_max;  /**< longueur d'un rameau */
    double dir_limite;                  /**< direction ramenée dans [-dir_limite ; dir_limite] */
    double dir_cible;                   /**< direction vers laquelle les rameaux sont attirés (0 haut, 90 horizontal, 180 bas) */
    double attirance;                   /**< part de l'écart à dir_cible rattrapée à chaque rameau (0 : aucune) */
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

t_essence createStandard(void);         /**< les règles du projet */
t_essence createCypress(void);          /**< colonne étroite */
t_essence createWeepingWillow(void);    /**< rameaux longs qui retombent */
t_essence createCedar(void);            /**< flèche verticale, étages de branches horizontales */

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

#endif /* CROISSANCE_H */
