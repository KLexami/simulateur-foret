"""
Point d'entrée des analyses du projet de probabilités : une fonction par question du sujet.

    uv run main.py                    toutes les questions
    uv run main.py 3 5                seulement les questions 3 et 5
    uv run main.py --prefixe autre    les questions sur data/autre_arbres.csv

Les données sont produites par le simulateur. Depuis la racine du dépôt, ses réglages par défaut donnent
directement la forêt du sujet, écrite dans data/foret_base :
    ./build/foret simuler
"""

# === Imports ===

import argparse
import sys

import numpy as np

import lois
from donnees import Campagne, lire_campagne
from graphiques import appliquer_style, sauver
from probabilites import (PROBA_ECART_LOI_NORMALE, calculer_asymetrie, calculer_ecarts, calculer_mode,
                          calculer_moments, proba_superieure)

# === Constantes ===

PREFIXE_PAR_DEFAUT = "foret_base"
NOM_FIGURE_Q1 = "q1_lois"
NOM_FIGURE_Q6 = "q6_hauteur"
VARIABLE_Q3 = "cime"

# Question 6 : on regarde aussi les arbres restés tout petits.
SEUIL_PETITE_HAUTEUR = 10

# === Questions ===


def question_1(campagne: Campagne) -> None:
    """Représenter les lois du nombre de nœuds, de l'altitude de la cime et de l'étendue horizontale."""
    sauver(lois.tracer_lois(campagne), NOM_FIGURE_Q1)
    print(f"Q1  lois des trois caractéristiques : figures/{NOM_FIGURE_Q1}.png et .pdf")


def question_2(campagne: Campagne) -> None:
    """Calculer l'espérance, la variance et l'écart-type de chacune des trois variables."""
    print("Q2  espérance, variance et écart-type")
    print(f"    {'variable':<12}{'E':>10}{'V':>14}{'σ':>10}")
    for variable in lois.VARIABLES:
        moments = calculer_moments(campagne.arbres[variable])
        print(f"    {variable:<12}{moments.esperance:>10.2f}{moments.variance:>14.2f}{moments.ecart_type:>10.2f}")


def question_3(campagne: Campagne) -> None:
    """Calculer la probabilité que l'altitude de la cime soit supérieure à son espérance."""
    cimes = campagne.arbres[VARIABLE_Q3].to_numpy(float)
    esperance = calculer_moments(cimes).esperance
    nb_au_dessus = int(np.sum(cimes > esperance))

    print(f"Q3  P(cime > E(cime)) = {proba_superieure(cimes, esperance):.3f}"
          f"  ({nb_au_dessus} arbres sur {len(cimes)})")


def question_4(campagne: Campagne) -> None:
    """Comparer les trois lois : la médiane et l'asymétrie disent ce que l'espérance seule ne dit pas."""
    print("Q4  comparaison des lois")
    print(f"    {'variable':<12}{'E':>10}{'médiane':>10}{'asymétrie':>11}")
    for variable in lois.VARIABLES:
        valeurs = campagne.arbres[variable].to_numpy(float)
        esperance = calculer_moments(valeurs).esperance
        print(f"    {variable:<12}{esperance:>10.2f}{np.median(valeurs):>10.2f}{calculer_asymetrie(valeurs):>11.2f}")


def question_5(campagne: Campagne) -> None:
    """Probabilité que chaque variable s'écarte de son espérance de plus d'un écart-type, vers le haut ou le bas."""
    print("Q5  écarts de plus d'un écart-type")
    for variable in lois.VARIABLES:
        valeurs = campagne.arbres[variable].to_numpy(float)
        moments = calculer_moments(valeurs)
        ecarts = calculer_ecarts(valeurs, moments)
        print(f"    {variable:<10} P(|X-E|>σ) = {ecarts.total:.3f}   au-dessus : {ecarts.au_dessus:.3f}"
              f"   au-dessous : {ecarts.au_dessous:.3f}"
              f"   (E - σ = {moments.esperance - moments.ecart_type:.1f}, min = {valeurs.min():.1f})")
    print(f"    référence loi normale : {PROBA_ECART_LOI_NORMALE:.3f} ; "
          "inégalité de Bienaymé-Tchebychev avec k=1 : ≤ 1")


def question_6(campagne: Campagne) -> None:
    """Étudier une autre caractéristique : la hauteur, qui ne peut pas dépasser le nombre de saisons S."""
    hauteurs = campagne.arbres["hauteur"].to_numpy(int)
    moments = calculer_moments(hauteurs)
    S = campagne.reglages.S

    print(f"Q6  hauteur : E = {moments.esperance:.2f}, σ = {moments.ecart_type:.2f}, "
          f"médiane = {np.median(hauteurs):.0f}, mode = {calculer_mode(hauteurs)}")
    print(f"    P(H = {S}) = {np.mean(hauteurs == S):.3f}   P(H >= {S - 1}) = {np.mean(hauteurs >= S - 1):.3f}   "
          f"P(H <= {SEUIL_PETITE_HAUTEUR}) = {np.mean(hauteurs <= SEUIL_PETITE_HAUTEUR):.3f}   min = {hauteurs.min()}")
    sauver(lois.tracer_hauteur(campagne), NOM_FIGURE_Q6)
    print(f"    figure : figures/{NOM_FIGURE_Q6}.png et .pdf")


QUESTIONS = {
    1: question_1,
    2: question_2,
    3: question_3,
    4: question_4,
    5: question_5,
    6: question_6,
}

# === Fonctions ===


def lire_arguments(arguments: list[str]) -> argparse.Namespace:
    """Lit les numéros des questions à traiter (toutes par défaut) et le préfixe des données."""
    analyseur = argparse.ArgumentParser(description="Analyses du projet de probabilités, question par question.")
    analyseur.add_argument("questions", nargs="*", type=int, choices=sorted(QUESTIONS), metavar="question",
                           help=f"numéros des questions à traiter, parmi {sorted(QUESTIONS)} (toutes par défaut)")
    analyseur.add_argument("--prefixe", default=PREFIXE_PAR_DEFAUT,
                           help=f"données lues dans data/<prefixe>_arbres.csv (défaut : {PREFIXE_PAR_DEFAUT})")
    return analyseur.parse_args(arguments)


def main(arguments: list[str]) -> int:
    parametres = lire_arguments(arguments)
    numeros = parametres.questions or sorted(QUESTIONS)

    try:
        campagne = lire_campagne(parametres.prefixe)
    except (OSError, ValueError) as erreur:
        print(f"impossible de lire les données : {erreur}", file=sys.stderr)
        return 1

    appliquer_style()
    for rang, numero in enumerate(numeros):
        if rang > 0:
            print()
        QUESTIONS[numero](campagne)
    return 0


# === Programme principal ===

if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
