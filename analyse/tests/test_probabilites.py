"""
Tests des calculs de probabilités, sur des lois qui se calculent à la main.
"""

# === Imports ===

import pytest

from probabilites import (PROBA_ECART_LOI_NORMALE, calculer_asymetrie, calculer_ecarts, calculer_mode,
                          calculer_moments, proba_superieure)

# === Constantes ===

FACES_DU_DE = [1, 2, 3, 4, 5, 6]

# === Tests ===


def test_les_moments_d_un_de_sont_ceux_du_cours():
    moments = calculer_moments(FACES_DU_DE)

    assert moments.esperance == pytest.approx(3.5)
    assert moments.variance == pytest.approx(35 / 12)
    assert moments.ecart_type == pytest.approx((35 / 12) ** 0.5)


def test_les_moments_divisent_par_le_nombre_de_valeurs_et_non_par_ce_nombre_moins_un():
    assert calculer_moments([0, 2]).variance == pytest.approx(1)


def test_les_ecarts_d_un_de_sont_les_faces_1_et_6():
    moments = calculer_moments(FACES_DU_DE)
    ecarts = calculer_ecarts(FACES_DU_DE, moments)

    assert ecarts.au_dessus == pytest.approx(1 / 6)
    assert ecarts.au_dessous == pytest.approx(1 / 6)
    assert ecarts.total == pytest.approx(1 / 3)


def test_une_loi_symetrique_n_a_pas_d_asymetrie_et_une_longue_queue_a_droite_en_a_une_positive():
    assert calculer_asymetrie(FACES_DU_DE) == pytest.approx(0)
    assert calculer_asymetrie([1, 1, 1, 1, 10]) > 0


def test_proba_superieure_est_stricte():
    assert proba_superieure(FACES_DU_DE, 3) == pytest.approx(1 / 2)
    assert proba_superieure(FACES_DU_DE, 6) == 0


def test_le_mode_est_la_valeur_la_plus_frequente():
    assert calculer_mode([4, 60, 60, 7, 60, 4]) == 60


def test_la_reference_de_la_loi_normale_est_celle_des_tables():
    assert PROBA_ECART_LOI_NORMALE == pytest.approx(0.3173, abs=1e-4)
