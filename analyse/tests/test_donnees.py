"""
Tests de la lecture des fichiers du simulateur.
"""

# === Imports ===

import pytest

from donnees import COLONNES_ARBRES, lire_campagne, lire_reglages

# === Constantes ===

LIGNE_REGLAGES = "# K=500 E=3 A=0.250 S=60 R=1 graine=1 identique=0 HMAX=160 P_max=20000\n"
LIGNE_ARBRE = "0;0;104;26;26.894;11.579;0;21\n"

# === Tests ===


def test_les_reglages_sont_lus_dans_la_ligne_de_commentaire():
    reglages = lire_reglages(LIGNE_REGLAGES)

    assert (reglages.K, reglages.E, reglages.A, reglages.S, reglages.R, reglages.graine) == (500, 3, 0.25, 60, 1, 1)


def test_une_ligne_sans_commentaire_ou_incomplete_est_refusee():
    with pytest.raises(ValueError):
        lire_reglages("K=500 E=3")
    with pytest.raises(ValueError):
        lire_reglages("# K=500 E=3")


def test_une_campagne_se_lit_avec_ses_reglages_et_ses_arbres(tmp_path):
    fichier = tmp_path / "essai_arbres.csv"
    fichier.write_text(LIGNE_REGLAGES + ";".join(COLONNES_ARBRES) + "\n" + LIGNE_ARBRE, encoding="utf-8")

    campagne = lire_campagne("essai", dossier=tmp_path)

    assert campagne.reglages.S == 60
    assert len(campagne.arbres) == 1
    assert campagne.arbres["rameaux"].iloc[0] == 104


def test_un_fichier_sans_les_colonnes_du_simulateur_est_refuse(tmp_path):
    fichier = tmp_path / "essai_arbres.csv"
    fichier.write_text(LIGNE_REGLAGES + "foret;arbre\n0;0\n", encoding="utf-8")

    with pytest.raises(ValueError):
        lire_campagne("essai", dossier=tmp_path)
