"""
Figures de la section 2.1 du sujet : lois des caractéristiques des arbres d'une forêt.

Les questions elles-mêmes sont dans main.py ; ce module ne fait que dessiner.
"""

# === Imports ===

import matplotlib.pyplot as plt
import numpy as np

from donnees import Campagne
from graphiques import COULEUR_ESPERANCE, COULEUR_MEDIANE, COULEUR_PRINCIPALE, LIBELLES
from probabilites import calculer_moments

# === Constantes ===

# Les trois caractéristiques étudiées dans la section 2.1.
VARIABLES = ("rameaux", "cime", "extension")

NB_CLASSES = 30
TAILLE_FIGURE_LOIS = (13, 7)
TAILLE_FIGURE_HAUTEUR = (12, 4.2)
PROPORTIONS_FIGURE_HAUTEUR = (3, 2)
TAILLE_TITRE = 11
TAILLE_LEGENDE = 8
OPACITE_BARRES = 0.85
OPACITE_BANDE = 0.08
OPACITE_POINTS = 0.5
TAILLE_POINTS = 8
LARGEUR_BARRES_HAUTEUR = 0.85
EPAISSEUR_ESPERANCE = 2
EPAISSEUR_REPERE = 1.5
EPAISSEUR_MEDIANE = 1.2
RECUL_ANNOTATION = 15
HAUTEUR_ANNOTATION = 0.75

# === Fonctions ===


def decrire_reglages(campagne: Campagne) -> str:
    """Les réglages de la forêt, écrits comme dans le rapport : « K=500, S=60, A=0,25, E=3 »."""
    reglages = campagne.reglages
    A_francais = f"{reglages.A:.2f}".replace(".", ",")
    return f"K={reglages.K}, S={reglages.S}, A={A_francais}, E={reglages.E}"


def tracer_lois(campagne: Campagne):
    """
    Pour chaque variable : en haut, la probabilité de chaque classe (leur somme vaut 1, ce n'est pas un effectif) ;
    en bas, la fonction de répartition F(t) = P(X ≤ t), qui décrit la loi exactement.
    """
    arbres = campagne.arbres
    nb_arbres = len(arbres)
    figure, axes = plt.subplots(2, len(VARIABLES), figsize=TAILLE_FIGURE_LOIS)

    for colonne, variable in enumerate(VARIABLES):
        valeurs = arbres[variable].to_numpy(float)
        moments = calculer_moments(valeurs)
        mediane = np.median(valeurs)

        histogramme = axes[0, colonne]
        histogramme.hist(valeurs, bins=NB_CLASSES, weights=np.full(nb_arbres, 1 / nb_arbres),
                         color=COULEUR_PRINCIPALE, alpha=OPACITE_BARRES, edgecolor="white")
        histogramme.axvline(moments.esperance, color=COULEUR_ESPERANCE, lw=EPAISSEUR_ESPERANCE,
                            label=f"E = {moments.esperance:.1f}")
        histogramme.axvspan(moments.esperance - moments.ecart_type, moments.esperance + moments.ecart_type,
                            color=COULEUR_ESPERANCE, alpha=OPACITE_BANDE, label="E ± σ")
        histogramme.axvline(mediane, color=COULEUR_MEDIANE, ls="--", lw=EPAISSEUR_MEDIANE,
                            label=f"médiane = {mediane:.1f}")
        histogramme.set_title(LIBELLES[variable])
        histogramme.set_ylabel("Probabilité de la classe")
        histogramme.legend(fontsize=TAILLE_LEGENDE)

        repartition = axes[1, colonne]
        repartition.step(np.sort(valeurs), np.arange(1, nb_arbres + 1) / nb_arbres, where="post",
                         color=COULEUR_PRINCIPALE)
        repartition.axvline(moments.esperance, color=COULEUR_ESPERANCE, lw=EPAISSEUR_REPERE)
        repartition.set_xlabel(LIBELLES[variable])
        repartition.set_ylabel("F(t) = P(X ≤ t)")

    figure.suptitle("Lois du nombre de nœuds, de l'altitude de la cime et de l'étendue horizontale "
                    f"({decrire_reglages(campagne)})", fontsize=TAILLE_TITRE)
    figure.tight_layout()
    return figure


def tracer_hauteur(campagne: Campagne):
    """
    À gauche, la loi de la hauteur, avec son atome en h = S ; à droite, le lien entre hauteur et nombre de nœuds
    (échelle logarithmique) : les arbres qui ont poussé à chaque saison sont aussi les plus fournis.
    """
    hauteurs = campagne.arbres["hauteur"].to_numpy(int)
    nb_arbres = len(hauteurs)
    S = campagne.reglages.S
    esperance = calculer_moments(hauteurs).esperance
    proba_hauteur_maximale = np.mean(hauteurs == S)
    valeurs, effectifs = np.unique(hauteurs, return_counts=True)
    couleurs = [COULEUR_ESPERANCE if valeur == S else COULEUR_PRINCIPALE for valeur in valeurs]

    figure, (loi, nuage) = plt.subplots(1, 2, figsize=TAILLE_FIGURE_HAUTEUR,
                                        gridspec_kw={"width_ratios": PROPORTIONS_FIGURE_HAUTEUR})

    loi.bar(valeurs, effectifs / nb_arbres, color=couleurs, width=LARGEUR_BARRES_HAUTEUR)
    loi.axvline(esperance, color=COULEUR_MEDIANE, ls="--", lw=EPAISSEUR_MEDIANE, label=f"E(H) = {esperance:.1f}")
    loi.annotate(f"P(H = {S}) = {proba_hauteur_maximale:.2f}", xy=(S, proba_hauteur_maximale),
                 xytext=(S - RECUL_ANNOTATION, proba_hauteur_maximale * HAUTEUR_ANNOTATION), ha="right",
                 arrowprops={"arrowstyle": "->", "color": COULEUR_ESPERANCE}, color=COULEUR_ESPERANCE)
    loi.set_xlabel("Hauteur h (génération du rameau le plus récent)")
    loi.set_ylabel("P(H = h)")
    loi.set_title(f"Loi de la hauteur : un atome en h = S = {S}")
    loi.legend()

    nuage.scatter(hauteurs, campagne.arbres["rameaux"], s=TAILLE_POINTS, alpha=OPACITE_POINTS,
                  color=COULEUR_PRINCIPALE)
    nuage.set_yscale("log")
    nuage.set_xlabel("Hauteur h")
    nuage.set_ylabel("Nombre de nœuds (échelle log)")
    nuage.set_title("Hauteur et nombre de nœuds")

    figure.tight_layout()
    return figure
