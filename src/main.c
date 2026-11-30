/* main.c : le programme foret, piloté par des sous-commandes
 *
 *   foret simuler  [--K n] [--E n] [--A x] [--S n] [--R n] [--graine n] [--identique 0|1] [--sauver 0|1] [--sortie prefixe]
 *   foret arbre    [--essence nom] [--S n] [--graine n] [--duree s] [--sortie prefixe]
 *   foret dessiner fichier.txt [--duree s] [--sortie prefixe]
 *   foret afficher fichier.txt
 *   foret stats    fichier.csv colonne [--classes n] [--svg fichier]
 *
 * Constantes :
 * - LONGUEUR_FICHIER : longueur d'un nom de fichier, préfixe et suffixe compris ;
 * - NB_OPTIONS_MAX : taille des tables d'options ; une table se termine au premier nom NULL.
 */

/* ---------------------------------------------------------------- inclusions */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#include "alea.h"
#include "arbre.h"
#include "croissance.h"
#include "foret.h"
#include "statistiques.h"
#include "dessin.h"

/* ---------------------------------------------------------------- constantes */

#define LONGUEUR_FICHIER (LONGUEUR_NOM + 32)
#define NB_OPTIONS_MAX 10

/* ---------------------------------------------------------------- types */

/** @brief le type de la valeur d'une option ; un TEXTE est copié dans un tableau de LONGUEUR_NOM caractères */
typedef enum e_type_option
{
    ENTIER,
    REEL,
    TEXTE
} t_type_option;

/** @brief une option « --nom valeur » et la variable qui reçoit sa valeur */
typedef struct s_option
{
    const char *nom;
    t_type_option type;
    void *adresse;
} t_option;

/** @brief une sous-commande : son nom, le nombre d'arguments avant les options, sa fonction */
typedef struct s_commande
{
    const char *nom;
    int nb_arguments;
    int (*executer)(char *arguments[], int argc, char *argv[]);
} t_commande;

/* ---------------------------------------------------------------- prototypes */

static void printUsage(void);
static int parseValue(const char *texte, t_option *o);
static int parseOptions(int argc, char *argv[], t_option options[NB_OPTIONS_MAX]);
static void drawTreeFiles(t_arbre a, const char *prefixe, double duree);
static int runSimulate(char *arguments[], int argc, char *argv[]);
static int runTree(char *arguments[], int argc, char *argv[]);
static int runDraw(char *arguments[], int argc, char *argv[]);
static int runDisplay(char *arguments[], int argc, char *argv[]);
static int runStats(char *arguments[], int argc, char *argv[]);

/* ---------------------------------------------------------------- variables */

static const t_commande commandes[] = {
    {"simuler", 0, runSimulate},
    {"arbre", 0, runTree},
    {"dessiner", 1, runDraw},
    {"afficher", 1, runDisplay},
    {"stats", 2, runStats},
};

/* ---------------------------------------------------------------- fonctions */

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

/* range dans la variable de l'option la valeur écrite dans texte ; 0 si texte n'est pas une valeur valide */
static int parseValue(const char *texte, t_option *o)
{
    char *fin;

    errno = 0;
    if (o->type == ENTIER)
    {
        long v = strtol(texte, &fin, 10);

        if (*fin != '\0' || fin == texte || errno != 0 || v < -2147483647L || v > 2147483647L)
        {
            return 0;
        }
        *(int *) o->adresse = (int) v;
    }
    else if (o->type == REEL)
    {
        double v = strtod(texte, &fin);

        if (*fin != '\0' || fin == texte || errno != 0)
        {
            return 0;
        }
        *(double *) o->adresse = v;
    }
    else
    {
        if (strlen(texte) >= LONGUEUR_NOM)
        {
            return 0;
        }
        strcpy((char *) o->adresse, texte);
    }

    return 1;
}

/* lit les options « --nom valeur » de argv (la table se termine au premier nom NULL) ; 0 (et un message) si une option est inconnue, sans valeur ou invalide */
static int parseOptions(int argc, char *argv[], t_option options[NB_OPTIONS_MAX])
{
    for (int i = 0; i < argc; i += 2)
    {
        t_option *o = NULL;

        for (int j = 0; j < NB_OPTIONS_MAX && options[j].nom != NULL && o == NULL; j++)
        {
            if (strncmp(argv[i], "--", 2) == 0 && strcmp(argv[i] + 2, options[j].nom) == 0)
            {
                o = &options[j];
            }
        }
        if (o == NULL)
        {
            fprintf(stderr, "option inconnue : %s\n", argv[i]);
            return 0;
        }
        if (i + 1 >= argc)
        {
            fprintf(stderr, "valeur manquante pour %s\n", argv[i]);
            return 0;
        }
        if (!parseValue(argv[i + 1], o))
        {
            fprintf(stderr, "valeur invalide pour %s : %s\n", argv[i], argv[i + 1]);
            return 0;
        }
    }

    return 1;
}

/* écrit les dessins d'un arbre dans <prefixe>.svg, <prefixe>_animation.svg et <prefixe>.html */
static void drawTreeFiles(t_arbre a, const char *prefixe, double duree)
{
    char fichier[LONGUEUR_FICHIER];

    snprintf(fichier, sizeof fichier, "%s.svg", prefixe);
    drawSvg(a.pied, fichier);
    printf("  dessin    : %s\n", fichier);
    snprintf(fichier, sizeof fichier, "%s_animation.svg", prefixe);
    animateSvg(a.pied, fichier, duree);
    printf("  animation : %s\n", fichier);
    snprintf(fichier, sizeof fichier, "%s.html", prefixe);
    drawHtml(a.pied, fichier);
    printf("  page html : %s\n", fichier);
}

static int runSimulate(char *arguments[], int argc, char *argv[])
{
    t_campagne c = createCampaign();
    t_option options[NB_OPTIONS_MAX] = {
        {"K", ENTIER, &c.K}, {"E", ENTIER, &c.E}, {"A", REEL, &c.A}, {"S", ENTIER, &c.S},
        {"R", ENTIER, &c.R}, {"graine", ENTIER, &c.graine}, {"identique", ENTIER, &c.identique},
        {"sauver", ENTIER, &c.sauver}, {"sortie", TEXTE, c.sortie},
    };

    (void) arguments;
    if (!parseOptions(argc, argv, options))
    {
        return EXIT_FAILURE;
    }
    if (c.K < 1 || c.E < 1 || c.S < 0 || c.R < 1 || c.A < 0 || c.A > 1
        || (c.identique != 0 && c.identique != 1) || (c.sauver != 0 && c.sauver != 1))
    {
        fprintf(stderr, "reglages invalides : K, E et R >= 1, S >= 0, 0 <= A <= 1, identique et sauver valent 0 ou 1\n");
        return EXIT_FAILURE;
    }
    if (!runCampaign(c))
    {
        fprintf(stderr, "impossible de creer les fichiers %s_*\n", c.sortie);
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

static int runTree(char *arguments[], int argc, char *argv[])
{
    char nom_essence[LONGUEUR_NOM] = "standard";
    char sortie[LONGUEUR_NOM] = "arbre";
    int S = 30, graine = 1;
    double duree = 0.5;
    t_option options[NB_OPTIONS_MAX] = {
        {"essence", TEXTE, nom_essence}, {"S", ENTIER, &S}, {"graine", ENTIER, &graine},
        {"duree", REEL, &duree}, {"sortie", TEXTE, sortie},
    };
    char fichier[LONGUEUR_FICHIER];
    t_essence e;
    t_arbre a;

    (void) arguments;
    if (!parseOptions(argc, argv, options))
    {
        return EXIT_FAILURE;
    }
    if (!findSpecies(nom_essence, &e))
    {
        fprintf(stderr, "essence inconnue : %s (standard, cypres, saule_pleureur ou cedre)\n", nom_essence);
        return EXIT_FAILURE;
    }
    if (S < 0 || duree <= 0)
    {
        fprintf(stderr, "reglages invalides : S >= 0 et duree > 0\n");
        return EXIT_FAILURE;
    }

    randomInit(graine);
    a = createTree(0, 1);
    growTree(&a, S, &e);
    printf("%s, graine %d, %d saisons : %d rameaux\n", e.nom, graine, S, a.nb_rameaux);
    snprintf(fichier, sizeof fichier, "%s.txt", sortie);
    if (!saveTree(a, fichier))
    {
        freeBranches(a.pied);
        return EXIT_FAILURE;
    }
    printf("  arbre     : %s\n", fichier);
    drawTreeFiles(a, sortie, duree);
    freeBranches(a.pied);

    return EXIT_SUCCESS;
}

static int runDraw(char *arguments[], int argc, char *argv[])
{
    char sortie[LONGUEUR_NOM] = "dessin";
    double duree = 0.5;
    t_option options[NB_OPTIONS_MAX] = {{"duree", REEL, &duree}, {"sortie", TEXTE, sortie}};
    t_arbre a;

    if (!parseOptions(argc, argv, options))
    {
        return EXIT_FAILURE;
    }
    if (duree <= 0)
    {
        fprintf(stderr, "reglage invalide : duree > 0\n");
        return EXIT_FAILURE;
    }

    a = readTree(arguments[0]);
    printf("%s : %d rameaux\n", arguments[0], a.nb_rameaux);
    drawTreeFiles(a, sortie, duree);
    freeBranches(a.pied);

    return EXIT_SUCCESS;
}

static int runDisplay(char *arguments[], int argc, char *argv[])
{
    t_option aucune[NB_OPTIONS_MAX] = {{NULL, ENTIER, NULL}};
    t_arbre a;

    if (!parseOptions(argc, argv, aucune))
    {
        return EXIT_FAILURE;
    }
    a = readTree(arguments[0]);
    displayTree(a);
    freeBranches(a.pied);

    return EXIT_SUCCESS;
}

/* si la colonne ne peut pas être lue, readColumn a déjà affiché le message */
static int runStats(char *arguments[], int argc, char *argv[])
{
    char svg[LONGUEUR_NOM] = "histogramme.svg";
    int nb_classes = 20;
    t_option options[NB_OPTIONS_MAX] = {{"classes", ENTIER, &nb_classes}, {"svg", TEXTE, svg}};
    double min, largeur;
    double *v;
    int *effectifs;
    int n;

    if (!parseOptions(argc, argv, options))
    {
        return EXIT_FAILURE;
    }
    if (nb_classes < 1)
    {
        fprintf(stderr, "reglage invalide : classes >= 1\n");
        return EXIT_FAILURE;
    }
    v = readColumn(arguments[0], arguments[1], &n);
    if (v == NULL)
    {
        return EXIT_FAILURE;
    }
    if (n == 0)
    {
        fprintf(stderr, "%s : aucune valeur dans la colonne %s\n", arguments[0], arguments[1]);
        free(v);
        return EXIT_FAILURE;
    }

    displaySummary(v, n);
    effectifs = computeHistogram(v, n, nb_classes, &min, &largeur);
    displayHistogram(effectifs, nb_classes, min, largeur);
    histoToSVG(effectifs, nb_classes, min, largeur, arguments[1], svg);

    free(effectifs);
    free(v);

    return EXIT_SUCCESS;
}

/* ---------------------------------------------------------------- programme */

int main(int argc, char *argv[])
{
    int nb_commandes = sizeof commandes / sizeof commandes[0];

    if (argc < 2)
    {
        printUsage();
        return EXIT_FAILURE;
    }
    for (int i = 0; i < nb_commandes; i++)
    {
        const t_commande *c = &commandes[i];

        if (strcmp(argv[1], c->nom) == 0)
        {
            if (argc - 2 < c->nb_arguments)
            {
                fprintf(stderr, "%s : %d argument(s) attendu(s)\n\n", c->nom, c->nb_arguments);
                printUsage();
                return EXIT_FAILURE;
            }
            /* arguments : argv[2 ..] ; options : la suite */
            return c->executer(argv + 2, argc - 2 - c->nb_arguments, argv + 2 + c->nb_arguments);
        }
    }

    printUsage();
    return strcmp(argv[1], "aide") == 0 || strcmp(argv[1], "--help") == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
