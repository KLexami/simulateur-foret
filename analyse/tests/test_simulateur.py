"""
Tests de l'accès aux campagnes : le nom des fichiers vient des réglages, et une campagne déjà simulée est relue.
"""

# === Imports ===

from dataclasses import replace

import pytest

import simulateur
from donnees import COLONNES_ARBRES, Reglages, SUFFIXE_ARBRES

# === Constantes ===

REGLAGES_DU_SUJET = Reglages(K=500, E=3, A=0.25, S=60, R=1, graine=1)
LIGNE_ARBRE = "0;0;104;26;26.894;11.579;0;21\n"

# === Outils ===


def ecrire_campagne(reglages: Reglages, dossier) -> None:
    """Écrit un fichier d'arbres comme le simulateur l'aurait fait, avec un seul arbre."""
    ligne_reglages = (f"# K={reglages.K} E={reglages.E} A={reglages.A:.3f} S={reglages.S} R={reglages.R} "
                      f"graine={reglages.graine}\n")
    chemin = dossier / f"{simulateur.nommer_campagne(reglages)}{SUFFIXE_ARBRES}"
    chemin.write_text(ligne_reglages + ";".join(COLONNES_ARBRES) + "\n" + LIGNE_ARBRE, encoding="utf-8")


# === Tests ===


def test_le_nom_d_une_campagne_contient_tous_ses_reglages():
    assert simulateur.nommer_campagne(REGLAGES_DU_SUJET) == "K500_E3_A0.25_S60_R1_graine1"


def test_deux_campagnes_qui_different_par_un_seul_reglage_ont_deux_noms():
    plus_ombragee = replace(REGLAGES_DU_SUJET, A=0.4)

    assert simulateur.nommer_campagne(plus_ombragee) != simulateur.nommer_campagne(REGLAGES_DU_SUJET)


def test_une_campagne_deja_simulee_est_relue_sans_relancer_le_simulateur(tmp_path, monkeypatch):
    ecrire_campagne(REGLAGES_DU_SUJET, tmp_path)
    monkeypatch.setattr(simulateur, "simuler", lambda reglages, dossier: pytest.fail("simulation relancée"))

    campagne = simulateur.obtenir_campagne(REGLAGES_DU_SUJET, dossier=tmp_path)

    assert campagne.reglages == REGLAGES_DU_SUJET
    assert campagne.arbres["rameaux"].iloc[0] == 104


def test_une_campagne_absente_est_simulee_puis_lue(tmp_path, monkeypatch):
    monkeypatch.setattr(simulateur, "simuler", ecrire_campagne)

    campagne = simulateur.obtenir_campagne(REGLAGES_DU_SUJET, dossier=tmp_path)

    assert campagne.reglages == REGLAGES_DU_SUJET


def test_un_simulateur_introuvable_donne_une_erreur_explicite(tmp_path, monkeypatch):
    monkeypatch.setattr(simulateur, "CHEMINS_DU_SIMULATEUR", (tmp_path / "absent",))

    with pytest.raises(OSError, match="simulateur introuvable"):
        simulateur.simuler(REGLAGES_DU_SUJET, tmp_path)


def test_faire_varier_un_reglage_garde_tous_les_autres(tmp_path, monkeypatch):
    monkeypatch.setattr(simulateur, "simuler", ecrire_campagne)

    campagnes = simulateur.faire_varier(REGLAGES_DU_SUJET, "A", (0.1, 0.4), dossier=tmp_path)

    assert [campagne.reglages for campagne in campagnes] == [replace(REGLAGES_DU_SUJET, A=0.1),
                                                              replace(REGLAGES_DU_SUJET, A=0.4)]
