/* alea.c : générateur pseudo-aléatoire reproductible (SplitMix64) */

/* ---------------------------------------------------------------- inclusions */

#include "alea.h"

/* ---------------------------------------------------------------- variables */

static uint64_t etat = 0x123456789ABCDEFULL;    /* état du générateur, graine par défaut */

/* ---------------------------------------------------------------- prototypes locaux */

static uint64_t random64Bits(void);

/* ---------------------------------------------------------------- fonctions locales */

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

double randomReal(void)
{
    return (random64Bits() >> 11) * (1.0 / 9007199254740992.0);     /* 53 bits : [0 ; 1[ */
}

double randomBetween(double a, double b)
{
    return a + (b - a) * randomReal();
}

int randomInt(int n)
{
    uint64_t un = (uint64_t) n;
    uint64_t seuil = (0 - un) % un;     /* rejet des premiers tirages : pas de biais modulo */
    uint64_t r;

    do
    {
        r = random64Bits();
    } while (r < seuil);

    return (int) (r % un);
}
