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

import couples
import lois
from donnees import Campagne, lire_campagne
from graphiques import appliquer_style, sauver
from probabilites import (PROBA_ECART_LOI_NORMALE, calculer_asymetrie, calculer_correlation,
                          calculer_correlation_des_rangs, calculer_covariance, calculer_droite, calculer_ecarts,
                          calculer_mode, calculer_moments, calculer_residus, numeroter_classes, proba_superieure)

# === Constantes ===

PREFIXE_PAR_DEFAUT = "foret_base"
NOM_FIGURE_Q1 = "q1_lois"
NOM_FIGURE_Q6 = "q6_hauteur"
NOM_FIGURE_Q7 = "q7_nuages"
NOM_FIGURE_Q11 = "q11_limites_correlation"
VARIABLE_Q3 = "cime"

# Question 6 : on regarde aussi les arbres restés tout petits.
SEUIL_PETITE_HAUTEUR = 10

# Questions 8 à 11 : largeur de la colonne qui nomme le couple dans les tableaux.
LARGEUR_NOM_COUPLE = 20

# Question 10 : passage à une unité cent fois plus petite (des mètres aux centimètres, par exemple).
# On compare un couple de comptages, sans unité, à un couple de longueurs, que l'on change d'unité.
FACTEUR_CHANGEMENT_UNITE = 100
COUPLE_CHANGE_D_UNITE = ("cime", "extension")
COUPLES_Q10 = (("rameaux", "feuilles"), COUPLE_CHANGE_D_UNITE)

# Question 11 : on découpe les arbres en cinq tranches de même effectif selon leur nombre de nœuds.
NB_TRANCHES_Q11 = 5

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


def question_7(campagne: Campagne) -> None:
    """Nuages de points des trois couples du sujet."""
    sauver(couples.tracer_nuages(campagne), NOM_FIGURE_Q7)
    print(f"Q7  nuages de points des trois couples : figures/{NOM_FIGURE_Q7}.png et .pdf")


def question_8(campagne: Campagne) -> None:
    """Covariance et coefficient de corrélation linéaire de chaque couple."""
    print("Q8  covariance et corrélation linéaire")
    print(f"    {'couple':<{LARGEUR_NOM_COUPLE}}{'Cov(X,Y)':>12}{'ρ':>8}")
    for couple in couples.COUPLES:
        x, y = couples.lire_couple(campagne, couple)
        print(f"    {couples.nommer_couple(couple):<{LARGEUR_NOM_COUPLE}}{calculer_covariance(x, y):>12.2f}"
              f"{calculer_correlation(x, y):>8.3f}")


def question_9(campagne: Campagne) -> None:
    """
    Le signe de la covariance est celui de la pente de la droite des moindres carrés ; ρ² est la part de la
    variance de Y que cette droite explique.
    """
    print("Q9  signe de la covariance et droite des moindres carrés y = a x + b")
    print(f"    {'couple':<{LARGEUR_NOM_COUPLE}}{'a = Cov/V(X)':>14}{'b':>9}{'ρ²':>8}")
    for couple in couples.COUPLES:
        x, y = couples.lire_couple(campagne, couple)
        pente, ordonnee = calculer_droite(x, y)
        print(f"    {couples.nommer_couple(couple):<{LARGEUR_NOM_COUPLE}}{pente:>14.4f}{ordonnee:>9.2f}"
              f"{calculer_correlation(x, y) ** 2:>8.3f}")


def question_10(campagne: Campagne) -> None:
    """
    La covariance dépend des unités : Cov(cX, cY) = c² Cov(X, Y), alors que ρ ne change pas. Exemple : on
    exprime la cime et l'étendue en centièmes de l'unité de longueur du simulateur (des centimètres si l'unité
    vaut un mètre).
    """
    facteur = FACTEUR_CHANGEMENT_UNITE
    cimes, extensions = couples.lire_couple(campagne, COUPLE_CHANGE_D_UNITE)
    lignes = [(couples.nommer_couple(couple), *couples.lire_couple(campagne, couple)) for couple in COUPLES_Q10]
    lignes.append((f"cime×{facteur} / étendue×{facteur}", cimes * facteur, extensions * facteur))

    print(f"Q10 changement d'unité : cime et étendue multipliées par {facteur}")
    print(f"    {'couple':<28}{'Cov(X,Y)':>14}{'ρ':>8}")
    for nom, x, y in lignes:
        print(f"    {nom:<28}{calculer_covariance(x, y):>14.2f}{calculer_correlation(x, y):>8.3f}")
    print(f"    la covariance est multipliée par {facteur}² = {facteur ** 2}, ρ ne bouge pas : "
          "la covariance seule ne dit pas quel couple est le plus lié")


def question_11(campagne: Campagne) -> None:
    """
    Ce que les nuages montrent et que ρ ne dit pas : la forme de la liaison (corrélation des rangs), une
    dispersion qui change le long du nuage, et des groupes d'arbres (ceux qui ont atteint h = S).
    """
    print("Q11 ce que ρ ne dit pas")
    afficher_correlations_des_rangs(campagne)
    afficher_tranches_de_noeuds(campagne)
    afficher_arbres_au_sommet(campagne)
    sauver(couples.tracer_limites(campagne), NOM_FIGURE_Q11)
    print(f"    figure : figures/{NOM_FIGURE_Q11}.png et .pdf")


def afficher_correlations_des_rangs(campagne: Campagne) -> None:
    """ρ des rangs proche de 1 alors que ρ ne l'est pas : la liaison est croissante, mais pas en ligne droite."""
    print(f"    {'couple':<{LARGEUR_NOM_COUPLE}}{'ρ':>8}{'ρ des rangs':>13}")
    for couple in couples.COUPLES:
        x, y = couples.lire_couple(campagne, couple)
        print(f"    {couples.nommer_couple(couple):<{LARGEUR_NOM_COUPLE}}{calculer_correlation(x, y):>8.3f}"
              f"{calculer_correlation_des_rangs(x, y):>13.3f}")


def afficher_tranches_de_noeuds(campagne: Campagne) -> None:
    """
    Le long des tranches de même effectif, des plus petits aux plus grands arbres : l'écart des feuilles à la
    droite grandit (éventail) et la cime moyenne cesse de monter (saturation).
    """
    noeuds, feuilles = couples.lire_couple(campagne, ("rameaux", "feuilles"))
    cimes = campagne.arbres["cime"].to_numpy(float)
    bornes = np.quantile(noeuds, np.linspace(0, 1, NB_TRANCHES_Q11 + 1))
    tranches = numeroter_classes(noeuds, bornes)
    residus = calculer_residus(noeuds, feuilles)

    print("    par quintile de nœuds (des plus petits aux plus grands arbres) :")
    print("      σ de l'écart des feuilles à la droite :"
          + "".join(f"{np.std(residus[tranches == tranche]):>7.1f}" for tranche in range(NB_TRANCHES_Q11)))
    print("      cime moyenne                         :"
          + "".join(f"{cimes[tranches == tranche].mean():>7.1f}" for tranche in range(NB_TRANCHES_Q11)))


def afficher_arbres_au_sommet(campagne: Campagne) -> None:
    """Les arbres de hauteur S forment un groupe à part : leur cime varie peu, leur étendue beaucoup."""
    S = campagne.reglages.S
    cimes, extensions = couples.lire_couple(campagne, ("cime", "extension"))
    au_sommet = campagne.arbres["hauteur"].to_numpy(int) == S

    print(f"    arbres de hauteur S = {S} : P = {au_sommet.mean():.3f}, "
          f"cime entre {cimes[au_sommet].min():.1f} et {cimes[au_sommet].max():.1f}, "
          f"étendue entre {extensions[au_sommet].min():.1f} et {extensions[au_sommet].max():.1f}")


QUESTIONS = {
    1: question_1,
    2: question_2,
    3: question_3,
    4: question_4,
    5: question_5,
    6: question_6,
    7: question_7,
    8: question_8,
    9: question_9,
    10: question_10,
    11: question_11,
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
