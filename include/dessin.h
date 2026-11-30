/**
 * @file dessin.h
 * @brief Dessin d'un arbre de profil : SVG fixe, SVG animé, page HTML interactive.
 *
 * L'échelle est choisie pour que l'arbre tienne dans l'image. Les fichiers s'ouvrent avec un navigateur.
 */

#ifndef DESSIN_H
#define DESSIN_H

/* ---------------------------------------------------------------- inclusions */

#include "arbre.h"

/* ---------------------------------------------------------------- fonctions */

/**
 * @brief dessin de profil de l'arbre
 */
void drawSvg(t_rameau *pied, const char *nom_fichier);

/**
 * @brief animation de la pousse, saison par saison (recharger la page pour la revoir)
 * @param duree_saison durée d'une saison, en secondes
 */
void animateSvg(t_rameau *pied, const char *nom_fichier, double duree_saison);

/**
 * @brief page HTML : l'arbre informatique (racine en haut, racine en bas) et l'arbre de profil ;
 *        survoler un rameau le met en évidence dans les trois vues (15 premières saisons seulement)
 */
void drawHtml(t_rameau *pied, const char *nom_fichier);

#endif /* DESSIN_H */
