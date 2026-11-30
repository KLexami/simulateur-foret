/*
 * statistiques.h
 * Lire une colonne d'un fichier CSV, la résumer, calculer et dessiner son histogramme.
 *
 * Ce module ne connaît pas les forêts : il marche avec n'importe quel fichier CSV dont les champs sont séparés
 * par des ';'. Les lignes qui commencent par '#' sont ignorées, et la première des autres lignes donne le nom
 * des colonnes.
 */

#ifndef STATISTIQUES_H
#define STATISTIQUES_H

/* === Lecture === */

/**
 * @brief Lit toutes les valeurs d'une colonne.
 * @param p_nb_valeurs reçoit le nombre de valeurs lues
 * @return un tableau dynamique des valeurs, à libérer avec free ; NULL si le fichier ou la colonne n'existe pas
 */
double *readColumn(const char *nom_fichier, const char *colonne, int *p_nb_valeurs);

/* === Indicateurs === */

/**
 * @brief Trie les valeurs dans l'ordre croissant.
 */
void sortValues(double valeurs[], int nb_valeurs);

/**
 * @return la moyenne des valeurs
 */
double computeMean(double valeurs[], int nb_valeurs);

/**
 * @return l'écart-type des valeurs : la racine de la moyenne des carrés des écarts à la moyenne
 */
double computeStdDev(double valeurs[], int nb_valeurs);

/**
 * @return l'asymétrie des valeurs : la moyenne des cubes des écarts à la moyenne, divisée par le cube
 *         de l'écart-type ; 0 si toutes les valeurs sont égales
 */
double computeSkewness(double valeurs[], int nb_valeurs);

/**
 * @return la médiane de valeurs déjà triées
 */
double computeMedian(double triees[], int nb_valeurs);

/**
 * @param quartile 1 pour le premier quartile, 3 pour le troisième
 * @return le quartile de valeurs déjà triées : la valeur de rang ceil(quartile × nb_valeurs / 4),
 *         en numérotant les rangs à partir de 1
 */
double computeQuartile(double triees[], int nb_valeurs, int quartile);

/**
 * @brief Affiche le nombre de valeurs, la moyenne, l'écart-type, le minimum, le maximum, la médiane,
 *        les quartiles et l'asymétrie. Le tableau des valeurs n'est pas modifié.
 */
void displaySummary(double valeurs[], int nb_valeurs);

/* === Histogramme === */

/**
 * @brief Répartit les valeurs en nb_classes classes de même largeur, du minimum au maximum.
 *        Le maximum est compté dans la dernière classe ; si toutes les valeurs sont égales, elles sont
 *        toutes dans la première.
 * @param p_minimum reçoit la borne gauche de la première classe
 * @param p_largeur reçoit la largeur d'une classe
 * @return un tableau dynamique des effectifs des classes, à libérer avec free
 */
int *computeHistogram(double valeurs[], int nb_valeurs, int nb_classes, double *p_minimum, double *p_largeur);

/**
 * @brief Affiche l'histogramme dans la console : pour chaque classe, ses bornes, son effectif et une barre de '#'.
 */
void displayHistogram(int effectifs[], int nb_classes, double minimum, double largeur);

/**
 * @brief Dessine l'histogramme dans un fichier SVG, à ouvrir avec un navigateur.
 */
void histoToSVG(int effectifs[], int nb_classes, double minimum, double largeur,
                const char *titre, const char *nom_fichier);

#endif
