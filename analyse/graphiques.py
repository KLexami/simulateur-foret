"""
Style commun des figures du rapport, et leur sauvegarde (PNG pour relire, PDF pour LaTeX).
"""

# === Imports ===

import matplotlib.pyplot as plt

from donnees import DOSSIER_ANALYSE

# === Constantes ===

DOSSIER_FIGURES = DOSSIER_ANALYSE / "figures"
FORMATS = ("png", "pdf")
DECIMALES_PAR_DEFAUT = 2

COULEUR_PRINCIPALE = "#3b6fb6"
COULEUR_ESPERANCE = "crimson"
COULEUR_MEDIANE = "black"

# Libellés des colonnes du simulateur dans les figures du rapport.
LIBELLES = {
    "rameaux": "Nombre de nœuds",
    "cime": "Altitude de la cime",
    "extension": "Étendue horizontale",
    "hauteur": "Hauteur (génération maximale)",
    "feuilles": "Nombre de feuilles",
}

STYLE = {
    "figure.dpi": 110,
    "savefig.dpi": 200,
    "savefig.bbox": "tight",
    "font.size": 10,
    "axes.spines.top": False,
    "axes.spines.right": False,
    "axes.grid": True,
    "grid.alpha": 0.3,
}

# === Fonctions ===


def ecrire_a_la_francaise(nombre: float, decimales: int = DECIMALES_PAR_DEFAUT) -> str:
    """« 0,25 » : un nombre décimal écrit avec une virgule, comme dans le rapport."""
    return f"{nombre:.{decimales}f}".replace(".", ",")


def appliquer_style() -> None:
    """Applique le style commun à toutes les figures qui seront créées ensuite."""
    plt.rcParams.update(STYLE)


def sauver(figure, nom: str) -> None:
    """Écrit la figure dans figures/<nom>.png et figures/<nom>.pdf, puis la ferme."""
    DOSSIER_FIGURES.mkdir(exist_ok=True)
    for extension in FORMATS:
        figure.savefig(DOSSIER_FIGURES / f"{nom}.{extension}")
    plt.close(figure)
