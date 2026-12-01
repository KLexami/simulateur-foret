"""
Moyennes d'arbres tirés dans plusieurs forêts (partie 3 du sujet).

Les R forêts d'une campagne sont fixées. Dans la forêt k, on tire un arbre uniformément au hasard : sa valeur N_k
suit la loi uniforme sur les K arbres de cette forêt. La moyenne M_n = (N_1 + ... + N_n) / n se construit en
répétant ces tirages un grand nombre de fois.
"""

# === Imports ===

import numpy as np
from scipy import stats

from probabilites import Moments

# === Constantes ===

NIVEAU_DU_SEUIL = 0.95

# === Fonctions ===


def ranger_par_foret(arbres, variable: str):
    """Tableau R × K des valeurs de la variable : la ligne k contient les arbres de la forêt k, dans l'ordre."""
    return arbres.pivot(index="foret", columns="arbre", values=variable).to_numpy(float)


def calculer_moments_de_la_moyenne(valeurs_par_foret, n: int) -> Moments:
    """
    Moments exacts de M_n quand les N_k sont indépendants : E(M_n) est la moyenne des E(N_k), et
    V(M_n) = (V(N_1) + ... + V(N_n)) / n², la variance d'une somme de variables indépendantes étant la somme
    de leurs variances.
    """
    forets = valeurs_par_foret[:n]
    variance = forets.var(axis=1).sum() / n ** 2
    return Moments(esperance=forets.mean(), variance=variance, ecart_type=np.sqrt(variance))


def tirer_termes(valeurs_par_foret, n: int, nb_repetitions: int, graine: int, proba_recopie: float = 0):
    """
    Tableau nb_repetitions × n des termes N_1, ..., N_n tirés. Pour chaque k, on tire un arbre de la forêt k ;
    avec la probabilité proba_recopie, on garde plutôt le terme précédent. Avec 0, les N_k sont indépendants ;
    au-dessus, deux termes voisins sont souvent le même arbre, et les N_k deviennent dépendants.

    Le générateur dépend de la graine et de n : les tirages d'une taille ne changent pas avec les autres tailles
    demandées, ni avec l'ordre des questions.
    """
    generateur = np.random.default_rng([graine, n])
    nb_arbres = valeurs_par_foret.shape[1]
    termes = np.empty((nb_repetitions, n))

    termes[:, 0] = valeurs_par_foret[0, generateur.integers(nb_arbres, size=nb_repetitions)]
    for foret in range(1, n):
        nouveaux_arbres = valeurs_par_foret[foret, generateur.integers(nb_arbres, size=nb_repetitions)]
        recopies = generateur.random(nb_repetitions) < proba_recopie
        termes[:, foret] = np.where(recopies, termes[:, foret - 1], nouveaux_arbres)
    return termes


def tirer_moyennes(valeurs_par_foret, n: int, nb_repetitions: int, graine: int, proba_recopie: float = 0):
    """nb_repetitions tirages de M_n = (N_1 + ... + N_n) / n, les termes étant tirés par tirer_termes."""
    return tirer_termes(valeurs_par_foret, n, nb_repetitions, graine, proba_recopie).mean(axis=1)


def centrer_reduire(moyennes, moments: Moments):
    """Z = (M − E(M)) / σ(M) : d'espérance nulle et d'écart-type 1."""
    return (np.asarray(moyennes) - moments.esperance) / moments.ecart_type


def calculer_seuil_du_hasard(nb_repetitions: int, niveau: float = NIVEAU_DU_SEUIL) -> float:
    """
    Distance de Kolmogorov que dépasse, avec la probabilité 1 − niveau seulement, un tirage de cette taille
    d'une vraie loi normale : en dessous, l'écart à la loi normale peut venir du seul hasard des répétitions.
    Pour un grand nombre de répétitions, cette distance multipliée par √nb_repetitions suit la loi de
    Kolmogorov.
    """
    return float(stats.kstwobign.ppf(niveau) / np.sqrt(nb_repetitions))


def mesurer_distance_a_la_loi_normale(z) -> float:
    """
    Distance de Kolmogorov : le plus grand écart vertical entre la fonction de répartition observée de Z et
    celle de la loi normale centrée réduite, Φ. Elle vaut 0 quand les deux coïncident, et au plus 1.
    """
    return float(stats.kstest(z, "norm").statistic)
