"""
Point d'entrée des analyses du projet de probabilités. Chaque section du sujet est une sous-commande :

    uv run main.py lois                    section 2.1, sur la campagne foret_base
    uv run main.py lois --prefixe autre    la même analyse sur data/autre_arbres.csv

Les données sont produites par le simulateur, depuis la racine du dépôt :
    ./build/foret simuler --K 500 --S 60 --A 0.25 --E 3 --R 1 --graine 1 --sortie analyse/data/foret_base
"""

# === Imports ===

import argparse
import sys

import lois
from donnees import lire_campagne
from graphiques import appliquer_style

# === Constantes ===

# Sous-commande -> (module de la section, préfixe des données par défaut, description).
SECTIONS = {
    "lois": (lois, lois.PREFIXE, "section 2.1 : lois des caractéristiques des arbres"),
}

# === Fonctions ===


def lire_arguments(arguments: list[str]) -> argparse.Namespace:
    """Lit la sous-commande et le préfixe des données."""
    analyseur = argparse.ArgumentParser(description="Analyses du projet de probabilités.")
    sous_commandes = analyseur.add_subparsers(dest="section", required=True)
    for nom, (_, prefixe_par_defaut, description) in SECTIONS.items():
        sous_commande = sous_commandes.add_parser(nom, help=description)
        sous_commande.add_argument("--prefixe", default=prefixe_par_defaut,
                                   help=f"données lues dans data/<prefixe>_arbres.csv (défaut : {prefixe_par_defaut})")
    return analyseur.parse_args(arguments)


def main(arguments: list[str]) -> int:
    parametres = lire_arguments(arguments)
    module, _, _ = SECTIONS[parametres.section]

    try:
        campagne = lire_campagne(parametres.prefixe)
    except (OSError, ValueError) as erreur:
        print(f"impossible de lire les données : {erreur}", file=sys.stderr)
        return 1

    appliquer_style()
    module.executer(campagne)
    return 0


# === Programme principal ===

if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
