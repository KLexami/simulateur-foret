"""
Figures de la partie 3 du sujet : moyennes d'arbres tirés dans des forêts indépendantes, et théorème central limite.

Les questions elles-mêmes sont dans main.py ; ce module ne fait que dessiner.
"""

# === Imports ===

import matplotlib.pyplot as plt
import numpy as np
from scipy import stats

from graphiques import COULEUR_ESPERANCE, COULEUR_MEDIANE, COULEUR_PRINCIPALE, LIBELLES
from moyennes import mesurer_distance_a_la_loi_normale
from probabilites import calculer_asymetrie, calculer_moments

# === Constantes ===

NB_CLASSES = 40
OPACITE_BARRES = 0.85
TAILLE_TITRE = 11
TAILLE_SOUS_TITRE = 9
TAILLE_LEGENDE = 8
EPAISSEUR_COURBE = 1.8

# Largeur d'un panneau, et hauteur d'une ligne de panneaux, dans les grilles de figures.
LARGEUR_PANNEAU = 2.8
HAUTEUR_LIGNE = 2.6

# Les lois centrées réduites sont dessinées entre −4 et 4 : la loi normale n'a presque rien au-delà.
LIMITE_Z = 4
NB_POINTS_DENSITE = 400

TAILLE_FIGURE_LOIS_INITIALES = (13, 3.8)
TAILLE_FIGURE_DISTANCES = (7, 4.5)
TAILLE_FIGURE_FORETS = (12, 4.2)

# === Fonctions ===


def tracer_moyennes(moyennes_par_n: dict[int, np.ndarray], esperances_par_n: dict[int, float], variable: str):
    """Question 18 : la loi de M_n pour chaque n, sur la même échelle horizontale, avec E(M_n) en rouge."""
    figure, axes = plt.subplots(1, len(moyennes_par_n), figsize=(LARGEUR_PANNEAU * len(moyennes_par_n),
                                                                  HAUTEUR_LIGNE), sharex=True)

    for axe, (n, moyennes) in zip(axes, moyennes_par_n.items()):
        axe.hist(moyennes, bins=NB_CLASSES, weights=np.full(len(moyennes), 1 / len(moyennes)),
                 color=COULEUR_PRINCIPALE, alpha=OPACITE_BARRES, edgecolor="white")
        axe.axvline(esperances_par_n[n], color=COULEUR_ESPERANCE, lw=EPAISSEUR_COURBE)
        axe.set_title(f"n = {n}", fontsize=TAILLE_SOUS_TITRE)
        axe.set_xlabel(f"M_n ({LIBELLES[variable].lower()})")
    axes[0].set_ylabel("Probabilité de la classe")

    figure.suptitle("Loi de la moyenne M_n de n arbres, un par forêt (trait rouge : E(M_n))", fontsize=TAILLE_TITRE)
    figure.tight_layout()
    return figure


def tracer_centrees_reduites(z_par_ligne: dict[str, dict[int, np.ndarray]]):
    """
    Une ligne par série, une colonne par n : histogramme normalisé de Z_n (aire totale 1), avec la densité de la
    loi normale centrée réduite par-dessus et la distance de Kolmogorov entre les deux en titre.
    """
    nb_lignes = len(z_par_ligne)
    nb_colonnes = max(len(z_par_n) for z_par_n in z_par_ligne.values())
    figure, axes = plt.subplots(nb_lignes, nb_colonnes, squeeze=False, sharex=True,
                                figsize=(LARGEUR_PANNEAU * nb_colonnes, HAUTEUR_LIGNE * nb_lignes))
    abscisses = np.linspace(-LIMITE_Z, LIMITE_Z, NB_POINTS_DENSITE)
    classes = np.linspace(-LIMITE_Z, LIMITE_Z, NB_CLASSES + 1)

    for ligne, (nom, z_par_n) in enumerate(z_par_ligne.items()):
        for colonne, (n, z) in enumerate(z_par_n.items()):
            axe = axes[ligne, colonne]
            axe.hist(z, bins=classes, density=True, color=COULEUR_PRINCIPALE, alpha=OPACITE_BARRES,
                     edgecolor="white")
            axe.plot(abscisses, stats.norm.pdf(abscisses), color=COULEUR_ESPERANCE, lw=EPAISSEUR_COURBE)
            axe.set_title(f"{nom}, n = {n} : d = {mesurer_distance_a_la_loi_normale(z):.3f}",
                          fontsize=TAILLE_SOUS_TITRE)
        axes[ligne, 0].set_ylabel("Densité")
    for axe in axes[-1]:
        axe.set_xlabel("Z_n")

    figure.suptitle("Lois de Z_n = (M_n − E(M_n)) / σ(M_n), et densité de N(0, 1) en rouge "
                    "(d : distance de Kolmogorov)", fontsize=TAILLE_TITRE)
    figure.tight_layout()
    return figure


def tracer_lois_initiales(valeurs_par_variable: dict[str, np.ndarray]):
    """Question 22 : la loi de chaque caractéristique sur tous les arbres des forêts, avec son asymétrie."""
    figure, axes = plt.subplots(1, len(valeurs_par_variable), figsize=TAILLE_FIGURE_LOIS_INITIALES)

    for axe, (variable, valeurs) in zip(axes, valeurs_par_variable.items()):
        axe.hist(valeurs, bins=NB_CLASSES, weights=np.full(len(valeurs), 1 / len(valeurs)),
                 color=COULEUR_PRINCIPALE, alpha=OPACITE_BARRES, edgecolor="white")
        axe.axvline(calculer_moments(valeurs).esperance, color=COULEUR_ESPERANCE, lw=EPAISSEUR_COURBE)
        axe.set_title(f"{LIBELLES[variable]} : asymétrie {calculer_asymetrie(valeurs):.2f}",
                      fontsize=TAILLE_SOUS_TITRE)
        axe.set_xlabel(LIBELLES[variable])
    axes[0].set_ylabel("Probabilité de la classe")

    figure.suptitle("Lois initiales, sur tous les arbres des forêts (trait rouge : espérance)", fontsize=TAILLE_TITRE)
    figure.tight_layout()
    return figure


def tracer_distances(distances_par_variable: dict[str, list[float]], tailles: tuple[int, ...], seuil: float):
    """
    Question 25 : distance de Kolmogorov entre Z_n et N(0, 1) en fonction de n, en échelles logarithmiques.
    Sous le seuil, l'écart n'est plus distinguable du hasard des répétitions.
    """
    figure, axe = plt.subplots(figsize=TAILLE_FIGURE_DISTANCES)

    for variable, distances in distances_par_variable.items():
        axe.plot(tailles, distances, "o-", label=LIBELLES[variable])
    axe.axhline(seuil, color=COULEUR_MEDIANE, ls="--", lw=EPAISSEUR_COURBE, label="seuil du hasard (95 %)")
    axe.set_xscale("log")
    axe.set_yscale("log")
    axe.set_xticks(tailles, [str(n) for n in tailles])
    axe.set_xlabel("n")
    axe.set_ylabel("Distance de Kolmogorov à N(0, 1)")
    axe.set_title("Vitesse du rapprochement vers la loi normale", fontsize=TAILLE_TITRE)
    axe.legend(fontsize=TAILLE_LEGENDE)

    figure.tight_layout()
    return figure


def tracer_lois_des_forets(valeurs_par_foret: np.ndarray, nb_forets_comparees: int, variable: str):
    """
    Question 27 : à gauche, les fonctions de répartition de N_k pour les premières forêts ; à droite, la loi
    des espérances E(N_k) sur toutes les forêts. Si les N_k avaient la même loi, tout se superposerait.
    """
    figure, (repartitions, esperances) = plt.subplots(1, 2, figsize=TAILLE_FIGURE_FORETS)
    nb_arbres = valeurs_par_foret.shape[1]

    for foret in range(nb_forets_comparees):
        repartitions.step(np.sort(valeurs_par_foret[foret]), np.arange(1, nb_arbres + 1) / nb_arbres, where="post",
                          label=f"N_{foret + 1}")
    repartitions.set_xscale("log")
    repartitions.set_xlabel(f"{LIBELLES[variable]} (échelle log)")
    repartitions.set_ylabel("F(t) = P(N_k ≤ t)")
    repartitions.set_title("Fonctions de répartition de quelques N_k", fontsize=TAILLE_SOUS_TITRE)
    repartitions.legend(fontsize=TAILLE_LEGENDE)

    esperances_des_forets = valeurs_par_foret.mean(axis=1)
    esperances.hist(esperances_des_forets, bins=NB_CLASSES // 2, color=COULEUR_PRINCIPALE, alpha=OPACITE_BARRES,
                    edgecolor="white")
    esperances.set_xlabel("E(N_k)")
    esperances.set_ylabel("Nombre de forêts")
    esperances.set_title(f"Espérances des {len(esperances_des_forets)} forêts", fontsize=TAILLE_SOUS_TITRE)

    figure.tight_layout()
    return figure
