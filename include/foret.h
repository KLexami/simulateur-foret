/*
 * foret.h
 * La forêt : K arbres qui se disputent la lumière, et les campagnes de simulations.
 *
 * La forêt est une grille de K × E colonnes et de nb_rangees rangées, qui fait le tour :
 * la colonne qui suit la dernière est la première. Chaque saison, on calcule la lumière de chaque case
 * de haut en bas : chaque extrémité de rameau arrête une part A de la lumière qui reste pour les cases
 * du dessous. Chaque bourgeon pousse ensuite selon la lumière de sa case.
 *
 * Les lettres K, E, A et S sont celles du sujet : nombre d'arbres, écart entre deux arbres (en colonnes),
 * part de la lumière arrêtée par une extrémité, nombre de saisons.
 */

#ifndef FORET_H
#define FORET_H

/* === Inclusions === */

#include "arbre.h"

/* === Constantes === */

/* Taille des forêts des campagnes. */
#define NB_RANGEES 160
#define RAMEAUX_MAX 20000

/* Un nom de fichier est fait d'un préfixe choisi par l'utilisateur et d'un suffixe ajouté par le programme. */
#define LONGUEUR_PREFIXE 256
#define LONGUEUR_SUFFIXE 32
#define LONGUEUR_NOM_FICHIER (LONGUEUR_PREFIXE + LONGUEUR_SUFFIXE)

/* === Types === */

/**
 * Un arbre de la forêt, avec ses mesures, tenues à jour à chaque nouveau rameau.
 *
 * - arbre : l'arbre lui-même ;
 * - bourgeons : les bourgeons qui pourront pousser à la prochaine saison ;
 * - saison : dernière saison écoulée ;
 * - numero : rang de l'arbre dans la forêt ;
 * - hauteur : plus grande génération d'un rameau ;
 * - cime : plus grande altitude d'une extrémité ;
 * - xmin, xmax : plus petite et plus grande abscisse d'une extrémité ;
 * - nb_feuilles : nombre de rameaux sans fils ;
 * - tronque : 1 si l'arbre a atteint le nombre maximal de rameaux et ne pousse plus, 0 sinon.
 */
typedef struct s_arbre_foret
{
    t_arbre arbre;
    t_file bourgeons;
    int saison;
    int numero;
    int hauteur;
    float cime;
    float xmin;
    float xmax;
    int nb_feuilles;
    int tronque;
} t_arbre_foret;

/**
 * Une forêt.
 *
 * - K, E, A : nombre d'arbres, écart entre deux arbres, part de la lumière arrêtée par une extrémité ;
 * - nb_colonnes, nb_rangees : taille de la grille (nb_colonnes vaut K × E) ;
 * - rameaux_max : nombre de rameaux à partir duquel un arbre ne pousse plus ;
 * - arbres : les K arbres ;
 * - occupation[rangee][colonne] : nombre d'extrémités de rameaux dans la case ;
 * - lumiere[rangee][colonne] : lumière reçue dans la case, entre 0 et 1 ;
 * - saison : nombre de saisons écoulées.
 */
typedef struct s_foret
{
    int K;
    int E;
    double A;
    int nb_colonnes;
    int nb_rangees;
    int rameaux_max;
    t_arbre_foret *arbres;
    int **occupation;
    double **lumiere;
    int saison;
} t_foret;

/**
 * Les réglages d'une campagne : R forêts simulées, dont les mesures sont écrites dans deux fichiers CSV.
 *
 * - K, E, A, S : voir plus haut ;
 * - R : nombre de forêts ; la forêt r utilise la graine graine + r ;
 * - graine : graine de la première forêt ;
 * - identique : 1 pour des pieds tous de même hauteur, 0 pour des hauteurs tirées au hasard ;
 * - sauver : 1 pour écrire aussi chaque forêt dans un fichier texte, 0 sinon ;
 * - prefixe : début du nom des fichiers écrits.
 */
typedef struct s_campagne
{
    int K;
    int E;
    double A;
    int S;
    int R;
    int graine;
    int identique;
    int sauver;
    char prefixe[LONGUEUR_PREFIXE];
} t_campagne;

/* === Grille === */

/**
 * @return la colonne qui contient l'abscisse x, ramenée entre 0 et nb_colonnes - 1 (la forêt fait le tour)
 */
int columnOf(t_foret *foret, float x);

/**
 * @return la rangée qui contient l'altitude y, au plus la dernière rangée
 */
int rowOf(t_foret *foret, float y);

/**
 * @brief Calcule la lumière de chaque case, colonne par colonne, de haut en bas.
 */
void computeLight(t_foret *foret);

/* === Forêt === */

/**
 * @brief Crée une forêt vide : arbres pas encore plantés, aucune extrémité, pleine lumière partout.
 *        La forêt est à libérer avec freeForest.
 */
t_foret createForest(int K, int E, int nb_rangees, double A, int rameaux_max);

/**
 * @brief Plante les K arbres, chacun au milieu de ses E colonnes, et initialise le générateur avec la graine.
 * @param identique 1 pour des pieds tous de hauteur 1, 0 pour des hauteurs tirées entre 0,5 et 1,5
 */
void plantForest(t_foret *foret, int graine, int identique);

/**
 * @brief Fait passer une saison : calcul de la lumière, puis pousse des arbres, l'un après l'autre.
 */
void growForestSeason(t_foret *foret);

/**
 * @brief Fait pousser la forêt pendant S saisons.
 */
void simulateForest(t_foret *foret, int S);

/**
 * @brief Libère les arbres et les grilles de la forêt.
 */
void freeForest(t_foret *foret);

/**
 * @brief Écrit la forêt dans un fichier texte : une ligne
 *        « FORET K E nb_colonnes nb_rangees A rameaux_max saison »,
 *        puis, pour chaque arbre, une ligne « ARBRE numéro tronqué nb_rameaux » suivie de l'arbre (voir writeTree).
 * @return 1 si le fichier a été écrit, 0 sinon
 */
int saveForest(t_foret *foret, const char *nom_fichier);

/* === Campagne === */

/**
 * @return les réglages par défaut, ceux de la forêt du sujet : K = 500, E = 3, A = 0,25, S = 60, une forêt,
 *         graine 1, pieds de hauteurs tirées au hasard, préfixe « analyse/data/foret_base » (le fichier que lit
 *         l'analyse statistique, à lancer depuis la racine du dépôt)
 */
t_campagne createCampaign(void);

/**
 * @brief Simule les R forêts de la campagne. Écrit <prefixe>_arbres.csv (une ligne par arbre) et
 *        <prefixe>_forets.csv (une ligne par forêt), et affiche un résumé de chaque forêt.
 * @return 1 si tout s'est bien passé, 0 si un fichier n'a pas pu être créé
 */
int runCampaign(t_campagne campagne);

#endif
