/*
 * dessin.h
 * Dessin d'un arbre de profil : SVG fixe, SVG animé, et page HTML interactive.
 *
 * L'échelle est choisie pour que l'arbre tienne dans l'image. Les fichiers s'ouvrent avec un navigateur.
 */

#ifndef DESSIN_H
#define DESSIN_H

/* === Inclusions === */

#include "arbre.h"

/* === Fonctions === */

/**
 * @brief Dessine l'arbre de profil.
 */
void drawSvg(t_rameau *pied, const char *nom_fichier);

/**
 * @brief Anime la pousse de l'arbre, saison par saison. Recharger la page permet de revoir l'animation.
 * @param duree durée d'une saison, en secondes
 */
void animateSvg(t_rameau *pied, const char *nom_fichier, double duree);

/**
 * @brief Écrit une page qui montre l'arbre de trois façons : l'arbre informatique racine en haut,
 *        racine en bas, et l'arbre de profil. Survoler un rameau le met en évidence dans les trois vues.
 *        Seules les 15 premières saisons sont dessinées.
 */
void drawHtml(t_rameau *pied, const char *nom_fichier);

#endif
