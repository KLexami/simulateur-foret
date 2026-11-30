/*
 * alea.h
 * Générateur pseudo-aléatoire reproductible (SplitMix64).
 *
 * Avec la même graine, on obtient la même suite de nombres sur toutes les machines :
 * une simulation peut donc être rejouée à l'identique.
 */

#ifndef ALEA_H
#define ALEA_H

/* === Inclusions === */

#include <stdint.h>

/* === Fonctions === */

/**
 * @brief Choisit la graine du générateur.
 * @param graine valeur de départ du générateur
 */
void randomInit(uint64_t graine);

/**
 * @brief Tire un réel au hasard.
 * @return un réel uniformément réparti dans [0 ; 1[
 */
double randomReal(void);

/**
 * @brief Tire un réel au hasard entre deux bornes.
 * @return un réel uniformément réparti dans [borne_min ; borne_max[
 */
double randomBetween(double borne_min, double borne_max);

/**
 * @brief Tire un entier au hasard.
 * @param nb_valeurs nombre de valeurs possibles (strictement positif)
 * @return un entier uniformément réparti dans {0, 1, ..., nb_valeurs - 1}
 */
int randomInt(int nb_valeurs);

#endif
