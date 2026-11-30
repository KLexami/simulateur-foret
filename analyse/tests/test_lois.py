"""
Test de caractérisation de la section 2.1 : sur la forêt de base, les résultats affichés sont exactement ceux
de tests/reference/sortie_lois.txt.

La forêt de base n'est pas versionnée : elle se produit avec le simulateur (voir main.py). Sans elle,
le test est ignoré.
"""

# === Imports ===

from pathlib import Path

import pytest

import lois
from donnees import DOSSIER_DONNEES, SUFFIXE_ARBRES, lire_campagne

# === Constantes ===

SORTIE_ATTENDUE = Path(__file__).parent / "reference" / "sortie_lois.txt"

# === Tests ===


@pytest.mark.skipif(not (DOSSIER_DONNEES / f"{lois.PREFIXE}{SUFFIXE_ARBRES}").exists(),
                    reason="forêt de base absente : lancer d'abord le simulateur")
def test_la_section_2_1_affiche_les_resultats_de_reference(capsys, monkeypatch):
    monkeypatch.setattr(lois, "sauver", lambda figure, nom: None)

    lois.executer(lire_campagne(lois.PREFIXE))

    assert capsys.readouterr().out == SORTIE_ATTENDUE.read_text(encoding="utf-8")
