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


def calculer_covariance(x, y) -> float:
    """Cov(X, Y) = E[(X − E(X))(Y − E(Y))], sous la loi uniforme sur les couples (x_i, y_i)."""
    x = np.asarray(x, dtype=float)
    y = np.asarray(y, dtype=float)
    return float(np.mean((x - x.mean()) * (y - y.mean())))


def calculer_correlation(x, y) -> float:
    """Coefficient de corrélation linéaire : ρ = Cov(X, Y) / (σ(X) σ(Y)), toujours entre −1 et 1."""
    return calculer_covariance(x, y) / (calculer_moments(x).ecart_type * calculer_moments(y).ecart_type)


def calculer_correlation_des_rangs(x, y) -> float:
    """
    Corrélation linéaire entre les rangs de X et ceux de Y (Spearman). Elle vaut 1 dès que Y croît avec X,
    même si la liaison n'est pas une droite : l'écart avec ρ mesure ce que la linéarité fait perdre.
    """
    return float(stats.spearmanr(x, y).statistic)


def calculer_droite(x, y) -> tuple[float, float]:
    """Droite des moindres carrés y = a x + b, avec a = Cov(X, Y) / V(X) et b = E(Y) − a E(X)."""
    x = np.asarray(x, dtype=float)
    y = np.asarray(y, dtype=float)
    pente = calculer_covariance(x, y) / calculer_moments(x).variance
    return pente, float(y.mean() - pente * x.mean())


def calculer_residus(x, y):
    """Écart vertical de chaque point à la droite des moindres carrés : y_i − (a x_i + b)."""
    x = np.asarray(x, dtype=float)
    y = np.asarray(y, dtype=float)
    pente, ordonnee = calculer_droite(x, y)
    return y - (pente * x + ordonnee)


def numeroter_classes(valeurs, bornes):
    """
    Numéro de la classe de chaque valeur, de 0 à len(bornes) − 2 : la classe i va de bornes[i] inclus à
    bornes[i + 1] exclu, sauf la dernière qui garde aussi sa borne haute.
    """
    numero_derniere_classe = len(bornes) - 2
    numeros = np.searchsorted(bornes, valeurs, side="right") - 1
    return np.clip(numeros, 0, numero_derniere_classe)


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
