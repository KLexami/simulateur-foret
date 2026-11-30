/*
 * main.c
 * Le programme foret. Il se pilote par une sous-commande suivie de ses arguments et de ses options :
 *
 *   foret simuler  [--K n] [--E n] [--A x] [--S n] [--R n] [--graine n] [--identique 0|1]
 *                  [--sauver 0|1] [--sortie prefixe]
 *   foret arbre    [--essence nom] [--S n] [--graine n] [--duree s] [--sortie prefixe]
 *   foret dessiner fichier.txt [--duree s] [--sortie prefixe]
 *   foret afficher fichier.txt
 *   foret stats    fichier.csv colonne [--classes n] [--svg fichier]
 *
 * Chaque sous-commande décrit ses options dans une table. La table se termine par une option sans nom.
 */

/* === Inclusions === */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>

#include "alea.h"
#include "arbre.h"
#include "croissance.h"
#include "foret.h"
#include "statistiques.h"
#include "dessin.h"

/* === Constantes === */

#define NB_OPTIONS_MAX 10
#define PREFIXE_OPTION "--"
#define BASE_DECIMALE 10

/* Valeurs par défaut des sous-commandes arbre, dessiner et stats. */
#define ESSENCE_PAR_DEFAUT "standard"
#define SAISONS_PAR_DEFAUT 30
#define GRAINE_PAR_DEFAUT 1
#define DUREE_SAISON_PAR_DEFAUT 0.5
#define NB_CLASSES_PAR_DEFAUT 20
#define PREFIXE_ARBRE "arbre"
#define PREFIXE_DESSIN "dessin"
#define FICHIER_HISTOGRAMME "histogramme.svg"

/* Position et taille du pied d'un arbre seul. */
#define X_PIED 0
#define HAUTEUR_PIED 1

/* === Types === */

/* Le type de la valeur d'une option. Un TEXTE est copié dans un tableau de LONGUEUR_PREFIXE caractères. */
typedef enum e_type_option
{
    ENTIER,
    REEL,
    TEXTE
} t_type_option;

/* Une option « --nom valeur », et l'adresse de la variable qui reçoit sa valeur. */
typedef struct s_option
{
    const char *nom;
    t_type_option type;
    void *adresse;
} t_option;

/*
 * Une sous-commande : son nom, le nombre d'arguments qu'elle attend avant ses options, et la fonction qui l'exécute.
 * Cette fonction reçoit les arguments, puis les mots qui suivent : les paires « --nom valeur ».
 */
typedef struct s_commande
{
    const char *nom;
    int nb_arguments;
    int (*executer)(char *arguments[], int nb_mots, char *mots[]);
} t_commande;

/* === Prototypes === */

static void printUsage(void);
static int parseValue(const char *texte, t_option *option);
static t_option *findOption(t_option options[NB_OPTIONS_MAX], const char *mot);
static int parseOptions(int nb_mots, char *mots[], t_option options[NB_OPTIONS_MAX]);
static void drawTreeFiles(t_arbre arbre, const char *prefixe, double duree_saison);
static int runSimulate(char *arguments[], int nb_mots, char *mots[]);
static int runTree(char *arguments[], int nb_mots, char *mots[]);
static int runDraw(char *arguments[], int nb_mots, char *mots[]);
static int runDisplay(char *arguments[], int nb_mots, char *mots[]);
static int runStats(char *arguments[], int nb_mots, char *mots[]);

/* === Variables === */

static const t_commande COMMANDES[] = {
    {"simuler", 0, runSimulate},
    {"arbre", 0, runTree},
    {"dessiner", 1, runDraw},
    {"afficher", 1, runDisplay},
    {"stats", 2, runStats},
};

/* === Fonctions === */

static void printUsage(void)
{
    printf("usage :\n"
           "  foret simuler  [--K n] [--E n] [--A x] [--S n] [--R n] [--graine n] [--identique 0|1]\n"
           "                 [--sauver 0|1] [--sortie prefixe]\n"
           "      simule R forets et ecrit <prefixe>_arbres.csv et <prefixe>_forets.csv\n"
           "      (--sauver 1 : chaque foret aussi en texte, <prefixe>_foret_<r>.txt)\n"
           "  foret arbre    [--essence standard|cypres|saule_pleureur|cedre] [--S n] [--graine n]\n"
           "                 [--duree s] [--sortie prefixe]\n"
           "      fait pousser un arbre seul ; ecrit <prefixe>.txt, .svg, _animation.svg et .html\n"
           "  foret dessiner fichier.txt [--duree s] [--sortie prefixe]\n"
           "      dessine un arbre lu dans un fichier : <prefixe>.svg, _animation.svg et .html\n"
           "  foret afficher fichier.txt\n"
           "      affiche les rameaux d'un arbre lu dans un fichier\n"
           "  foret stats    fichier.csv colonne [--classes n] [--svg fichier]\n"
           "      resume et histogramme d'une colonne d'un fichier CSV (separateur ';')\n");
}

/*
 * Range la valeur écrite dans le texte dans la variable de l'option.
 * Renvoie 0 si le texte n'est pas une valeur valide pour cette option.
 */
static int parseValue(const char *texte, t_option *option)
{
    char *fin;

    errno = 0;
    if (option->type == ENTIER)
    {
        long valeur = strtol(texte, &fin, BASE_DECIMALE);

        if (fin == texte || *fin != '\0' || errno != 0 || valeur < INT_MIN || valeur > INT_MAX)
        {
            return 0;
        }
        *(int *) option->adresse = (int) valeur;
    }
    else if (option->type == REEL)
    {
        double valeur = strtod(texte, &fin);

        if (fin == texte || *fin != '\0' || errno != 0)
        {
            return 0;
        }
        *(double *) option->adresse = valeur;
    }
    else
    {
        if (strlen(texte) >= LONGUEUR_PREFIXE)
        {
            return 0;
        }
        strcpy((char *) option->adresse, texte);
    }

    return 1;
}

/* Renvoie l'option dont le mot est le nom précédé de « -- », ou NULL. */
static t_option *findOption(t_option options[NB_OPTIONS_MAX], const char *mot)
{
    size_t longueur_prefixe = strlen(PREFIXE_OPTION);

    if (strncmp(mot, PREFIXE_OPTION, longueur_prefixe) != 0)
    {
        return NULL;
    }
    for (int i = 0; i < NB_OPTIONS_MAX && options[i].nom != NULL; i++)
    {
        if (strcmp(mot + longueur_prefixe, options[i].nom) == 0)
        {
            return &options[i];
        }
    }

    return NULL;
}

/*
 * Lit les paires « --nom valeur ».
 * Renvoie 0, après un message, si une option est inconnue, sans valeur ou invalide.
 */
static int parseOptions(int nb_mots, char *mots[], t_option options[NB_OPTIONS_MAX])
{
    for (int i = 0; i < nb_mots; i += 2)
    {
        t_option *option = findOption(options, mots[i]);

        if (option == NULL)
        {
            fprintf(stderr, "option inconnue : %s\n", mots[i]);
            return 0;
        }
        if (i + 1 >= nb_mots)
        {
            fprintf(stderr, "valeur manquante pour %s\n", mots[i]);
            return 0;
        }
        if (!parseValue(mots[i + 1], option))
        {
            fprintf(stderr, "valeur invalide pour %s : %s\n", mots[i], mots[i + 1]);
            return 0;
        }
    }

    return 1;
}

/* Écrit les dessins d'un arbre : <prefixe>.svg, <prefixe>_animation.svg et <prefixe>.html. */
static void drawTreeFiles(t_arbre arbre, const char *prefixe, double duree_saison)
{
    char nom_fichier[LONGUEUR_NOM_FICHIER];

    snprintf(nom_fichier, sizeof nom_fichier, "%s.svg", prefixe);
    drawSvg(arbre.pied, nom_fichier);
    printf("  dessin    : %s\n", nom_fichier);

    snprintf(nom_fichier, sizeof nom_fichier, "%s_animation.svg", prefixe);
    animateSvg(arbre.pied, nom_fichier, duree_saison);
    printf("  animation : %s\n", nom_fichier);

    snprintf(nom_fichier, sizeof nom_fichier, "%s.html", prefixe);
    drawHtml(arbre.pied, nom_fichier);
    printf("  page html : %s\n", nom_fichier);
}

static int runSimulate(char *arguments[], int nb_mots, char *mots[])
{
    t_campagne campagne = createCampaign();
    t_option options[NB_OPTIONS_MAX] = {
        {"K", ENTIER, &campagne.K},
        {"E", ENTIER, &campagne.E},
        {"A", REEL, &campagne.A},
        {"S", ENTIER, &campagne.S},
        {"R", ENTIER, &campagne.R},
        {"graine", ENTIER, &campagne.graine},
        {"identique", ENTIER, &campagne.identique},
        {"sauver", ENTIER, &campagne.sauver},
        {"sortie", TEXTE, campagne.prefixe},
    };
    int reglages_valides;

    (void) arguments;
    if (!parseOptions(nb_mots, mots, options))
    {
        return EXIT_FAILURE;
    }

    reglages_valides = campagne.K >= 1 && campagne.E >= 1 && campagne.S >= 0 && campagne.R >= 1
                       && campagne.A >= 0 && campagne.A <= 1
                       && (campagne.identique == 0 || campagne.identique == 1)
                       && (campagne.sauver == 0 || campagne.sauver == 1);
    if (!reglages_valides)
    {
        fprintf(stderr, "reglages invalides : K, E et R >= 1, S >= 0, 0 <= A <= 1, "
                        "identique et sauver valent 0 ou 1\n");
        return EXIT_FAILURE;
    }

    if (!runCampaign(campagne))
    {
        fprintf(stderr, "impossible de creer les fichiers %s_*\n", campagne.prefixe);
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

static int runTree(char *arguments[], int nb_mots, char *mots[])
{
    char nom_essence[LONGUEUR_PREFIXE] = ESSENCE_PAR_DEFAUT;
    char prefixe[LONGUEUR_PREFIXE] = PREFIXE_ARBRE;
    int nb_saisons = SAISONS_PAR_DEFAUT;
    int graine = GRAINE_PAR_DEFAUT;
    double duree_saison = DUREE_SAISON_PAR_DEFAUT;
    t_option options[NB_OPTIONS_MAX] = {
        {"essence", TEXTE, nom_essence},
        {"S", ENTIER, &nb_saisons},
        {"graine", ENTIER, &graine},
        {"duree", REEL, &duree_saison},
        {"sortie", TEXTE, prefixe},
    };
    char nom_fichier[LONGUEUR_NOM_FICHIER];
    t_essence essence;
    t_arbre arbre;

    (void) arguments;
    if (!parseOptions(nb_mots, mots, options))
    {
        return EXIT_FAILURE;
    }
    if (!findSpecies(nom_essence, &essence))
    {
        fprintf(stderr, "essence inconnue : %s (standard, cypres, saule_pleureur ou cedre)\n", nom_essence);
        return EXIT_FAILURE;
    }
    if (nb_saisons < 0 || duree_saison <= 0)
    {
        fprintf(stderr, "reglages invalides : S >= 0 et duree > 0\n");
        return EXIT_FAILURE;
    }

    randomInit(graine);
    arbre = createTree(X_PIED, HAUTEUR_PIED);
    growTree(&arbre, nb_saisons, &essence);
    printf("%s, graine %d, %d saisons : %d rameaux\n", essence.nom, graine, nb_saisons, arbre.nb_rameaux);

    snprintf(nom_fichier, sizeof nom_fichier, "%s.txt", prefixe);
    if (!saveTree(arbre, nom_fichier))
    {
        freeBranches(arbre.pied);
        return EXIT_FAILURE;
    }
    printf("  arbre     : %s\n", nom_fichier);
    drawTreeFiles(arbre, prefixe, duree_saison);

    freeBranches(arbre.pied);
    return EXIT_SUCCESS;
}

static int runDraw(char *arguments[], int nb_mots, char *mots[])
{
    const char *fichier_arbre = arguments[0];
    char prefixe[LONGUEUR_PREFIXE] = PREFIXE_DESSIN;
    double duree_saison = DUREE_SAISON_PAR_DEFAUT;
    t_option options[NB_OPTIONS_MAX] = {
        {"duree", REEL, &duree_saison},
        {"sortie", TEXTE, prefixe},
    };
    t_arbre arbre;

    if (!parseOptions(nb_mots, mots, options))
    {
        return EXIT_FAILURE;
    }
    if (duree_saison <= 0)
    {
        fprintf(stderr, "reglage invalide : duree > 0\n");
        return EXIT_FAILURE;
    }

    arbre = readTree(fichier_arbre);
    printf("%s : %d rameaux\n", fichier_arbre, arbre.nb_rameaux);
    drawTreeFiles(arbre, prefixe, duree_saison);

    freeBranches(arbre.pied);
    return EXIT_SUCCESS;
}

static int runDisplay(char *arguments[], int nb_mots, char *mots[])
{
    t_option aucune_option[NB_OPTIONS_MAX] = {{NULL, ENTIER, NULL}};
    t_arbre arbre;

    if (!parseOptions(nb_mots, mots, aucune_option))
    {
        return EXIT_FAILURE;
    }

    arbre = readTree(arguments[0]);
    displayTree(arbre);

    freeBranches(arbre.pied);
    return EXIT_SUCCESS;
}

/* Si la colonne ne peut pas être lue, readColumn a déjà expliqué pourquoi. */
static int runStats(char *arguments[], int nb_mots, char *mots[])
{
    const char *fichier_csv = arguments[0];
    const char *colonne = arguments[1];
    char fichier_svg[LONGUEUR_PREFIXE] = FICHIER_HISTOGRAMME;
    int nb_classes = NB_CLASSES_PAR_DEFAUT;
    t_option options[NB_OPTIONS_MAX] = {
        {"classes", ENTIER, &nb_classes},
        {"svg", TEXTE, fichier_svg},
    };
    double minimum, largeur;
    double *valeurs;
    int *effectifs;
    int nb_valeurs;

    if (!parseOptions(nb_mots, mots, options))
    {
        return EXIT_FAILURE;
    }
    if (nb_classes < 1)
    {
        fprintf(stderr, "reglage invalide : classes >= 1\n");
        return EXIT_FAILURE;
    }

    valeurs = readColumn(fichier_csv, colonne, &nb_valeurs);
    if (valeurs == NULL)
    {
        return EXIT_FAILURE;
    }
    if (nb_valeurs == 0)
    {
        fprintf(stderr, "%s : aucune valeur dans la colonne %s\n", fichier_csv, colonne);
        free(valeurs);
        return EXIT_FAILURE;
    }

    displaySummary(valeurs, nb_valeurs);
    effectifs = computeHistogram(valeurs, nb_valeurs, nb_classes, &minimum, &largeur);
    displayHistogram(effectifs, nb_classes, minimum, largeur);
    histoToSVG(effectifs, nb_classes, minimum, largeur, colonne, fichier_svg);

    free(effectifs);
    free(valeurs);
    return EXIT_SUCCESS;
}

/* === Programme principal === */

/* argv[1] est la sous-commande ; viennent ensuite ses arguments, puis ses options. */
int main(int argc, char *argv[])
{
    int nb_commandes = sizeof COMMANDES / sizeof COMMANDES[0];
    const char *demande;

    if (argc < 2)
    {
        printUsage();
        return EXIT_FAILURE;
    }

    demande = argv[1];
    for (int i = 0; i < nb_commandes; i++)
    {
        const t_commande *commande = &COMMANDES[i];
        char **arguments = argv + 2;
        int nb_mots_apres = argc - 2;

        if (strcmp(demande, commande->nom) != 0)
        {
            continue;
        }
        if (nb_mots_apres < commande->nb_arguments)
        {
            fprintf(stderr, "%s : %d argument(s) attendu(s)\n\n", commande->nom, commande->nb_arguments);
            printUsage();
            return EXIT_FAILURE;
        }
        return commande->executer(arguments, nb_mots_apres - commande->nb_arguments,
                                  arguments + commande->nb_arguments);
    }

    printUsage();
    if (strcmp(demande, "aide") == 0 || strcmp(demande, "--help") == 0)
    {
        return EXIT_SUCCESS;
    }
    return EXIT_FAILURE;
}
