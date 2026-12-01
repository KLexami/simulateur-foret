"""
Point d'entrée des analyses du projet de probabilités : une fonction par question du sujet.

    uv run main.py                    toutes les questions
    uv run main.py 3 5                seulement les questions 3 et 5
    uv run main.py --prefixe autre    les questions sur data/autre_arbres.csv

Les données sont produites par le simulateur. Depuis la racine du dépôt, ses réglages par défaut donnent
directement la forêt du sujet, écrite dans data/foret_base :
    ./build/foret simuler

Les autres campagnes (section 2.3, partie 3) ont les mêmes réglages sauf un : simulateur.py les produit au
premier besoin et les garde dans data/, sous un nom tiré de leurs réglages.
"""

# === Imports ===

import argparse
import sys
from dataclasses import replace

import numpy as np
from scipy import stats

import couples
import lois
import parametres
import simulateur
import tcl
from donnees import Campagne, lire_campagne
from graphiques import appliquer_style, ecrire_a_la_francaise, sauver
from moyennes import (calculer_moments_de_la_moyenne, calculer_seuil_du_hasard, centrer_reduire,
                      mesurer_distance_a_la_loi_normale, ranger_par_foret, tirer_moyennes, tirer_termes)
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

# Section 2.3 : on ne change qu'un réglage de la forêt du sujet à la fois.
VALEURS_A = (0.1, 0.2, 0.3, 0.4)
VARIABLES_SECTION_2_3 = ("cime", "rameaux")
NOM_FIGURE_Q14 = "q14_ombrage"

# Question 15 : toutes les caractéristiques d'un arbre, pour voir lesquelles l'ombrage touche le plus.
VARIABLES_Q15 = ("rameaux", "feuilles", "extension", "cime", "hauteur")

# Question 16 : on passe de l'ombrage le plus faible au plus fort en écartant aussi les arbres.
E_CHANGE_EN_MEME_TEMPS = 8

# Question 17 : l'espacement entre les arbres, avec une série témoin sans ombrage. Le témoin pousse pendant
# S_TEMOIN saisons seulement : assez peu pour qu'aucun arbre n'atteigne le nombre maximal de rameaux.
VALEURS_E = (1, 2, 3, 5, 8)
A_TEMOIN = 0
S_TEMOIN = 20
NOM_FIGURE_Q17 = "q17_espacement"

# Partie 3 : 100 forêts de mêmes réglages que celle du sujet (la forêt k est simulée avec la graine graine + k).
# Les tirages d'arbres sont répétés NB_REPETITIONS fois, avec leur propre graine pour être reproductibles.
NB_FORETS_TCL = 100
TAILLES_N = (2, 5, 10, 20, 100)
NB_REPETITIONS = 10_000
GRAINE_TIRAGES = 2026
VARIABLE_TCL = "rameaux"
NOM_FIGURE_Q18 = "q18_moyennes"
NOM_FIGURE_Q20 = "q20_centrees_reduites"

# Question 21 : écart entre le premier et le troisième quartile, pour mesurer la largeur d'une loi.
QUARTILES = (0.25, 0.75)

# Section 3.2 : trois lois initiales de formes différentes. Le nombre de nœuds est très asymétrique ; l'altitude
# de la cime a deux bosses, une étalée et un pic vers S, qui se compensent presque ; la hauteur a un atome en h = S.
VARIABLES_SECTION_3_2 = ("rameaux", "cime", "hauteur")
NOM_FIGURE_Q22 = "q22_lois_initiales"
NOM_FIGURE_Q23 = "q23_convergence"
NOM_FIGURE_Q25 = "q25_distances"

# Question 27 : on compare les lois des premières variables N_k, une forêt chacune.
NB_FORETS_COMPAREES_Q27 = 5
NOM_FIGURE_Q27 = "q27_lois_des_forets"

# Questions 29 à 31 : probabilité de recopier l'arbre précédent au lieu d'en tirer un nouveau. Avec 0, on
# retrouve l'expérience indépendante ; avec 1, les n termes sont tous le premier arbre.
PROBAS_RECOPIE = (0, 0.5, 0.9, 1)
NOM_FIGURE_Q30 = "q30_dependance"

# Question 29 : la dépendance se voit déjà entre les deux premiers termes.
NB_TERMES_Q29 = 2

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


def question_12(campagne: Campagne) -> None:
    """Quatre forêts qui ne diffèrent de celle du sujet que par l'intensité de l'ombrage A."""
    print("Q12 forêts simulées en ne changeant que l'ombrage")
    for foret in simulateur.faire_varier(campagne.reglages, "A", VALEURS_A):
        print(f"    {lois.decrire_reglages(foret)} : {len(foret.arbres)} arbres, "
              f"data/{simulateur.nommer_campagne(foret.reglages)}_arbres.csv")


def question_13(campagne: Campagne) -> None:
    """Espérance et écart-type de l'altitude de la cime et du nombre de nœuds, pour chaque valeur de A."""
    print("Q13 espérance et écart-type selon l'ombrage")
    print(f"    {'A':<6}" + "".join(f"{'E(' + couples.NOMS_COURTS[variable] + ')':>12}"
                                    f"{'σ(' + couples.NOMS_COURTS[variable] + ')':>12}"
                                    for variable in VARIABLES_SECTION_2_3))
    for foret in simulateur.faire_varier(campagne.reglages, "A", VALEURS_A):
        moments = [calculer_moments(foret.arbres[variable]) for variable in VARIABLES_SECTION_2_3]
        print(f"    {ecrire_a_la_francaise(foret.reglages.A):<6}"
              + "".join(f"{moment.esperance:>12.2f}{moment.ecart_type:>12.2f}" for moment in moments))


def question_14(campagne: Campagne) -> None:
    """Espérance et écart-type en fonction de A, une colonne par variable."""
    forets = simulateur.faire_varier(campagne.reglages, "A", VALEURS_A)
    sauver(parametres.tracer_effet(forets, "A", VARIABLES_SECTION_2_3), NOM_FIGURE_Q14)
    print(f"Q14 effet de l'ombrage : figures/{NOM_FIGURE_Q14}.png et .pdf")


def question_15(campagne: Campagne) -> None:
    """
    Plus d'ombre, des arbres plus petits : on compare la baisse relative de chaque caractéristique quand A passe
    de la plus petite à la plus grande valeur. Les comptages (nœuds, feuilles) baissent bien plus que les
    longueurs, et les arbres qui atteignent la hauteur S se raréfient.
    """
    forets = simulateur.faire_varier(campagne.reglages, "A", VALEURS_A)
    peu_ombragee, tres_ombragee = forets[0], forets[-1]

    print("Q15 effet de l'ombrage sur chaque caractéristique (espérances)")
    print(f"    {'variable':<12}" + "".join(f"{'A=' + ecrire_a_la_francaise(foret.reglages.A):>10}" for foret in forets)
          + f"{'variation':>12}")
    for variable in VARIABLES_Q15:
        esperances = [calculer_moments(foret.arbres[variable]).esperance for foret in forets]
        variation = esperances[-1] / esperances[0] - 1
        print(f"    {couples.NOMS_COURTS[variable]:<12}" + "".join(f"{esperance:>10.1f}" for esperance in esperances)
              + f"{variation:>11.0%}")

    S = campagne.reglages.S
    print(f"    {'P(H = S)':<12}" + "".join(f"{np.mean(foret.arbres['hauteur'] == S):>10.3f}" for foret in forets))
    print(f"    σ / E des nœuds : {ecrire_coefficient_de_variation(peu_ombragee)} pour A = "
          f"{ecrire_a_la_francaise(peu_ombragee.reglages.A)}, {ecrire_coefficient_de_variation(tres_ombragee)} "
          f"pour A = {ecrire_a_la_francaise(tres_ombragee.reglages.A)}")


def ecrire_coefficient_de_variation(campagne: Campagne) -> str:
    """σ / E du nombre de nœuds : la dispersion rapportée à la taille moyenne."""
    moments = calculer_moments(campagne.arbres["rameaux"])
    return f"{moments.ecart_type / moments.esperance:.2f}"


def question_16(campagne: Campagne) -> None:
    """
    Si l'on change deux réglages à la fois, on ne peut plus dire lequel a produit l'effet observé. Exemple :
    on renforce l'ombrage en écartant aussi les arbres ; la cime monte, comme si l'ombre la faisait grandir.
    """
    reglages = campagne.reglages
    A_faible, A_fort = VALEURS_A[0], VALEURS_A[-1]
    comparaisons = (
        (f"A={ecrire_a_la_francaise(A_faible)}, E={reglages.E}", replace(reglages, A=A_faible)),
        (f"A={ecrire_a_la_francaise(A_fort)}, E={reglages.E}", replace(reglages, A=A_fort)),
        (f"A={ecrire_a_la_francaise(A_fort)}, E={E_CHANGE_EN_MEME_TEMPS}",
         replace(reglages, A=A_fort, E=E_CHANGE_EN_MEME_TEMPS)),
    )

    print("Q16 changer deux réglages à la fois")
    print(f"    {'réglages':<16}{'E(cime)':>10}{'E(nœuds)':>11}")
    for nom, reglages_compares in comparaisons:
        arbres = simulateur.obtenir_campagne(reglages_compares).arbres
        print(f"    {nom:<16}{arbres['cime'].mean():>10.2f}{arbres['rameaux'].mean():>11.1f}")
    print("    avec E fixé, plus d'ombre abaisse la cime ; en changeant aussi E, la cime monte : "
          "on attribuerait à A l'effet de E")


def question_17(campagne: Campagne) -> None:
    """
    Hypothèse : plus les arbres sont espacés, moins ils se font d'ombre, et plus ils ont de nœuds. Si E n'agit
    qu'à travers l'ombre, il ne doit plus rien changer sans ombrage. Le témoin compare A = 0 à l'ombrage du sujet
    sur peu de saisons : sans ombre, sur S = 60 saisons, tous les arbres atteindraient le nombre maximal de
    rameaux du simulateur et seraient tronqués, ce qui rendrait les forêts identiques pour une autre raison.
    """
    reglages = campagne.reglages
    forets = simulateur.faire_varier(reglages, "E", VALEURS_E)

    print("Q17 espacement E : plus d'espace, moins d'ombre, plus de nœuds ?")
    print(f"    {'E':<4}{'E(nœuds)':>10}{'σ(nœuds)':>10}{'E(cime)':>10}{'σ(cime)':>10}")
    for foret in forets:
        noeuds = calculer_moments(foret.arbres["rameaux"])
        cimes = calculer_moments(foret.arbres["cime"])
        print(f"    {foret.reglages.E:<4}{noeuds.esperance:>10.1f}{noeuds.ecart_type:>10.1f}"
              f"{cimes.esperance:>10.2f}{cimes.ecart_type:>10.2f}")
    sauver(parametres.tracer_effet(forets, "E", VARIABLES_SECTION_2_3), NOM_FIGURE_Q17)
    print(f"    figure : figures/{NOM_FIGURE_Q17}.png et .pdf")

    courtes = replace(reglages, S=S_TEMOIN)
    avec_ombre = simulateur.faire_varier(courtes, "E", VALEURS_E)
    sans_ombre = simulateur.faire_varier(replace(courtes, A=A_TEMOIN), "E", VALEURS_E)
    print(f"    témoin sur S = {S_TEMOIN} saisons : E(nœuds) avec et sans ombrage")
    print(f"    {'E':<4}{'A=' + ecrire_a_la_francaise(reglages.A):>10}{'A=' + str(A_TEMOIN):>10}{'tronqués':>10}")
    for ombragee, eclairee in zip(avec_ombre, sans_ombre):
        nb_tronques = int(ombragee.arbres["tronque"].sum() + eclairee.arbres["tronque"].sum())
        print(f"    {ombragee.reglages.E:<4}{ombragee.arbres['rameaux'].mean():>10.1f}"
              f"{eclairee.arbres['rameaux'].mean():>10.1f}{nb_tronques:>10}")

    temoins_identiques = all(foret.arbres["rameaux"].equals(sans_ombre[0].arbres["rameaux"]) for foret in sans_ombre)
    print(f"    sans ombrage, les forêts sont identiques quel que soit E : {'oui' if temoins_identiques else 'non'}")


def obtenir_valeurs_par_foret(campagne: Campagne, variable: str):
    """Tableau des valeurs de la variable dans les forêts de la partie 3 : une ligne par forêt."""
    forets = simulateur.obtenir_campagne(replace(campagne.reglages, R=NB_FORETS_TCL))
    return ranger_par_foret(forets.arbres, variable)


def tirer_z(valeurs_par_foret, n: int):
    """Z_n, centrée et réduite avec les moments exacts de M_n, que l'on connaît puisque les forêts sont fixées."""
    moyennes = tirer_moyennes(valeurs_par_foret, n, NB_REPETITIONS, GRAINE_TIRAGES)
    return centrer_reduire(moyennes, calculer_moments_de_la_moyenne(valeurs_par_foret, n))


def mesurer_ecart_interquartile(valeurs) -> float:
    """Écart entre le troisième et le premier quartile : la largeur de la moitié centrale de la loi."""
    premier, troisieme = np.quantile(valeurs, QUARTILES)
    return float(troisieme - premier)


def question_18(campagne: Campagne) -> None:
    """Loi de M_n, construite en répétant le tirage d'un arbre dans chacune des n premières forêts."""
    valeurs = obtenir_valeurs_par_foret(campagne, VARIABLE_TCL)
    moyennes_par_n = {n: tirer_moyennes(valeurs, n, NB_REPETITIONS, GRAINE_TIRAGES) for n in TAILLES_N}
    esperances_par_n = {n: calculer_moments_de_la_moyenne(valeurs, n).esperance for n in TAILLES_N}

    print(f"Q18 loi de M_n : {NB_REPETITIONS} tirages pour chaque n, dans {len(valeurs)} forêts fixées")
    print(f"    {'n':<6}{'min':>10}{'max':>10}{'asymétrie':>11}")
    for n, moyennes in moyennes_par_n.items():
        print(f"    {n:<6}{moyennes.min():>10.1f}{moyennes.max():>10.1f}{calculer_asymetrie(moyennes):>11.2f}")
    sauver(tcl.tracer_moyennes(moyennes_par_n, esperances_par_n, VARIABLE_TCL), NOM_FIGURE_Q18)
    print(f"    figure : figures/{NOM_FIGURE_Q18}.png et .pdf")


def question_19(campagne: Campagne) -> None:
    """
    E(M_n) reste la moyenne des E(N_k) ; σ(M_n) est divisé par √n, car la variance d'une somme de variables
    indépendantes est la somme de leurs variances : V(M_n) = (V(N_1) + ... + V(N_n)) / n².
    """
    valeurs = obtenir_valeurs_par_foret(campagne, VARIABLE_TCL)

    print("Q19 espérance et écart-type de M_n : observés sur les tirages, et exacts")
    print(f"    {'n':<6}{'E observée':>12}{'E exacte':>11}{'σ observé':>11}{'σ exact':>10}{'σ exact × √n':>14}")
    for n in TAILLES_N:
        observes = calculer_moments(tirer_moyennes(valeurs, n, NB_REPETITIONS, GRAINE_TIRAGES))
        exacts = calculer_moments_de_la_moyenne(valeurs, n)
        print(f"    {n:<6}{observes.esperance:>12.1f}{exacts.esperance:>11.1f}{observes.ecart_type:>11.1f}"
              f"{exacts.ecart_type:>10.1f}{exacts.ecart_type * np.sqrt(n):>14.1f}")


def question_20(campagne: Campagne) -> None:
    """Lois de Z_n et densité de N(0, 1) ; P(|Z_n| ≤ 1) s'approche de sa valeur pour la loi normale."""
    valeurs = obtenir_valeurs_par_foret(campagne, VARIABLE_TCL)
    z_par_n = {n: tirer_z(valeurs, n) for n in TAILLES_N}

    print("Q20 lois de Z_n = (M_n − E(M_n)) / σ(M_n)")
    print(f"    {'n':<6}{'P(|Z| ≤ 1)':>12}{'asymétrie':>11}")
    for n, z in z_par_n.items():
        print(f"    {n:<6}{np.mean(np.abs(z) <= 1):>12.3f}{calculer_asymetrie(z):>11.2f}")
    print(f"    loi normale : P(|Z| ≤ 1) = {1 - PROBA_ECART_LOI_NORMALE:.3f}, asymétrie 0")
    sauver(tcl.tracer_centrees_reduites({couples.NOMS_COURTS[VARIABLE_TCL]: z_par_n}), NOM_FIGURE_Q20)
    print(f"    figure : figures/{NOM_FIGURE_Q20}.png et .pdf")


def question_21(campagne: Campagne) -> None:
    """
    Sans centrer ni réduire, M_n se resserre autour de son espérance et sa loi finit en un point : on ne voit
    plus sa forme. Z_n garde une largeur fixe, et c'est sa forme qui change, en devenant celle de N(0, 1).
    """
    valeurs = obtenir_valeurs_par_foret(campagne, VARIABLE_TCL)
    premier_quartile_normal, troisieme_quartile_normal = stats.norm.ppf(QUARTILES)

    print("Q21 largeur des lois : M_n se resserre, Z_n garde la même")
    print(f"    {'n':<6}{'σ(M_n)':>10}{'écart interquartile M_n':>25}{'écart interquartile Z_n':>25}")
    for n in TAILLES_N:
        moyennes = tirer_moyennes(valeurs, n, NB_REPETITIONS, GRAINE_TIRAGES)
        z = tirer_z(valeurs, n)
        print(f"    {n:<6}{calculer_moments_de_la_moyenne(valeurs, n).ecart_type:>10.1f}"
              f"{mesurer_ecart_interquartile(moyennes):>25.1f}{mesurer_ecart_interquartile(z):>25.2f}")
    print("    loi normale centrée réduite : écart interquartile "
          f"{troisieme_quartile_normal - premier_quartile_normal:.2f}")


def question_22(campagne: Campagne) -> None:
    """Les lois initiales, sur tous les arbres des forêts : asymétrie, et poids de la valeur la plus fréquente."""
    valeurs_par_variable = {variable: obtenir_valeurs_par_foret(campagne, variable).ravel()
                            for variable in VARIABLES_SECTION_3_2}

    print("Q22 formes des lois initiales")
    print(f"    {'variable':<10}{'asymétrie':>11}{'mode':>9}{'P(X = mode)':>13}")
    for variable, valeurs in valeurs_par_variable.items():
        mode = calculer_mode(valeurs)
        print(f"    {couples.NOMS_COURTS[variable]:<10}{calculer_asymetrie(valeurs):>11.2f}{mode:>9.1f}"
              f"{np.mean(valeurs == mode):>13.3f}")
    sauver(tcl.tracer_lois_initiales(valeurs_par_variable), NOM_FIGURE_Q22)
    print(f"    figure : figures/{NOM_FIGURE_Q22}.png et .pdf")


def question_23(campagne: Campagne) -> None:
    """Lois de Z_n pour chacune des trois caractéristiques, une ligne par caractéristique."""
    z_par_variable = {}
    for variable in VARIABLES_SECTION_3_2:
        valeurs = obtenir_valeurs_par_foret(campagne, variable)
        z_par_variable[couples.NOMS_COURTS[variable]] = {n: tirer_z(valeurs, n) for n in TAILLES_N}
    sauver(tcl.tracer_centrees_reduites(z_par_variable), NOM_FIGURE_Q23)
    print(f"Q23 lois de Z_n pour chaque caractéristique : figures/{NOM_FIGURE_Q23}.png et .pdf")


def question_24(campagne: Campagne) -> None:
    """
    Distance de Kolmogorov d = max |F_Z(t) − Φ(t)| : elle vaut 0 si et seulement si Z suit N(0, 1), elle est
    toujours entre 0 et 1, et comme Z_n est centrée et réduite, elle se compare d'une caractéristique à l'autre.
    Les lois de Z_n étant construites par des tirages, même une loi exactement normale donnerait d > 0 : sous
    le seuil du hasard, l'écart restant ne se distingue plus de ce bruit.
    """
    tirage_normal = np.random.default_rng(GRAINE_TIRAGES).standard_normal(NB_REPETITIONS)

    print("Q24 mesure de la proximité à N(0, 1) : distance de Kolmogorov d = max |F_Z(t) − Φ(t)|")
    print(f"    seuil du hasard pour {NB_REPETITIONS} tirages (95 %) : {calculer_seuil_du_hasard(NB_REPETITIONS):.4f}")
    print(f"    contrôle : {NB_REPETITIONS} tirages d'une vraie loi normale donnent "
          f"d = {mesurer_distance_a_la_loi_normale(tirage_normal):.4f}")


def question_25(campagne: Campagne) -> None:
    """Distance de Kolmogorov entre Z_n et N(0, 1), pour chaque caractéristique et chaque n."""
    seuil = calculer_seuil_du_hasard(NB_REPETITIONS)
    distances_par_variable = {}
    for variable in VARIABLES_SECTION_3_2:
        valeurs = obtenir_valeurs_par_foret(campagne, variable)
        distances_par_variable[variable] = [mesurer_distance_a_la_loi_normale(tirer_z(valeurs, n)) for n in TAILLES_N]

    print(f"Q25 distance de Kolmogorov entre Z_n et N(0, 1) (seuil du hasard : {seuil:.4f})")
    print(f"    {'variable':<10}" + "".join(f"{'n=' + str(n):>9}" for n in TAILLES_N))
    for variable, distances in distances_par_variable.items():
        print(f"    {couples.NOMS_COURTS[variable]:<10}" + "".join(f"{distance:>9.4f}" for distance in distances))
    sauver(tcl.tracer_distances(distances_par_variable, TAILLES_N, seuil), NOM_FIGURE_Q25)
    print(f"    figure : figures/{NOM_FIGURE_Q25}.png et .pdf")


def question_26(campagne: Campagne) -> None:
    """
    Pour des variables indépendantes de même loi, d'asymétrie γ, l'asymétrie de Z_n vaut γ / √n : plus la loi
    initiale est asymétrique, plus il faut de termes pour l'effacer. Un atome (la hauteur S) laisse aussi Z_n
    sur un nombre limité de valeurs, ce qui l'éloigne d'une loi continue tant que n est petit.
    """
    print("Q26 asymétrie de Z_n : observée, et prévue par γ / √n")
    print(f"    {'variable':<10}{'γ':>7}" + "".join(f"{'n=' + str(n):>15}" for n in TAILLES_N))
    for variable in VARIABLES_SECTION_3_2:
        valeurs = obtenir_valeurs_par_foret(campagne, variable)
        asymetrie_initiale = calculer_asymetrie(valeurs.ravel())
        colonnes = "".join(f"{calculer_asymetrie(tirer_z(valeurs, n)):>8.2f} /{asymetrie_initiale / np.sqrt(n):>5.2f}"
                           for n in TAILLES_N)
        print(f"    {couples.NOMS_COURTS[variable]:<10}{asymetrie_initiale:>7.2f}{colonnes}")


def question_27(campagne: Campagne) -> None:
    """
    N_k suit la loi uniforme sur les arbres de la forêt k. Les forêts ont les mêmes réglages, mais pas les mêmes
    arbres : les N_k n'ont donc pas exactement la même loi, seulement des lois voisines.
    """
    valeurs = obtenir_valeurs_par_foret(campagne, VARIABLE_TCL)
    esperances = valeurs.mean(axis=1)
    ecarts_types = valeurs.std(axis=1)
    plus_grand_ecart = max(stats.ks_2samp(valeurs[0], valeurs[foret]).statistic for foret in range(1, len(valeurs)))

    print("Q27 les N_k ont-ils la même loi ?")
    print(f"    {'terme':<10}{'E':>10}{'σ':>10}{'médiane':>10}{'asymétrie':>11}")
    for foret in range(NB_FORETS_COMPAREES_Q27):
        moments = calculer_moments(valeurs[foret])
        print(f"    {'N_' + str(foret + 1):<10}{moments.esperance:>10.1f}{moments.ecart_type:>10.1f}"
              f"{np.median(valeurs[foret]):>10.1f}{calculer_asymetrie(valeurs[foret]):>11.2f}")
    print(f"    sur les {len(valeurs)} forêts : E(N_k) entre {esperances.min():.1f} et {esperances.max():.1f}, "
          f"σ(N_k) entre {ecarts_types.min():.1f} et {ecarts_types.max():.1f}")
    print(f"    plus grand écart entre la fonction de répartition de N_1 et celle d'un autre N_k : "
          f"{plus_grand_ecart:.3f}")
    sauver(tcl.tracer_lois_des_forets(valeurs, NB_FORETS_COMPAREES_Q27, VARIABLE_TCL), NOM_FIGURE_Q27)
    print(f"    figure : figures/{NOM_FIGURE_Q27}.png et .pdf")


def question_28(campagne: Campagne) -> None:
    """
    Le TCL du cours demande des variables indépendantes, de même loi, de variance finie. L'indépendance et la
    variance finie sont acquises ; la même loi ne l'est pas (question 27). Des versions du TCL admettent des lois
    différentes, pourvu qu'aucun terme ne pèse à lui seul dans la variance de la somme. On le vérifie, puis on
    compare avec des tirages indépendants de même loi : celle de tous les arbres des forêts réunis.
    """
    valeurs = obtenir_valeurs_par_foret(campagne, VARIABLE_TCL)
    n = TAILLES_N[-1]
    variances = valeurs[:n].var(axis=1)
    toutes_forets_reunies = np.broadcast_to(valeurs.ravel(), (n, valeurs.size))
    seuil = calculer_seuil_du_hasard(NB_REPETITIONS)

    print("Q28 hypothèses du TCL dans notre expérience")
    print("    indépendance : oui, chaque arbre est tiré sans tenir compte des autres")
    print("    variance finie : oui, le nombre de nœuds est borné par le simulateur")
    print("    même loi : non, chaque N_k a la loi de sa forêt (question 27)")
    print(f"    part du plus grand V(N_k) dans V(N_1) + ... + V(N_{n}) : {variances.max() / variances.sum():.3f}")
    print(f"    distance à N(0, 1) pour n = {n} (seuil du hasard : {seuil:.4f}) :")
    print(f"      avec la loi de chaque forêt   : {mesurer_distance_a_la_loi_normale(tirer_z(valeurs, n)):.4f}")
    print(f"      avec une même loi pour tous   : "
          f"{mesurer_distance_a_la_loi_normale(tirer_z(toutes_forets_reunies, n)):.4f}")


def tirer_z_avec_recopie(valeurs_par_foret, n: int, proba_recopie: float):
    """
    Z_n quand les termes peuvent recopier le précédent. Les moments exacts de M_n ne sont plus ceux de termes
    indépendants : on centre et on réduit avec l'espérance et l'écart-type observés sur les tirages.
    """
    moyennes = tirer_moyennes(valeurs_par_foret, n, NB_REPETITIONS, GRAINE_TIRAGES, proba_recopie)
    return centrer_reduire(moyennes, calculer_moments(moyennes))


def nommer_recopie(proba_recopie: float) -> str:
    """« p = 0,5 » : le nom d'une expérience dans les tableaux et les figures."""
    return f"p = {ecrire_a_la_francaise(proba_recopie, decimales=1)}"


def question_29(campagne: Campagne) -> None:
    """
    Nouvelle expérience : N_1 est tiré dans la forêt 1 ; ensuite, pour chaque k, avec la probabilité p on
    recopie N_(k−1), sinon on tire un arbre de la forêt k. Deux termes voisins sont alors le même arbre avec une
    probabilité au moins p : savoir N_(k−1) renseigne sur N_k, les variables ne sont plus indépendantes.
    """
    valeurs = obtenir_valeurs_par_foret(campagne, VARIABLE_TCL)
    print("Q29 expérience dépendante : chaque terme recopie le précédent avec la probabilité p")
    print(f"    {'p':<10}{'ρ(N_1, N_2) observé':>22}")
    for proba_recopie in PROBAS_RECOPIE:
        termes = tirer_termes(valeurs, NB_TERMES_Q29, NB_REPETITIONS, GRAINE_TIRAGES, proba_recopie)
        print(f"    {nommer_recopie(proba_recopie):<10}{calculer_correlation(termes[:, 0], termes[:, 1]):>22.3f}")


def question_30(campagne: Campagne) -> None:
    """
    Lois de Z_n dans l'expérience dépendante, une ligne par valeur de p. La ligne p = 0 reprend les tirages de
    l'expérience indépendante, mais réduits avec les moments observés : ses distances diffèrent un peu de
    celles de la question 25, qui utilise les moments exacts.
    """
    valeurs = obtenir_valeurs_par_foret(campagne, VARIABLE_TCL)
    z_par_recopie = {nommer_recopie(proba_recopie): {n: tirer_z_avec_recopie(valeurs, n, proba_recopie)
                                                     for n in TAILLES_N}
                     for proba_recopie in PROBAS_RECOPIE}

    print(f"Q30 distance de Kolmogorov entre Z_n et N(0, 1) (seuil du hasard : "
          f"{calculer_seuil_du_hasard(NB_REPETITIONS):.4f})")
    print(f"    {'':<10}" + "".join(f"{'n=' + str(n):>9}" for n in TAILLES_N))
    for nom, z_par_n in z_par_recopie.items():
        print(f"    {nom:<10}" + "".join(f"{mesurer_distance_a_la_loi_normale(z):>9.4f}" for z in z_par_n.values()))
    sauver(tcl.tracer_centrees_reduites(z_par_recopie), NOM_FIGURE_Q30)
    print(f"    figure : figures/{NOM_FIGURE_Q30}.png et .pdf")


def question_31(campagne: Campagne) -> None:
    """
    Plus les termes se recopient, moins il y a de tirages réellement différents parmi les n : σ(M_n) baisse
    moins vite que σ / √n, et la loi de Z_n reste celle d'une moyenne de peu de termes. Avec p = 1, M_n est un
    seul arbre, et le TCL ne s'applique plus du tout.
    """
    valeurs = obtenir_valeurs_par_foret(campagne, VARIABLE_TCL)
    n = TAILLES_N[-1]
    ecart_type_independant = calculer_moments_de_la_moyenne(valeurs, n).ecart_type

    print(f"Q31 rôle de l'indépendance, pour n = {n}")
    print(f"    {'p':<10}{'σ(M_n)':>10}{'σ(M_n) / σ indépendant':>25}{'d à N(0, 1)':>14}")
    for proba_recopie in PROBAS_RECOPIE:
        moyennes = tirer_moyennes(valeurs, n, NB_REPETITIONS, GRAINE_TIRAGES, proba_recopie)
        ecart_type = calculer_moments(moyennes).ecart_type
        distance = mesurer_distance_a_la_loi_normale(tirer_z_avec_recopie(valeurs, n, proba_recopie))
        print(f"    {nommer_recopie(proba_recopie):<10}{ecart_type:>10.1f}{ecart_type / ecart_type_independant:>25.2f}"
              f"{distance:>14.4f}")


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
    12: question_12,
    13: question_13,
    14: question_14,
    15: question_15,
    16: question_16,
    17: question_17,
    18: question_18,
    19: question_19,
    20: question_20,
    21: question_21,
    22: question_22,
    23: question_23,
    24: question_24,
    25: question_25,
    26: question_26,
    27: question_27,
    28: question_28,
    29: question_29,
    30: question_30,
    31: question_31,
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
    try:
        for rang, numero in enumerate(numeros):
            if rang > 0:
                print()
            QUESTIONS[numero](campagne)
    except (OSError, ValueError) as erreur:
        print(f"impossible de produire les données de la question {numero} : {erreur}", file=sys.stderr)
        return 1
    return 0


# === Programme principal ===

if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
