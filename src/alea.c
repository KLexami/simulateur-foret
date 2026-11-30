/*
 * alea.c
 * Générateur SplitMix64 : à chaque tirage, l'état avance d'un pas fixe,
 * puis ses bits sont mélangés par deux multiplications.
 */

/* === Inclusions === */

#include "alea.h"

/* === Constantes === */

#define GRAINE_PAR_DEFAUT 0x123456789ABCDEFULL
#define PAS_SPLITMIX 0x9E3779B97F4A7C15ULL
#define MELANGE_1 0xBF58476D1CE4E5B9ULL
#define MELANGE_2 0x94D049BB133111EBULL

/* Un double a 53 bits de précision : on garde les 53 bits de poids fort d'un tirage. */
#define BITS_PAR_TIRAGE 64
#define BITS_DOUBLE 53

/* === Variables === */

static uint64_t etat = GRAINE_PAR_DEFAUT;

/* === Prototypes locaux === */

static uint64_t random64Bits(void);

/* === Fonctions === */

/* Avance l'état d'un pas et renvoie 64 bits mélangés. */
static uint64_t random64Bits(void)
{
    uint64_t z;

    etat += PAS_SPLITMIX;
    z = etat;
    z = (z ^ (z >> 30)) * MELANGE_1;
    z = (z ^ (z >> 27)) * MELANGE_2;

    return z ^ (z >> 31);
}

void randomInit(uint64_t graine)
{
    etat = graine;
}

double randomReal(void)
{
    uint64_t bits_gardes = random64Bits() >> (BITS_PAR_TIRAGE - BITS_DOUBLE);

    return bits_gardes * (1.0 / (double) (1ULL << BITS_DOUBLE));
}

double randomBetween(double borne_min, double borne_max)
{
    return borne_min + (borne_max - borne_min) * randomReal();
}

/*
 * Prendre simplement tirage % nb_valeurs favoriserait les petites valeurs (biais modulo) :
 * on rejette donc les tirages inférieurs au seuil, pour que chaque valeur ait autant de tirages possibles.
 */
int randomInt(int nb_valeurs)
{
    uint64_t n = (uint64_t) nb_valeurs;
    uint64_t seuil = (0 - n) % n;
    uint64_t tirage;

    do
    {
        tirage = random64Bits();
    } while (tirage < seuil);

    return (int) (tirage % n);
}
