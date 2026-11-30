/**
 * @file statistiques.h
 * @brief Lire une colonne d'un fichier CSV, la résumer, calculer et dessiner son histogramme.
 *
 * Ce module ne sait rien des forêts : il sert pour n'importe quel fichier CSV
 * (séparateur ';', lignes commençant par '#' ignorées, première ligne restante = en-tête).
 */

#ifndef STATISTIQUES_H
#define STATISTIQUES_H

/* ---------------------------------------------------------------- lecture */

/**
 * @brief lit toutes les valeurs d'une colonne
 * @param p_n reçoit le nombre de valeurs lues
 * @return un tableau dynamique de *p_n valeurs (à libérer avec free) ; NULL si le fichier ou la colonne n'existe pas
 */
double *readColumn(const char *nom_fichier, const char *colonne, int *p_n);

/* ---------------------------------------------------------------- indicateurs */

/**
 * @brief trie les valeurs dans l'ordre croissant
 */
void sortValues(double v[], int n);

/**
 * @brief moyenne des valeurs
 */
double computeMean(double v[], int n);

/**
 * @brief écart-type des valeurs : racine carrée de la moyenne des carrés des écarts à la moyenne (division par n)
 */
double computeStdDev(double v[], int n);

/**
 * @brief asymétrie : moyenne des cubes des écarts à la moyenne, divisée par s³ ; 0 si s = 0
 */
double computeSkewness(double v[], int n);

/**
 * @brief médiane de valeurs triées
 */
double computeMedian(double trie[], int n);

/**
 * @brief quartile q (1 ou 3) de valeurs triées : la valeur de rang ceil(q n / 4), rangs numérotés à partir de 1
 */
double computeQuartile(double trie[], int n, int q);

/**
 * @brief affiche nombre, moyenne, écart-type, minimum, maximum, médiane, quartiles et asymétrie (v n'est pas modifié)
 */
void displaySummary(double v[], int n);

/* ---------------------------------------------------------------- histogramme */

/**
 * @brief histogramme en nb_classes classes de même largeur, du minimum au maximum
 *        (le maximum est dans la dernière classe ; tout dans la classe 0 si les valeurs sont égales)
 * @param p_min reçoit la borne gauche de la première classe ; p_largeur la largeur d'une classe
 * @return un tableau dynamique des nb_classes effectifs, à libérer avec free
 */
int *computeHistogram(double v[], int n, int nb_classes, double *p_min, double *p_largeur);

/**
 * @brief affiche l'histogramme dans la console : bornes, effectif et une barre de '#' (50 au plus) par classe
 */
void displayHistogram(int effectifs[], int nb_classes, double min, double largeur);

/**
 * @brief dessine l'histogramme dans un fichier SVG, à ouvrir avec un navigateur
 */
void histoToSVG(int effectifs[], int nb_classes, double min, double largeur, const char *titre, const char *nom_fichier);

#endif
