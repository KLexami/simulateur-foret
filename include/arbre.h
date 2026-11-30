/**
 * @file arbre.h
 * @brief L'arbre : ses rameaux, la file qui sert aux parcours en largeur, ses mesures et ses fichiers.
 *
 * Un arbre est formé de rameaux. Chaque rameau est un segment qui part de l'extrémité de son père ;
 * on mémorise son extrémité (x ; y). Le premier rameau, le pied, part du sol.
 *
 * Constantes :
 * - PI : pour convertir les degrés en radians ;
 * - NB_FILS_MAX : nombre maximal de fils d'un rameau.
 *
 * Format texte d'un arbre (saveTree, readTree) : « x y » de l'extrémité du pied, puis une ligne
 * « num saison parent dir longueur gen etat » par rameau, dans l'ordre d'un parcours en largeur.
 */

#ifndef ARBRE_H
#define ARBRE_H

/* ---------------------------------------------------------------- inclusions */

#include <stdio.h>

/* ---------------------------------------------------------------- constantes */

#define PI 3.14159265358979
#define NB_FILS_MAX 3

/* ---------------------------------------------------------------- types */

/**
 * @brief état d'un rameau : BOURGEON s'il n'a pas de fils (il peut encore pousser), BOIS sinon
 */
typedef enum e_etat
{
    BOURGEON = 0,
    BOIS = 1
} t_etat;

/**
 * @brief un rameau (nœud de l'arbre)
 *
 * - num : numéro, dans l'ordre d'apparition (0 pour le pied) ;
 * - longueur : longueur du segment ;
 * - x, y : extrémité du segment (position horizontale, altitude) ;
 * - dir : direction en degrés (0 = vertical, positif vers la droite) ;
 * - saison : saison d'apparition ;
 * - gen : génération, c'est-à-dire profondeur dans l'arbre (0 pour le pied) ;
 * - etat : BOURGEON ou BOIS ;
 * - nb_fils : nombre de fils, de 0 à NB_FILS_MAX ;
 * - p_fils : tableau dynamique de nb_fils fils (NULL si aucun).
 */
typedef struct s_rameau
{
    int num;
    float longueur;
    float x;
    float y;
    float dir;
    int saison;
    int gen;
    t_etat etat;
    unsigned char nb_fils;
    struct s_rameau **p_fils;
} t_rameau;

/**
 * @brief un arbre : son pied (la racine) et son nombre de rameaux
 */
typedef struct s_arbre
{
    t_rameau *pied;
    int nb_rameaux;
} t_arbre;

/**
 * @brief une cellule de file : le rameau qu'elle contient et la cellule suivante, vers la queue
 */
typedef struct s_qcell
{
    t_rameau *data;
    struct s_qcell *next;
} t_qcell;

/**
 * @brief une file de rameaux : on enfile côté tail (dernière cellule entrée), on défile côté head
 *        (prochaine cellule à sortir)
 */
typedef struct s_queue
{
    t_qcell *head;
    t_qcell *tail;
} t_queue;

/* ---------------------------------------------------------------- construction */

/**
 * @brief alloue un rameau à l'état de bourgeon, sans fils ; arrête le programme si l'allocation échoue
 */
t_rameau *createBranch(float x, float y, float dir, float longueur, int saison, int gen, int num);

/**
 * @brief crée un arbre réduit à son pied : un bourgeon vertical qui part du sol, en (x ; 0), jusqu'à (x ; y)
 */
t_arbre createTree(float x, float y);

/**
 * @brief crée un rameau à l'extrémité de parent (génération + 1, numéro a->nb_rameaux) ; le parent devient du bois.
 *        Le rameau n'est pas rangé dans parent->p_fils : c'est à l'appelant de le faire.
 * @param dir direction en degrés ; longueur longueur du segment
 */
t_rameau *growBranch(t_arbre *a, t_rameau *parent, int saison, float dir, float longueur);

/**
 * @brief libère un sous-arbre : tous ses rameaux et leurs tableaux de fils
 */
void freeBranches(t_rameau *r);

/* ---------------------------------------------------------------- file */

/**
 * @brief une file vide
 */
t_queue createEmptyQueue(void);

/**
 * @brief 1 si la file est vide, 0 sinon
 */
int isEmptyQueue(t_queue q);

/**
 * @brief ajoute un rameau en queue de file
 */
void enqueue(t_queue *p_q, t_rameau *r);

/**
 * @brief retire le rameau de tête et libère sa cellule
 * @return le rameau, NULL si la file est vide
 */
t_rameau *dequeue(t_queue *p_q);

/**
 * @brief vide la file en libérant ses cellules (les rameaux ne sont pas libérés)
 */
void clearQueue(t_queue *p_q);

/* ---------------------------------------------------------------- mesures d'un sous-arbre (récursives) */

/**
 * @brief nombre de rameaux du sous-arbre, r compris
 */
int countBranches(t_rameau *r);

/**
 * @brief nombre de rameaux sans fils du sous-arbre
 */
int countBuds(t_rameau *r);

/**
 * @brief plus grande génération d'un rameau du sous-arbre
 */
int computeHeight(t_rameau *r);

/**
 * @brief plus grande altitude d'une extrémité du sous-arbre
 */
float computeTop(t_rameau *r);

/**
 * @brief plus petite et plus grande abscisse d'une extrémité du sous-arbre, en un seul parcours
 */
void computeExtension(t_rameau *r, float *p_xmin, float *p_xmax);

/* ---------------------------------------------------------------- fichiers et affichage */

/**
 * @brief écrit un arbre au format texte dans un fichier déjà ouvert
 */
void writeTree(FILE *f, t_rameau *pied);

/**
 * @brief écrit un arbre au format texte dans un fichier
 * @return 1 si le fichier a été écrit, 0 s'il n'a pas pu être créé
 */
int saveTree(t_arbre a, const char *nom_fichier);

/**
 * @brief construit l'arbre décrit dans un fichier texte (en parcours en largeur) ;
 *        arrête le programme si le fichier est absent ou mal formé
 */
t_arbre readTree(const char *nom_fichier);

/**
 * @brief affiche tous les rameaux d'un arbre, par numéro
 */
void displayTree(t_arbre a);

#endif
