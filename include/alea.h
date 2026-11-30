/**
 * @file alea.h
 * @brief Générateur pseudo-aléatoire reproductible (SplitMix64).
 *
 * Avec la même graine, la même suite de nombres est produite sur toutes les machines :
 * une simulation se rejoue à l'identique. Sans appel à randomInit, une graine par défaut est utilisée.
 */

#ifndef ALEA_H
#define ALEA_H

/* ---------------------------------------------------------------- inclusions */

#include <stdint.h>

/* ---------------------------------------------------------------- fonctions */

/**
 * @brief choisit la graine du générateur
 * @param graine valeur initiale du générateur
 */
void randomInit(uint64_t graine);

/**
 * @brief tire un réel uniformément dans [0 ; 1[
 */
double randomReal(void);

/**
 * @brief tire un réel uniformément dans [a ; b[
 */
double randomBetween(double a, double b);

/**
 * @brief tire un entier uniformément dans {0, 1, ..., n - 1}
 * @param n nombre de valeurs possibles (strictement positif)
 */
int randomInt(int n);

#endif /* ALEA_H */
