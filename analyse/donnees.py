"""
Lecture des fichiers écrits par le simulateur (commande « foret simuler »).

Un fichier <prefixe>_arbres.csv commence par une ligne de commentaire qui rappelle les réglages de la campagne,
par exemple « # K=500 E=3 A=0.250 S=60 R=1 graine=1 identique=0 HMAX=160 P_max=20000 », puis contient une
ligne par arbre. Les réglages sont lus dans cette ligne plutôt que recopiés dans les scripts d'analyse.
"""

# === Imports ===

from dataclasses import dataclass
from pathlib import Path

import pandas as pd

# === Constantes ===

DOSSIER_ANALYSE = Path(__file__).resolve().parent
DOSSIER_DONNEES = DOSSIER_ANALYSE / "data"

SEPARATEUR = ";"
DEBUT_COMMENTAIRE = "#"
SUFFIXE_ARBRES = "_arbres.csv"
COLONNES_ARBRES = ("foret", "arbre", "rameaux", "hauteur", "cime", "extension", "tronque", "feuilles")

# === Types ===


@dataclass(frozen=True)
class Reglages:
    """Les réglages d'une campagne, avec les lettres du sujet."""

    K: int
    E: int
    A: float
    S: int
    R: int
    graine: int


@dataclass(frozen=True)
class Campagne:
    """Une campagne de simulations : ses réglages et la table de ses arbres (une ligne par arbre)."""

    reglages: Reglages
    arbres: pd.DataFrame


# === Fonctions ===


def lire_reglages(ligne: str) -> Reglages:
    """Lit les réglages dans la ligne de commentaire qui ouvre un fichier de campagne."""
    if not ligne.startswith(DEBUT_COMMENTAIRE):
        raise ValueError(f"la ligne des réglages doit commencer par « {DEBUT_COMMENTAIRE} » : {ligne!r}")

    valeurs = dict(paire.split("=", 1) for paire in ligne.lstrip(DEBUT_COMMENTAIRE).split())
    try:
        return Reglages(
            K=int(valeurs["K"]),
            E=int(valeurs["E"]),
            A=float(valeurs["A"]),
            S=int(valeurs["S"]),
            R=int(valeurs["R"]),
            graine=int(valeurs["graine"]),
        )
    except KeyError as absent:
        raise ValueError(f"réglage {absent} absent de la ligne : {ligne!r}") from None


def lire_campagne(prefixe: str, dossier: Path = DOSSIER_DONNEES) -> Campagne:
    """Lit <dossier>/<prefixe>_arbres.csv et vérifie qu'il contient bien les colonnes du simulateur."""
    chemin = dossier / f"{prefixe}{SUFFIXE_ARBRES}"
    with open(chemin, encoding="utf-8") as fichier:
        reglages = lire_reglages(fichier.readline())

    arbres = pd.read_csv(chemin, sep=SEPARATEUR, comment=DEBUT_COMMENTAIRE)
    colonnes_manquantes = [colonne for colonne in COLONNES_ARBRES if colonne not in arbres.columns]
    if colonnes_manquantes:
        raise ValueError(f"{chemin} : colonnes manquantes {colonnes_manquantes}")

    return Campagne(reglages=reglages, arbres=arbres)
