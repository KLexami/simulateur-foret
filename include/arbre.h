/*
 * arbre.h
 * L'arbre : ses rameaux, la file utilisée pour les parcours en largeur, ses mesures et ses fichiers.
 *
 * Un arbre est fait de rameaux. Chaque rameau est un segment qui part de l'extrémité de son père,
 * et on retient la position (x ; y) de son extrémité. Le premier rameau, le pied, part du sol.
 *
 * Dans un fichier, un arbre s'écrit ainsi : « x y » pour l'extrémité du pied, puis une ligne
 * « numéro saison parent direction longueur génération état » par rameau, dans l'ordre d'un parcours en largeur.
 */

#ifndef ARBRE_H
#define ARBRE_H

/* === Inclusions === */

#include <stdio.h>

/* === Constantes === */

#define PI 3.14159265358979
#define DEGRES_PAR_DEMI_TOUR 180
#define NB_FILS_MAX 3

/* === Types === */

/** Un rameau sans fils est un bourgeon : il peut encore pousser. Dès qu'il a un fils, il devient du bois. */
typedef enum e_etat
{
    BOURGEON = 0,
    BOIS = 1
} t_etat;

/**
 * Un rameau, c'est-à-dire un nœud de l'arbre.
 *
 * - numero : rang d'apparition dans l'arbre (0 pour le pied) ;
 * - longueur : longueur du segment ;
 * - x, y : position de l'extrémité (abscisse, altitude) ;
 * - direction : angle en degrés avec la verticale, positif vers la droite ;
 * - saison : saison d'apparition ;
 * - generation : profondeur dans l'arbre (0 pour le pied) ;
 * - etat : BOURGEON ou BOIS ;
 * - nb_fils, fils : nombre de fils (au plus NB_FILS_MAX) et tableau dynamique de ces fils (NULL s'il n'y en a pas).
 */
typedef struct s_rameau
{
    int numero;
    float longueur;
    float x;
    float y;
    float direction;
    int saison;
    int generation;
    t_etat etat;
    unsigned char nb_fils;
    struct s_rameau **fils;
} t_rameau;

/** Un arbre : son pied (la racine) et son nombre de rameaux. */
typedef struct s_arbre
{
    t_rameau *pied;
    int nb_rameaux;
} t_arbre;

/** Une cellule de file : un rameau et la cellule qui le suit. */
typedef struct s_cellule
{
    t_rameau *rameau;
    struct s_cellule *suivante;
} t_cellule;

/** Une file de rameaux : on ajoute en queue et on retire en tête. */
typedef struct s_file
{
    t_cellule *tete;
    t_cellule *queue;
} t_file;

/* === Construction === */

/**
 * @brief Alloue un bourgeon sans fils. Le programme s'arrête si l'allocation échoue.
 * @return le rameau créé
 */
t_rameau *createBranch(float x, float y, float direction, float longueur, int saison, int generation, int numero);

/**
 * @brief Crée un arbre réduit à son pied : un bourgeon vertical qui monte du sol, de (x ; 0) à (x ; y).
 * @return l'arbre créé
 */
t_arbre createTree(float x, float y);

/**
 * @brief Crée un rameau à l'extrémité de parent ; le parent devient du bois.
 *
 * Le nouveau rameau est de la génération suivante et reçoit le numéro arbre->nb_rameaux.
 * Il n'est pas rangé dans parent->fils : c'est à l'appelant de le faire.
 *
 * @param direction angle en degrés avec la verticale
 * @return le rameau créé
 */
t_rameau *growBranch(t_arbre *arbre, t_rameau *parent, int saison, float direction, float longueur);

/**
 * @brief Libère un sous-arbre : tous ses rameaux et leurs tableaux de fils.
 */
void freeBranches(t_rameau *racine);

/* === File === */

/**
 * @brief Crée une file vide.
 */
t_file createEmptyQueue(void);

/**
 * @return 1 si la file est vide, 0 sinon
 */
int isEmptyQueue(t_file file);

/**
 * @brief Ajoute un rameau en queue de file.
 */
void enqueue(t_file *p_file, t_rameau *rameau);

/**
 * @brief Retire le rameau de tête et libère sa cellule.
 * @return le rameau retiré, ou NULL si la file est vide
 */
t_rameau *dequeue(t_file *p_file);

/**
 * @brief Vide la file en libérant ses cellules. Les rameaux, eux, ne sont pas libérés.
 */
void clearQueue(t_file *p_file);

/* === Mesures d'un sous-arbre === */

/**
 * @return le nombre de rameaux du sous-arbre, racine comprise
 */
int countBranches(t_rameau *racine);

/**
 * @return le nombre de feuilles du sous-arbre, c'est-à-dire de rameaux sans fils
 */
int countLeaves(t_rameau *racine);

/**
 * @return la plus grande génération d'un rameau du sous-arbre
 */
int computeHeight(t_rameau *racine);

/**
 * @return la plus grande altitude d'une extrémité du sous-arbre
 */
float computeTop(t_rameau *racine);

/**
 * @brief Calcule la plus petite et la plus grande abscisse des extrémités du sous-arbre, en un seul parcours.
 */
void computeExtension(t_rameau *racine, float *p_xmin, float *p_xmax);

/* === Fichiers et affichage === */

/**
 * @brief Écrit un arbre dans un fichier déjà ouvert.
 */
void writeTree(FILE *fichier, t_rameau *pied);

/**
 * @brief Écrit un arbre dans un fichier.
 * @return 1 si le fichier a été écrit, 0 s'il n'a pas pu être créé
 */
int saveTree(t_arbre arbre, const char *nom_fichier);

/**
 * @brief Construit l'arbre décrit dans un fichier. Le programme s'arrête si le fichier est absent ou mal formé.
 * @return l'arbre lu
 */
t_arbre readTree(const char *nom_fichier);

/**
 * @brief Affiche tous les rameaux d'un arbre, dans l'ordre de leurs numéros.
 */
void displayTree(t_arbre arbre);

#endif
