/**
 * @file foret.h
 * @brief La forêt : K arbres en compétition pour la lumière, et les campagnes de simulations.
 *
 * La forêt couvre C = K × E colonnes et HMAX rangées, et fait le tour (la colonne C est la colonne 0).
 * Chaque saison, la lumière de chaque case est calculée de haut en bas : chaque extrémité de rameau d'une case
 * arrête une part A de la lumière des cases du dessous. Chaque bourgeon pousse ensuite selon la lumière de sa case.
 *
 * Constantes :
 * - H_MAX : nombre de rangées d'une forêt de campagne ;
 * - P_MAX : nombre de rameaux au-delà duquel un arbre ne pousse plus ;
 * - LONGUEUR_NOM : longueur maximale d'un préfixe de fichiers.
 */

#ifndef FORET_H
#define FORET_H

/* ---------------------------------------------------------------- inclusions */

#include "arbre.h"

/* ---------------------------------------------------------------- constantes */

#define H_MAX 160
#define P_MAX 20000
#define LONGUEUR_NOM 256

/* ---------------------------------------------------------------- types */

/**
 * @brief un arbre de la forêt : l'arbre, ses bourgeons et ses mesures, tenues à jour à chaque nouveau rameau
 *
 * - arbre : l'arbre ;
 * - bourgeons : bourgeons qui peuvent pousser à la prochaine saison ;
 * - saison : dernière saison écoulée ;
 * - id : numéro de l'arbre dans la forêt ;
 * - hauteur : plus grande génération ;
 * - cime : plus grande altitude d'une extrémité ;
 * - xmin, xmax : plus petite et plus grande abscisse d'une extrémité ;
 * - nb_bourgeons : nombre de rameaux sans fils (les feuilles) ;
 * - tronque : 1 si l'arbre a atteint P_max rameaux et ne pousse plus.
 */
typedef struct s_arbre_foret
{
    t_arbre arbre;
    t_queue bourgeons;
    int saison;
    int id;
    int hauteur;
    float cime;
    float xmin, xmax;
    int nb_bourgeons;
    int tronque;
} t_arbre_foret;

/**
 * @brief une forêt
 *
 * - K, E, C, HMAX : nombre d'arbres, écart entre deux arbres, nombre de colonnes, nombre de rangées ;
 * - A : part de la lumière arrêtée par chaque extrémité ;
 * - P_max : nombre maximal de rameaux d'un arbre ;
 * - arbres : les K arbres ;
 * - occupation[r][c] : nombre d'extrémités de rameaux dans la case (r ; c) ;
 * - lumiere[r][c] : lumière de la case, entre 0 et 1 ;
 * - saison : nombre de saisons écoulées.
 */
typedef struct s_foret
{
    int K, E, C, HMAX;
    double A;
    int P_max;
    t_arbre_foret *arbres;
    int **occupation;
    double **lumiere;
    int saison;
} t_foret;

/**
 * @brief les réglages d'une campagne : R forêts simulées, mesures écrites dans deux fichiers CSV
 *
 * - K, E, S : nombre d'arbres, écart entre deux arbres, nombre de saisons ;
 * - A : part de la lumière arrêtée par chaque extrémité ;
 * - R : nombre de forêts (la forêt r utilise la graine graine + r) ;
 * - graine : graine de la 1re forêt ;
 * - identique : 1 pour des pieds tous de hauteur 1, 0 pour des hauteurs tirées entre 0,5 et 1,5 ;
 * - sauver : 1 pour sauvegarder aussi chaque forêt en texte (<sortie>_foret_<r>.txt) ;
 * - sortie : préfixe des fichiers (_arbres.csv et _forets.csv y sont ajoutés).
 */
typedef struct s_campagne
{
    int K, E, S;
    double A;
    int R;
    int graine;
    int identique;
    int sauver;
    char sortie[LONGUEUR_NOM];
} t_campagne;

/* ---------------------------------------------------------------- grille */

/**
 * @brief colonne de l'abscisse x, ramenée entre 0 et C - 1 (la forêt fait le tour)
 */
int columnOf(t_foret *f, float x);

/**
 * @brief rangée de l'altitude y, au plus HMAX - 1
 */
int rowOf(t_foret *f, float y);

/**
 * @brief calcule la lumière de chaque case, colonne par colonne, de haut en bas
 */
void computeLight(t_foret *f);

/* ---------------------------------------------------------------- forêt */

/**
 * @brief crée une forêt vide : arbres non plantés, occupation à 0, lumière à 1 (à libérer avec freeForest)
 */
t_foret createForest(int K, int E, int HMAX, double A, int P_max);

/**
 * @brief plante les K arbres au milieu de leurs E colonnes, et initialise le générateur avec la graine
 * @param identique 1 pour des pieds de hauteur 1, 0 pour des hauteurs tirées entre 0,5 et 1,5
 */
void plantForest(t_foret *f, int seed, int identique);

/**
 * @brief une saison : calcul de la lumière, puis pousse des arbres un par un
 */
void growForestSeason(t_foret *f);

/**
 * @brief fait pousser la forêt pendant S saisons
 */
void simulateForest(t_foret *f, int S);

/**
 * @brief libère les arbres et les grilles de la forêt
 */
void freeForest(t_foret *f);

/**
 * @brief écrit la forêt dans un fichier texte : « FORET K E C HMAX A P_max saison », puis pour chaque arbre
 *        « ARBRE id tronque nb_rameaux » suivi de l'arbre au format de writeTree
 * @return 1 si le fichier a été écrit, 0 sinon
 */
int saveForest(t_foret *f, const char *nom_fichier);

/* ---------------------------------------------------------------- campagne */

/**
 * @brief réglages par défaut : K 50, E 3, A 0,25, S 120, R 1, graine 1, hauteurs tirées, sortie "campagne"
 */
t_campagne createCampaign(void);

/**
 * @brief simule les R forêts et écrit <sortie>_arbres.csv (une ligne par arbre) et <sortie>_forets.csv
 *        (une ligne par forêt) ; affiche un résumé par forêt et la durée
 * @return 1 si tout s'est bien passé, 0 si un fichier n'a pas pu être créé
 */
int runCampaign(t_campagne c);

#endif
