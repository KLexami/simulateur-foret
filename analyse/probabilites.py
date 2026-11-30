"""
Calculs de probabilités sur les arbres d'une forêt.

On choisit un arbre uniformément au hasard parmi les K arbres : une caractéristique X de cet arbre suit donc
exactement la loi P(X = x_i) = 1 / K. Ses moments se calculent en divisant par K. Il ne s'agit pas d'estimer
les paramètres d'une population à partir d'un échantillon : la forêt entière est connue.
"""

# === Imports ===

from dataclasses import dataclass

import numpy as np
from scipy import stats

# === Constantes ===

# Pour une loi normale, probabilité de s'écarter de l'espérance de plus d'un écart-type.
PROBA_ECART_LOI_NORMALE = 2 * stats.norm.sf(1)

# === Types ===


@dataclass(frozen=True)
class Moments:
    """Espérance, variance et écart-type d'une loi."""

    esperance: float
    variance: float
    ecart_type: float


@dataclass(frozen=True)
class Ecarts:
    """Probabilités de s'écarter de l'espérance de plus d'un écart-type, vers le haut et vers le bas."""

    au_dessus: float
    au_dessous: float

    @property
    def total(self) -> float:
        return self.au_dessus + self.au_dessous


# === Fonctions ===


def calculer_moments(valeurs) -> Moments:
    """Moments de la loi uniforme sur les valeurs (chaque valeur a la même probabilité)."""
    valeurs = np.asarray(valeurs, dtype=float)
    esperance = valeurs.mean()
    variance = ((valeurs - esperance) ** 2).mean()

    return Moments(esperance=esperance, variance=variance, ecart_type=np.sqrt(variance))


def calculer_ecarts(valeurs, moments: Moments) -> Ecarts:
    """Probabilités que la valeur dépasse E + σ, ou soit en dessous de E − σ."""
    valeurs = np.asarray(valeurs, dtype=float)
    borne_haute = moments.esperance + moments.ecart_type
    borne_basse = moments.esperance - moments.ecart_type

    return Ecarts(au_dessus=np.mean(valeurs > borne_haute), au_dessous=np.mean(valeurs < borne_basse))


def calculer_asymetrie(valeurs) -> float:
    """Coefficient d'asymétrie : moyenne des cubes des écarts à l'espérance, divisée par σ³."""
    return float(stats.skew(np.asarray(valeurs, dtype=float)))


def proba_superieure(valeurs, seuil: float) -> float:
    """P(X > seuil)."""
    return float(np.mean(np.asarray(valeurs) > seuil))


def calculer_mode(valeurs) -> int:
    """La valeur la plus fréquente (la plus petite en cas d'égalité)."""
    distinctes, effectifs = np.unique(np.asarray(valeurs), return_counts=True)
    return distinctes[np.argmax(effectifs)].item()
