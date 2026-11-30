"""
Tests du point d'entrée : choix des questions, erreurs, et caractérisation des résultats sur la forêt de base.

La forêt de base n'est pas versionnée : elle se produit avec le simulateur (voir main.py). Sans elle,
les tests qui en ont besoin sont ignorés.
"""

# === Imports ===

from pathlib import Path

import pytest

import main
from donnees import DOSSIER_DONNEES, SUFFIXE_ARBRES

# === Constantes ===

SORTIE_ATTENDUE = Path(__file__).parent / "reference" / "sortie_questions.txt"
FORET_DE_BASE_ABSENTE = not (DOSSIER_DONNEES / f"{main.PREFIXE_PAR_DEFAUT}{SUFFIXE_ARBRES}").exists()
SANS_FORET_DE_BASE = pytest.mark.skipif(FORET_DE_BASE_ABSENTE,
                                        reason="forêt de base absente : lancer d'abord le simulateur")

# === Outils ===


@pytest.fixture
def sans_figures(monkeypatch):
    """Les tests vérifient ce qui est affiché ; ils n'écrivent pas de figures."""
    monkeypatch.setattr(main, "sauver", lambda figure, nom: None)


# === Tests ===


def test_une_question_inconnue_est_refusee():
    with pytest.raises(SystemExit):
        main.main(["99"])


def test_des_donnees_absentes_donnent_une_erreur(capsys):
    assert main.main(["--prefixe", "campagne_absente"]) == 1
    assert "impossible de lire les données" in capsys.readouterr().err


@SANS_FORET_DE_BASE
def test_on_peut_ne_traiter_qu_une_question(capsys, sans_figures):
    assert main.main(["3"]) == 0

    sortie = capsys.readouterr().out
    assert sortie.startswith("Q3")
    assert "Q2" not in sortie and "Q4" not in sortie


@SANS_FORET_DE_BASE
def test_toutes_les_questions_affichent_les_resultats_de_reference(capsys, sans_figures):
    assert main.main([]) == 0

    assert capsys.readouterr().out == SORTIE_ATTENDUE.read_text(encoding="utf-8")
