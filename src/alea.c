/* alea.c : générateur pseudo-aléatoire reproductible (SplitMix64)
 *
 * etat est l'état du générateur ; il démarre sur une graine par défaut, que randomInit remplace. */

/* ---------------------------------------------------------------- inclusions */

#include "alea.h"

/* ---------------------------------------------------------------- variables */

static uint64_t etat = 0x123456789ABCDEFULL;

/* ---------------------------------------------------------------- prototypes locaux */

static uint64_t random64Bits(void);

/* ---------------------------------------------------------------- fonctions locales */

/* le pas de SplitMix64 : avance l'état et en tire 64 bits bien mélangés */
static uint64_t random64Bits(void)
{
    uint64_t z = (etat += 0x9E3779B97F4A7C15ULL);

    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

/* ---------------------------------------------------------------- fonctions exportées */

void randomInit(uint64_t graine)
{
    etat = graine;
}

/* les 53 bits de poids fort, divisés par 2^53 : un réel de [0 ; 1[ */
double randomReal(void)
{
    return (random64Bits() >> 11) * (1.0 / 9007199254740992.0);
}

double randomBetween(double a, double b)
{
    return a + (b - a) * randomReal();
}

/* les tirages inférieurs au seuil sont rejetés : sans eux, r % n favoriserait les petites valeurs (biais modulo) */
int randomInt(int n)
{
    uint64_t un = (uint64_t) n;
    uint64_t seuil = (0 - un) % un;
    uint64_t r;

    do
    {
        r = random64Bits();
    } while (r < seuil);

    return (int) (r % un);
}
