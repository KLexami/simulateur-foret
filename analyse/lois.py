"""
Section 2.1 du sujet : lois de probabilité des caractéristiques des arbres (questions 1 à 6).

On étudie une seule forêt, celle de la campagne « foret_base ». Les figures sont écrites dans figures/,
les résultats chiffrés sont affichés dans la console.
"""

# === Imports ===

import matplotlib.pyplot as plt
import numpy as np

from donnees import Campagne
from graphiques import COULEUR_ESPERANCE, COULEUR_MEDIANE, COULEUR_PRINCIPALE, LIBELLES, sauver
from probabilites import (PROBA_ECART_LOI_NORMALE, calculer_asymetrie, calculer_ecarts, calculer_mode,
                          calculer_moments, proba_superieure)

# === Constantes ===

PREFIXE = "foret_base"
VARIABLES = ("rameaux", "cime", "extension")
VARIABLE_Q3 = "cime"
NOM_FIGURE_LOIS = "q1_lois"
NOM_FIGURE_HAUTEUR = "q6_hauteur"

# Q6 : on regarde aussi les arbres restés tout petits.
SEUIL_PETITE_HAUTEUR = 10

# Mise en page des figures.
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
    Q1 : pour chaque variable, en haut la probabilité de chaque classe (leur somme vaut 1, ce n'est pas un effectif),
    en bas la fonction de répartition F(t) = P(X ≤ t), qui décrit la loi exactement.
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


def afficher_moments(campagne: Campagne) -> None:
    """Q2 et Q5 : espérance, variance, écart-type, médiane, asymétrie et P(|X − E| > σ) de chaque variable."""
    print(f"{'variable':<12}{'E':>10}{'V':>14}{'σ':>10}{'médiane':>10}{'asym.':>8}{'P(|X-E|>σ)':>13}")
    for variable in VARIABLES:
        valeurs = campagne.arbres[variable].to_numpy(float)
        moments = calculer_moments(valeurs)
        ecarts = calculer_ecarts(valeurs, moments)
        print(f"{variable:<12}{moments.esperance:>10.2f}{moments.variance:>14.2f}{moments.ecart_type:>10.2f}"
              f"{np.median(valeurs):>10.2f}{calculer_asymetrie(valeurs):>8.2f}{ecarts.total:>13.3f}")


def afficher_q3(campagne: Campagne) -> None:
    """Q3 : probabilité que l'altitude de la cime soit supérieure à son espérance."""
    cimes = campagne.arbres[VARIABLE_Q3].to_numpy(float)
    esperance = calculer_moments(cimes).esperance
    nb_au_dessus = int(np.sum(cimes > esperance))

    print(f"\nQ3  P(cime > E(cime)) = {proba_superieure(cimes, esperance):.3f}"
          f"  ({nb_au_dessus} arbres sur {len(cimes)})")


def afficher_ecarts(campagne: Campagne) -> None:
    """Q5 : les écarts de plus d'un écart-type, vers le haut et vers le bas, comparés à la loi normale."""
    print("\nQ5  détail des écarts de plus d'un écart-type")
    for variable in VARIABLES:
        valeurs = campagne.arbres[variable].to_numpy(float)
        moments = calculer_moments(valeurs)
        ecarts = calculer_ecarts(valeurs, moments)
        print(f"    {variable:<10} au-dessus : {ecarts.au_dessus:.3f}   au-dessous : {ecarts.au_dessous:.3f}"
              f"   (E - σ = {moments.esperance - moments.ecart_type:.1f}, min = {valeurs.min():.1f})")
    print(f"    référence loi normale : {PROBA_ECART_LOI_NORMALE:.3f} ; "
          "inégalité de Bienaymé-Tchebychev avec k=1 : ≤ 1")


def afficher_hauteur(campagne: Campagne) -> None:
    """Q6 : la hauteur, c'est-à-dire la génération maximale, ne peut pas dépasser le nombre de saisons S."""
    hauteurs = campagne.arbres["hauteur"].to_numpy(int)
    moments = calculer_moments(hauteurs)
    S = campagne.reglages.S

    print(f"\nQ6  hauteur : E = {moments.esperance:.2f}, σ = {moments.ecart_type:.2f}, "
          f"médiane = {np.median(hauteurs):.0f}, mode = {calculer_mode(hauteurs)}")
    print(f"    P(H = {S}) = {np.mean(hauteurs == S):.3f}   P(H >= {S - 1}) = {np.mean(hauteurs >= S - 1):.3f}   "
          f"P(H <= {SEUIL_PETITE_HAUTEUR}) = {np.mean(hauteurs <= SEUIL_PETITE_HAUTEUR):.3f}   min = {hauteurs.min()}")


def tracer_hauteur(campagne: Campagne):
    """
    Q6 : à gauche la loi de la hauteur, avec son atome en h = S ; à droite le lien entre hauteur et nombre
    de nœuds (échelle logarithmique) : les arbres qui ont poussé à chaque saison sont aussi les plus fournis.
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


def executer(campagne: Campagne) -> None:
    """Toute la section 2.1 : figures et résultats, dans l'ordre des questions."""
    sauver(tracer_lois(campagne), NOM_FIGURE_LOIS)
    afficher_moments(campagne)
    afficher_q3(campagne)
    afficher_ecarts(campagne)
    afficher_hauteur(campagne)
    sauver(tracer_hauteur(campagne), NOM_FIGURE_HAUTEUR)
    print(f"\nFigures écrites dans analyse/figures/ ({NOM_FIGURE_LOIS}, {NOM_FIGURE_HAUTEUR})")
