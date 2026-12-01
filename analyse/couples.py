"""
Figures de la section 2.2 du sujet : couples de caractéristiques d'un même arbre.

Les questions elles-mêmes sont dans main.py ; ce module ne fait que dessiner.
"""

# === Imports ===

import matplotlib.pyplot as plt
import numpy as np
from scipy import stats

from donnees import Campagne
from graphiques import COULEUR_ESPERANCE, COULEUR_MEDIANE, COULEUR_PRINCIPALE, LIBELLES
from lois import decrire_reglages
from probabilites import calculer_correlation, calculer_covariance, calculer_droite, calculer_residus, numeroter_classes

# === Constantes ===

# Les trois couples (X, Y) du sujet, dans l'ordre de la question 7.
COUPLES = (("rameaux", "feuilles"), ("cime", "extension"), ("rameaux", "cime"))

# Noms courts des colonnes du simulateur, pour les tableaux affichés dans la console.
NOMS_COURTS = {"rameaux": "nœuds", "feuilles": "feuilles", "cime": "cime", "extension": "étendue", "hauteur": "hauteur"}

TAILLE_FIGURE = (14, 4.4)
TAILLE_TITRE = 11
TAILLE_LEGENDE = 8
TAILLE_POINTS = 8
OPACITE_POINTS = 0.5
EPAISSEUR_DROITE = 1.8
EPAISSEUR_MOYENNES = 2

# Classes de nœuds de même largeur en échelle logarithmique, pour suivre la cime moyenne.
NB_CLASSES_MOYENNES = 12

# === Fonctions ===


def lire_couple(campagne: Campagne, couple: tuple[str, str]):
    """Les valeurs de X et de Y pour tous les arbres de la campagne."""
    variable_x, variable_y = couple
    return campagne.arbres[variable_x].to_numpy(float), campagne.arbres[variable_y].to_numpy(float)


def nommer_couple(couple: tuple[str, str]) -> str:
    """« nœuds / feuilles » : le nom court d'un couple, pour les tableaux."""
    return " / ".join(NOMS_COURTS[variable] for variable in couple)


def ecrire_droite(pente: float, ordonnee: float) -> str:
    """« y = 0.221 x − 1.66 » : l'équation de la droite, avec le signe de l'ordonnée à l'origine."""
    signe = "+" if ordonnee >= 0 else "−"
    return f"y = {pente:.3g} x {signe} {abs(ordonnee):.3g}"


def tracer_nuages(campagne: Campagne):
    """Les trois nuages de points du sujet, chacun avec sa droite des moindres carrés, sa covariance et son ρ."""
    figure, axes = plt.subplots(1, len(COUPLES), figsize=TAILLE_FIGURE)

    for axe, couple in zip(axes, COUPLES):
        x, y = lire_couple(campagne, couple)
        pente, ordonnee = calculer_droite(x, y)
        extremites = np.array([x.min(), x.max()])

        axe.scatter(x, y, s=TAILLE_POINTS, alpha=OPACITE_POINTS, color=COULEUR_PRINCIPALE)
        axe.plot(extremites, pente * extremites + ordonnee, color=COULEUR_ESPERANCE, lw=EPAISSEUR_DROITE,
                 label=ecrire_droite(pente, ordonnee))
        axe.set_xlabel(LIBELLES[couple[0]])
        axe.set_ylabel(LIBELLES[couple[1]])
        axe.set_title(f"Cov = {calculer_covariance(x, y):.4g}   ρ = {calculer_correlation(x, y):.3f}")
        axe.legend(fontsize=TAILLE_LEGENDE)

    figure.suptitle(f"Couples de caractéristiques d'un arbre tiré au hasard ({decrire_reglages(campagne)})",
                    fontsize=TAILLE_TITRE)
    figure.tight_layout()
    return figure


def tracer_limites(campagne: Campagne):
    """Ce que ρ ne dit pas : un panneau par couple, dans l'ordre de la question 7."""
    figure, (eventail, mur, saturation) = plt.subplots(1, len(COUPLES), figsize=TAILLE_FIGURE)

    tracer_eventail(eventail, campagne)
    tracer_mur(mur, campagne)
    tracer_saturation(saturation, campagne)

    figure.tight_layout()
    return figure


def tracer_eventail(axe, campagne: Campagne) -> None:
    """Nœuds / feuilles : l'écart des feuilles à la droite grandit avec l'arbre, le nuage s'ouvre en éventail."""
    noeuds, feuilles = lire_couple(campagne, ("rameaux", "feuilles"))

    axe.scatter(noeuds, calculer_residus(noeuds, feuilles), s=TAILLE_POINTS, alpha=OPACITE_POINTS,
                color=COULEUR_PRINCIPALE)
    axe.axhline(0, color=COULEUR_ESPERANCE, lw=EPAISSEUR_DROITE)
    axe.set_xlabel(LIBELLES["rameaux"])
    axe.set_ylabel("Feuilles − droite de régression")
    axe.set_title("Nœuds / feuilles : l'écart à la droite grandit")


def tracer_mur(axe, campagne: Campagne) -> None:
    """Cime / étendue : les arbres qui ont atteint la hauteur S forment un mur vertical, à part du reste."""
    S = campagne.reglages.S
    cimes, extensions = lire_couple(campagne, ("cime", "extension"))
    au_sommet = campagne.arbres["hauteur"].to_numpy(int) == S

    for selection, couleur, legende in ((~au_sommet, COULEUR_PRINCIPALE, f"H < {S}"),
                                        (au_sommet, COULEUR_ESPERANCE, f"H = S = {S}")):
        axe.scatter(cimes[selection], extensions[selection], s=TAILLE_POINTS, alpha=OPACITE_POINTS,
                    color=couleur, label=legende)
    axe.set_xlabel(LIBELLES["cime"])
    axe.set_ylabel(LIBELLES["extension"])
    axe.set_title("Cime / étendue : un mur d'arbres plafonnés")
    axe.legend(fontsize=TAILLE_LEGENDE)


def tracer_saturation(axe, campagne: Campagne) -> None:
    """
    Nœuds / cime : la cime monte vite puis plafonne vers S. La cime moyenne par classe de nœuds (en échelle
    logarithmique) montre cette courbe, qu'une droite ne peut pas suivre.
    """
    S = campagne.reglages.S
    noeuds, cimes = lire_couple(campagne, ("rameaux", "cime"))
    bornes = np.geomspace(noeuds.min(), noeuds.max(), NB_CLASSES_MOYENNES + 1)
    classes = numeroter_classes(noeuds, bornes)
    classes_remplies = np.unique(classes)

    axe.scatter(noeuds, cimes, s=TAILLE_POINTS, alpha=OPACITE_POINTS, color=COULEUR_PRINCIPALE)
    axe.plot([stats.gmean(noeuds[classes == classe]) for classe in classes_remplies],
             [cimes[classes == classe].mean() for classe in classes_remplies], "o-", color=COULEUR_MEDIANE,
             lw=EPAISSEUR_MOYENNES, label="cime moyenne par classe")
    axe.axhline(S, color=COULEUR_ESPERANCE, ls="--", lw=EPAISSEUR_DROITE, label=f"S = {S}")
    axe.set_xscale("log")
    axe.set_xlabel("Nombre de nœuds (échelle log)")
    axe.set_ylabel(LIBELLES["cime"])
    axe.set_title("Nœuds / cime : une courbe qui sature")
    axe.legend(fontsize=TAILLE_LEGENDE)
