/*
 * croissance.h
 * La pousse : tirages au hasard, essences, et pousse d'un arbre seul en pleine lumière.
 *
 * Une essence regroupe les règles de pousse d'un arbre. Les règles standard sont celles du projet :
 * un bourgeon pousse dans 95 % des cas et donne 1, 2 ou 3 rameaux (70 / 25 / 5 %). Le premier prolonge
 * son père à plus ou moins 10°, les autres partent à gauche ou à droite, entre 30° et 60°. Un rameau mesure
 * entre 0,7 et 1,3, et sa direction reste dans [-80° ; 80°].
 *
 * Dans une forêt, c'est la lumière reçue par un bourgeon qui décide s'il pousse et combien de rameaux il donne.
 * En pleine lumière, il suit les règles standard.
 */

#ifndef CROISSANCE_H
#define CROISSANCE_H

/* === Inclusions === */

#include "arbre.h"

/* === Constantes === */

#define LONGUEUR_NOM_ESSENCE 32
#define PLEINE_LUMIERE 1.0

/* Un rameau dont l'extrémité est plus basse que cette altitude est posé au sol et ne pousse plus. */
#define ALTITUDE_SOL 0.001

/* === Types === */

/**
 * Les règles de pousse d'une essence. Les probabilités sont en %, les angles en degrés (0 = vertical).
 *
 * - nom : nom de l'essence, tel qu'on le tape en ligne de commande ;
 * - proba_pousse : probabilité qu'un bourgeon pousse pendant une saison ;
 * - proba_fils[i] : probabilité qu'un bourgeon qui pousse donne i + 1 rameaux (leur somme vaut 100) ;
 * - ecart_prolongement : le prolongement suit la direction de son père, à plus ou moins cet écart ;
 * - angle_min, angle_max : angle entre un rameau latéral et son père ;
 * - longueur_min, longueur_max : longueur d'un rameau ;
 * - direction_limite : la direction d'un rameau reste dans [-direction_limite ; direction_limite] ;
 * - direction_cible : direction vers laquelle les rameaux sont attirés (0 vers le haut, 90 à l'horizontale,
 *   180 vers le bas) ;
 * - attirance : part de l'écart à direction_cible rattrapée à chaque rameau (0 : pas d'attirance).
 */
typedef struct s_essence
{
    char nom[LONGUEUR_NOM_ESSENCE];
    float proba_pousse;
    float proba_fils[NB_FILS_MAX];
    double ecart_prolongement;
    double angle_min;
    double angle_max;
    double longueur_min;
    double longueur_max;
    double direction_limite;
    double direction_cible;
    double attirance;
} t_essence;

/* === Tirages === */

/**
 * @brief Tire une tranche dans une table de pourcentages, avec un seul tirage.
 * @param pourcentages pourcentage de chaque tranche (leur somme vaut 100)
 * @param nb_tranches nombre de tranches
 * @return le numéro de la tranche tirée, de 0 à nb_tranches - 1
 */
int drawFromTable(const float pourcentages[], int nb_tranches);

/**
 * @param probabilite probabilité en %
 * @return 1 avec cette probabilité, 0 sinon
 */
int canGrow(float probabilite);

/**
 * @brief Tire au hasard si un bourgeon pousse, selon la lumière qu'il reçoit :
 *        95 % en lumière forte (au moins 0,7), 70 % en lumière moyenne (au moins 0,4),
 *        40 % en lumière faible (au moins 0,15), jamais en dessous.
 * @return 1 si le bourgeon pousse, 0 sinon
 */
int canGrowInLight(double lumiere);

/**
 * @brief Tire le nombre de rameaux d'un bourgeon qui pousse, selon la lumière qu'il reçoit :
 *        1, 2 ou 3 (70 / 25 / 5 %) en lumière forte, 1 ou 2 (85 / 15 %) en lumière moyenne, toujours 1 sinon.
 */
int howManyBranchesInLight(double lumiere);

/* === Essences === */

/**
 * @return l'essence qui suit les règles standard du projet
 */
t_essence createStandard(void);

/**
 * @return le cyprès : une colonne étroite
 */
t_essence createCypress(void);

/**
 * @return le saule pleureur : de longs rameaux qui retombent
 */
t_essence createWeepingWillow(void);

/**
 * @return le cèdre : une flèche verticale et des étages de branches horizontales
 */
t_essence createCedar(void);

/**
 * @brief Cherche une essence par son nom : standard, cypres, saule_pleureur ou cedre.
 * @param p_essence reçoit l'essence trouvée
 * @return 1 si l'essence existe, 0 sinon
 */
int findSpecies(const char *nom, t_essence *p_essence);

/* === Pousse === */

/**
 * @brief Fait pousser nb_fils rameaux à l'extrémité d'un bourgeon, avec la géométrie de l'essence.
 *
 * Le premier rameau prolonge le bourgeon, les autres partent sur les côtés. Chaque rameau, sauf la flèche
 * (le prolongement du tronc), est attiré vers la direction cible de l'essence ; sa direction est ensuite
 * limitée, et un rameau qui descend s'arrête au sol.
 *
 * @param facteur_longueur multiplie la longueur tirée (1 en pleine lumière)
 */
void growBud(t_arbre *arbre, t_rameau *bourgeon, int nb_fils, int saison,
             const t_essence *essence, double facteur_longueur);

/**
 * @brief Fait pousser un arbre seul, en pleine lumière, pendant nb_saisons saisons, selon les règles de l'essence.
 */
void growTree(t_arbre *arbre, int nb_saisons, const t_essence *essence);

#endif
