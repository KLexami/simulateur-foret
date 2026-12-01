"""
Accès aux campagnes dont les analyses ont besoin : une campagne déjà simulée est relue, une campagne absente est
d'abord produite par le simulateur C (commande « foret simuler »).

Le nom des fichiers d'une campagne se déduit de ses réglages : la même demande retombe toujours sur les mêmes
fichiers, et comme le simulateur redonne la même forêt pour la même graine, relancer l'analyse ne change rien.
"""

# === Imports ===

import functools
import os
import subprocess
from dataclasses import replace
from pathlib import Path

from donnees import DOSSIER_ANALYSE, DOSSIER_DONNEES, SUFFIXE_ARBRES, Campagne, Reglages, lire_campagne

# === Constantes ===

DOSSIER_DEPOT = DOSSIER_ANALYSE.parent

# Le simulateur compilé sous Linux ou macOS, puis sous Windows (voir le README du dépôt).
CHEMINS_DU_SIMULATEUR = (
    DOSSIER_DEPOT / "build" / "foret",
    DOSSIER_DEPOT / "build" / "foret.exe",
    DOSSIER_DEPOT / "build-windows" / "foret.exe",
)

SUFFIXE_FORETS = "_forets.csv"

# Le simulateur écrit d'abord sous ce nom provisoire : une simulation interrompue ne laisse pas de campagne
# à moitié écrite que l'on prendrait ensuite pour une campagne complète.
SUFFIXE_PROVISOIRE = "_provisoire"

# === Fonctions ===


def nommer_campagne(reglages: Reglages) -> str:
    """« K500_E3_A0.25_S60_R1_graine1 » : le préfixe des fichiers d'une campagne, tiré de ses réglages."""
    return (f"K{reglages.K}_E{reglages.E}_A{reglages.A:.2f}_S{reglages.S}_R{reglages.R}"
            f"_graine{reglages.graine}")


@functools.cache
def obtenir_campagne(reglages: Reglages, dossier: Path = DOSSIER_DONNEES) -> Campagne:
    """La campagne de ces réglages : lue dans le dossier si elle y est déjà, simulée sinon."""
    prefixe = nommer_campagne(reglages)
    if not (dossier / f"{prefixe}{SUFFIXE_ARBRES}").exists():
        simuler(reglages, dossier)
    return lire_campagne(prefixe, dossier)


def simuler(reglages: Reglages, dossier: Path) -> None:
    """Lance le simulateur avec ces réglages et écrit la campagne dans le dossier, sous le nom de ses réglages."""
    prefixe = nommer_campagne(reglages)
    provisoire = dossier / f"{prefixe}{SUFFIXE_PROVISOIRE}"
    commande = [str(trouver_simulateur()), "simuler",
                "--K", str(reglages.K), "--E", str(reglages.E), "--A", str(reglages.A), "--S", str(reglages.S),
                "--R", str(reglages.R), "--graine", str(reglages.graine), "--sortie", str(provisoire)]

    dossier.mkdir(parents=True, exist_ok=True)
    resultat = subprocess.run(commande, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
    if resultat.returncode != 0:
        raise OSError(f"le simulateur a échoué pour {prefixe} : {resultat.stderr.strip()}")

    # Le fichier des arbres est renommé en dernier : c'est sa présence qui dit que la campagne est complète.
    for suffixe in (SUFFIXE_FORETS, SUFFIXE_ARBRES):
        os.replace(f"{provisoire}{suffixe}", dossier / f"{prefixe}{suffixe}")


def trouver_simulateur() -> Path:
    """Le premier simulateur compilé que l'on trouve dans le dépôt."""
    for chemin in CHEMINS_DU_SIMULATEUR:
        if chemin.exists():
            return chemin
    raise OSError("simulateur introuvable : le compiler d'abord (cmake -S . -B build && cmake --build build)")


def faire_varier(reglages: Reglages, nom_du_reglage: str, valeurs,
                 dossier: Path = DOSSIER_DONNEES) -> list[Campagne]:
    """Une campagne par valeur du réglage nommé, tous les autres réglages restant ceux donnés."""
    return [obtenir_campagne(replace(reglages, **{nom_du_reglage: valeur}), dossier) for valeur in valeurs]
