"""
Figures de la section 2.3 du sujet : effet d'un réglage du simulateur sur les caractéristiques des arbres.

Les questions elles-mêmes sont dans main.py ; ce module ne fait que dessiner.
"""

# === Imports ===

import matplotlib.pyplot as plt

from donnees import Campagne
from graphiques import COULEUR_PRINCIPALE, LIBELLES
from probabilites import calculer_moments

# === Constantes ===

NOMS_DES_REGLAGES = {
    "A": "Intensité de l'ombrage A",
    "E": "Espacement entre les arbres E",
}

TAILLE_FIGURE = (11, 6.5)
TAILLE_TITRE = 11

# === Fonctions ===


def tracer_effet(campagnes: list[Campagne], nom_du_reglage: str, variables: tuple[str, ...]):
    """
    Une colonne par variable : en haut son espérance, en bas son écart-type, en fonction du réglage étudié.
    Les campagnes ne diffèrent que par ce réglage.
    """
    figure, axes = plt.subplots(2, len(variables), figsize=TAILLE_FIGURE, sharex=True)
    valeurs_du_reglage = [getattr(campagne.reglages, nom_du_reglage) for campagne in campagnes]

    for colonne, variable in enumerate(variables):
        esperances, ecarts_types = axes[0, colonne], axes[1, colonne]
        moments = [calculer_moments(campagne.arbres[variable]) for campagne in campagnes]

        esperances.plot(valeurs_du_reglage, [moment.esperance for moment in moments], "o-", color=COULEUR_PRINCIPALE)
        esperances.set_title(LIBELLES[variable])
        esperances.set_ylabel("Espérance")
        ecarts_types.plot(valeurs_du_reglage, [moment.ecart_type for moment in moments], "o-",
                          color=COULEUR_PRINCIPALE)
        ecarts_types.set_ylabel("Écart-type")
        ecarts_types.set_xlabel(NOMS_DES_REGLAGES[nom_du_reglage])

    figure.suptitle(f"{NOMS_DES_REGLAGES[nom_du_reglage]} : les autres réglages restent ceux du sujet",
                    fontsize=TAILLE_TITRE)
    figure.tight_layout()
    return figure
