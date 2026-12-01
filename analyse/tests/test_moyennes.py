"""
Tests des moyennes d'arbres tirés dans plusieurs forêts, sur des forêts assez petites pour se calculer à la main.
"""

# === Imports ===

import numpy as np
import pandas as pd
import pytest

from moyennes import (calculer_moments_de_la_moyenne, calculer_seuil_du_hasard, centrer_reduire,
                      mesurer_distance_a_la_loi_normale, ranger_par_foret, tirer_moyennes, tirer_termes)
from probabilites import Moments

# === Constantes ===

# Deux forêts de deux arbres : la première a des arbres de 0 et 2 nœuds (E = 1, V = 1), la seconde deux arbres
# de 10 nœuds (E = 10, V = 0). La moyenne d'un arbre de chacune vaut 5 ou 6, avec probabilité 1/2.
DEUX_FORETS = np.array([[0.0, 2.0], [10.0, 10.0]])
VALEURS_POSSIBLES_DE_M2 = {5.0, 6.0}

NB_REPETITIONS = 10_000
GRAINE = 1

# === Tests ===


def test_les_valeurs_sont_rangees_par_foret_puis_par_arbre():
    arbres = pd.DataFrame({"foret": [1, 0, 1, 0], "arbre": [1, 0, 0, 1], "rameaux": [13, 0, 10, 2]})

    assert ranger_par_foret(arbres, "rameaux").tolist() == [[0, 2], [10, 13]]


def test_les_moments_de_la_moyenne_viennent_de_ceux_de_chaque_foret():
    moments = calculer_moments_de_la_moyenne(DEUX_FORETS, n=2)

    assert moments.esperance == pytest.approx(5.5)
    assert moments.variance == pytest.approx((1 + 0) / 2 ** 2)
    assert moments.ecart_type == pytest.approx(0.5)


def test_la_moyenne_de_n_arbres_ne_prend_que_les_valeurs_possibles():
    moyennes = tirer_moyennes(DEUX_FORETS, n=2, nb_repetitions=NB_REPETITIONS, graine=GRAINE)

    assert len(moyennes) == NB_REPETITIONS
    assert set(moyennes.tolist()) == VALEURS_POSSIBLES_DE_M2


def test_la_moyenne_tiree_a_l_esperance_et_l_ecart_type_attendus():
    moyennes = tirer_moyennes(DEUX_FORETS, n=2, nb_repetitions=NB_REPETITIONS, graine=GRAINE)

    # Avec 10 000 répétitions, la moyenne observée s'écarte de 5,5 d'environ 0,5 / 100 = 0,005.
    assert moyennes.mean() == pytest.approx(5.5, abs=0.02)
    assert moyennes.std() == pytest.approx(0.5, abs=0.02)


def test_la_meme_graine_redonne_les_memes_tirages():
    premiers = tirer_moyennes(DEUX_FORETS, n=2, nb_repetitions=NB_REPETITIONS, graine=GRAINE)
    seconds = tirer_moyennes(DEUX_FORETS, n=2, nb_repetitions=NB_REPETITIONS, graine=GRAINE)

    assert np.array_equal(premiers, seconds)


def test_en_recopiant_toujours_le_premier_arbre_la_moyenne_est_ce_premier_arbre():
    moyennes = tirer_moyennes(DEUX_FORETS, n=2, nb_repetitions=NB_REPETITIONS, graine=GRAINE, proba_recopie=1)

    assert set(moyennes.tolist()) == {0.0, 2.0}


def test_centrer_et_reduire_donne_une_esperance_nulle_et_un_ecart_type_de_1():
    moyennes = np.array([5.0, 6.0, 5.0, 6.0])

    z = centrer_reduire(moyennes, Moments(esperance=5.5, variance=0.25, ecart_type=0.5))

    assert z.tolist() == [-1, 1, -1, 1]


def test_une_variable_constante_est_a_distance_un_demi_de_la_loi_normale():
    # F saute de 0 à 1 en 0, alors que Φ(0) = 1/2.
    assert mesurer_distance_a_la_loi_normale(np.zeros(NB_REPETITIONS)) == pytest.approx(0.5)


def test_un_tirage_de_loi_normale_est_tres_proche_de_la_loi_normale():
    tirage = np.random.default_rng(GRAINE).standard_normal(NB_REPETITIONS)

    assert mesurer_distance_a_la_loi_normale(tirage) < 0.02


def test_le_seuil_du_hasard_est_celui_des_tables_de_kolmogorov():
    # Valeur critique de Kolmogorov à 95 % : 1,358 / √N.
    assert calculer_seuil_du_hasard(NB_REPETITIONS) == pytest.approx(1.358 / NB_REPETITIONS ** 0.5, rel=1e-3)


def test_le_terme_k_est_un_arbre_de_la_foret_k():
    termes = tirer_termes(DEUX_FORETS, n=2, nb_repetitions=NB_REPETITIONS, graine=GRAINE)

    assert termes.shape == (NB_REPETITIONS, 2)
    assert set(termes[:, 0].tolist()) == {0.0, 2.0}
    assert set(termes[:, 1].tolist()) == {10.0}


def test_en_recopiant_toujours_tous_les_termes_sont_le_premier():
    termes = tirer_termes(DEUX_FORETS, n=2, nb_repetitions=NB_REPETITIONS, graine=GRAINE, proba_recopie=1)

    assert np.array_equal(termes[:, 1], termes[:, 0])


def test_la_moyenne_tiree_est_la_moyenne_des_termes_tires():
    termes = tirer_termes(DEUX_FORETS, n=2, nb_repetitions=NB_REPETITIONS, graine=GRAINE)
    moyennes = tirer_moyennes(DEUX_FORETS, n=2, nb_repetitions=NB_REPETITIONS, graine=GRAINE)

    assert moyennes == pytest.approx(termes.mean(axis=1))
