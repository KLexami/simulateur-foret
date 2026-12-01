"""
Tests des calculs de probabilités, sur des lois qui se calculent à la main.
"""

# === Imports ===

import pytest

from probabilites import (PROBA_ECART_LOI_NORMALE, calculer_asymetrie, calculer_correlation,
                          calculer_correlation_des_rangs, calculer_covariance, calculer_droite, calculer_ecarts,
                          calculer_mode, calculer_moments, calculer_residus, numeroter_classes, proba_superieure)

# === Constantes ===

FACES_DU_DE = [1, 2, 3, 4, 5, 6]
CARRES_DES_FACES = [face ** 2 for face in FACES_DU_DE]

# Changement d'unité des tests : des mètres aux centimètres.
CENTIMETRES_PAR_METRE = 100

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


def test_la_covariance_d_une_variable_avec_elle_meme_est_sa_variance():
    assert calculer_covariance(FACES_DU_DE, FACES_DU_DE) == pytest.approx(35 / 12)


def test_changer_d_unite_multiplie_la_covariance_mais_pas_la_correlation():
    faces_en_centimetres = [CENTIMETRES_PAR_METRE * face for face in FACES_DU_DE]

    assert calculer_covariance(faces_en_centimetres, CARRES_DES_FACES) == pytest.approx(
        CENTIMETRES_PAR_METRE * calculer_covariance(FACES_DU_DE, CARRES_DES_FACES))
    assert calculer_correlation(faces_en_centimetres, CARRES_DES_FACES) == pytest.approx(
        calculer_correlation(FACES_DU_DE, CARRES_DES_FACES))


def test_la_correlation_vaut_1_ou_moins_1_quand_les_points_sont_sur_une_droite():
    assert calculer_correlation(FACES_DU_DE, [2 * face for face in FACES_DU_DE]) == pytest.approx(1)
    assert calculer_correlation(FACES_DU_DE, [-face for face in FACES_DU_DE]) == pytest.approx(-1)


def test_la_correlation_des_rangs_vaut_1_pour_une_liaison_croissante_qui_n_est_pas_une_droite():
    exponentielles = [10 ** face for face in FACES_DU_DE]

    assert calculer_correlation_des_rangs(FACES_DU_DE, exponentielles) == pytest.approx(1)
    assert calculer_correlation(FACES_DU_DE, exponentielles) < 0.9


def test_la_droite_des_moindres_carres_retrouve_une_droite_exacte():
    pente, ordonnee = calculer_droite(FACES_DU_DE, [3 * face - 2 for face in FACES_DU_DE])

    assert pente == pytest.approx(3)
    assert ordonnee == pytest.approx(-2)


def test_les_residus_sont_nuls_quand_les_points_sont_sur_la_droite():
    residus = calculer_residus(FACES_DU_DE, [3 * face - 2 for face in FACES_DU_DE])

    assert residus == pytest.approx([0] * len(FACES_DU_DE))


def test_les_residus_sont_les_ecarts_verticaux_a_la_droite():
    # Les points (0, 0), (1, 2) et (2, 1) ont pour droite y = 0,5 x + 0,5.
    assert calculer_residus([0, 1, 2], [0, 2, 1]) == pytest.approx([-0.5, 1, -0.5])


def test_chaque_valeur_recoit_le_numero_de_sa_classe():
    bornes = [0, 10, 20, 30]

    assert list(numeroter_classes([0, 5, 10, 19, 25], bornes)) == [0, 0, 1, 1, 2]


def test_la_plus_grande_borne_appartient_a_la_derniere_classe():
    bornes = [0, 10, 20, 30]

    assert list(numeroter_classes([30], bornes)) == [2]
