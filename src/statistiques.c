/*
 * statistiques.c
 * Lecture d'une colonne CSV, indicateurs, histogramme dans la console et en SVG.
 */

/* === Inclusions === */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "statistiques.h"

/* === Constantes === */

#define LONGUEUR_LIGNE 1024
#define CAPACITE_INITIALE 1024
#define SEPARATEUR ";"
#define DEBUT_COMMENTAIRE '#'
#define COLONNE_ABSENTE (-1)
#define NB_QUARTS 4

/* Dans la console, la barre de la classe la plus peuplée fait cette longueur. */
#define LARGEUR_BARRE_MAX 50

/* Dimensions du dessin SVG, en pixels : l'image, puis les marges autour de la zone des barres. */
#define SVG_LARGEUR 900
#define SVG_HAUTEUR 520
#define SVG_MARGE_GAUCHE 80
#define SVG_MARGE_DROITE 30
#define SVG_MARGE_HAUT 60
#define SVG_MARGE_BAS 80

/* Textes et graduations du dessin SVG. */
#define SVG_TAILLE_TEXTE 13
#define SVG_TAILLE_TITRE 18
#define SVG_Y_TITRE 32
#define SVG_Y_LEGENDE (SVG_HAUTEUR - 20)
#define SVG_NB_GRADUATIONS 5
#define SVG_NB_BORNES_MAX 10
#define SVG_ECART_GRADUATION 8
#define SVG_DECALAGE_GRADUATION 4
#define SVG_LONGUEUR_TRAIT_BORNE 6
#define SVG_ECART_BORNE 22
#define SVG_COULEUR_GRILLE "#DDDDDD"
#define SVG_COULEUR_BARRES "#4C8C5A"
#define SVG_COULEUR_LEGENDE "#555555"

/* === Prototypes locaux === */

static int readDataLine(FILE *fichier, char ligne[]);
static int findColumn(char entete[], const char *colonne);
static char *fieldOf(char ligne[], int numero_champ);
static int compareValues(const void *gauche, const void *droite);

/* === Fonctions locales === */

/* Lit la prochaine ligne qui n'est pas un commentaire, sans son retour à la ligne. Renvoie 0 à la fin du fichier. */
static int readDataLine(FILE *fichier, char ligne[])
{
    int ligne_lue = fgets(ligne, LONGUEUR_LIGNE, fichier) != NULL;

    while (ligne_lue && ligne[0] == DEBUT_COMMENTAIRE)
    {
        ligne_lue = fgets(ligne, LONGUEUR_LIGNE, fichier) != NULL;
    }
    if (ligne_lue)
    {
        ligne[strcspn(ligne, "\r\n")] = '\0';
    }

    return ligne_lue;
}

/* Renvoie le numéro de la colonne dans la ligne d'en-tête, ou COLONNE_ABSENTE. La ligne est découpée par strtok. */
static int findColumn(char entete[], const char *colonne)
{
    char *champ = strtok(entete, SEPARATEUR);

    for (int numero = 0; champ != NULL; numero++)
    {
        if (strcmp(champ, colonne) == 0)
        {
            return numero;
        }
        champ = strtok(NULL, SEPARATEUR);
    }

    return COLONNE_ABSENTE;
}

/*
 * Renvoie le champ numero_champ (à partir de 0) de la ligne, ou NULL s'il n'existe pas.
 * La ligne est découpée par strtok.
 */
static char *fieldOf(char ligne[], int numero_champ)
{
    char *champ = strtok(ligne, SEPARATEUR);

    for (int i = 0; i < numero_champ && champ != NULL; i++)
    {
        champ = strtok(NULL, SEPARATEUR);
    }

    return champ;
}

/* comparaison de deux réels pour qsort */
static int compareValues(const void *gauche, const void *droite)
{
    double a = *(const double *) gauche;
    double b = *(const double *) droite;

    return (a > b) - (a < b);
}

/* === Lecture === */

/* Le tableau des valeurs double de taille chaque fois qu'il est plein. */
double *readColumn(const char *nom_fichier, const char *colonne, int *p_nb_valeurs)
{
    FILE *fichier = fopen(nom_fichier, "rt");
    char ligne[LONGUEUR_LIGNE];
    double *valeurs;
    int capacite = CAPACITE_INITIALE;
    int numero_colonne = COLONNE_ABSENTE;

    *p_nb_valeurs = 0;
    if (fichier == NULL)
    {
        perror(nom_fichier);
        return NULL;
    }

    if (readDataLine(fichier, ligne))
    {
        numero_colonne = findColumn(ligne, colonne);
    }
    if (numero_colonne == COLONNE_ABSENTE)
    {
        fprintf(stderr, "%s : pas de colonne %s\n", nom_fichier, colonne);
        fclose(fichier);
        return NULL;
    }

    valeurs = malloc(capacite * sizeof(double));
    while (valeurs != NULL && readDataLine(fichier, ligne))
    {
        char *champ = fieldOf(ligne, numero_colonne);

        if (champ == NULL)
        {
            continue;
        }
        if (*p_nb_valeurs == capacite)
        {
            capacite *= 2;
            valeurs = realloc(valeurs, capacite * sizeof(double));
            if (valeurs == NULL)
            {
                break;
            }
        }
        valeurs[(*p_nb_valeurs)++] = atof(champ);
    }
    fclose(fichier);

    if (valeurs == NULL)
    {
        perror("readColumn");
        exit(EXIT_FAILURE);
    }

    return valeurs;
}

/* === Indicateurs === */

void sortValues(double valeurs[], int nb_valeurs)
{
    qsort(valeurs, nb_valeurs, sizeof(double), compareValues);
}

double computeMean(double valeurs[], int nb_valeurs)
{
    double somme = 0;

    for (int i = 0; i < nb_valeurs; i++)
    {
        somme += valeurs[i];
    }

    return somme / nb_valeurs;
}

double computeStdDev(double valeurs[], int nb_valeurs)
{
    double moyenne = computeMean(valeurs, nb_valeurs);
    double somme_carres = 0;

    for (int i = 0; i < nb_valeurs; i++)
    {
        double ecart = valeurs[i] - moyenne;

        somme_carres += ecart * ecart;
    }

    return sqrt(somme_carres / nb_valeurs);
}

double computeSkewness(double valeurs[], int nb_valeurs)
{
    double moyenne = computeMean(valeurs, nb_valeurs);
    double ecart_type = computeStdDev(valeurs, nb_valeurs);
    double somme_cubes = 0;

    if (ecart_type == 0)
    {
        return 0;
    }
    for (int i = 0; i < nb_valeurs; i++)
    {
        double ecart = valeurs[i] - moyenne;

        somme_cubes += ecart * ecart * ecart;
    }

    return somme_cubes / (nb_valeurs * ecart_type * ecart_type * ecart_type);
}

double computeMedian(double triees[], int nb_valeurs)
{
    int milieu = nb_valeurs / 2;

    if (nb_valeurs % 2 == 1)
    {
        return triees[milieu];
    }
    return (triees[milieu - 1] + triees[milieu]) / 2;
}

/* En entiers, l'arrondi supérieur de a / b s'écrit (a + b - 1) / b. */
double computeQuartile(double triees[], int nb_valeurs, int quartile)
{
    int rang = (quartile * nb_valeurs + NB_QUARTS - 1) / NB_QUARTS;

    return triees[rang - 1];
}

void displaySummary(double valeurs[], int nb_valeurs)
{
    double *triees = malloc(nb_valeurs * sizeof(double));

    if (triees == NULL)
    {
        perror("displaySummary");
        exit(EXIT_FAILURE);
    }
    memcpy(triees, valeurs, nb_valeurs * sizeof(double));
    sortValues(triees, nb_valeurs);

    printf("nombre de valeurs : %d\n", nb_valeurs);
    printf("moyenne           : %.4f\n", computeMean(valeurs, nb_valeurs));
    printf("ecart-type        : %.4f\n", computeStdDev(valeurs, nb_valeurs));
    printf("minimum           : %.4f\n", triees[0]);
    printf("maximum           : %.4f\n", triees[nb_valeurs - 1]);
    printf("mediane           : %.4f\n", computeMedian(triees, nb_valeurs));
    printf("quartiles         : %.4f et %.4f\n",
           computeQuartile(triees, nb_valeurs, 1), computeQuartile(triees, nb_valeurs, 3));
    printf("asymetrie         : %.4f\n", computeSkewness(valeurs, nb_valeurs));

    free(triees);
}

/* === Histogramme === */

/* Le maximum tomberait dans une classe de plus, qui n'existe pas : on le range dans la dernière. */
int *computeHistogram(double valeurs[], int nb_valeurs, int nb_classes, double *p_minimum, double *p_largeur)
{
    double minimum = valeurs[0];
    double maximum = valeurs[0];
    double largeur;
    int *effectifs;

    for (int i = 1; i < nb_valeurs; i++)
    {
        if (valeurs[i] < minimum)
        {
            minimum = valeurs[i];
        }
        if (valeurs[i] > maximum)
        {
            maximum = valeurs[i];
        }
    }
    largeur = (maximum - minimum) / nb_classes;

    effectifs = calloc(nb_classes, sizeof(int));
    if (effectifs == NULL)
    {
        perror("computeHistogram");
        exit(EXIT_FAILURE);
    }
    for (int i = 0; i < nb_valeurs; i++)
    {
        int classe = 0;

        if (largeur > 0)
        {
            classe = (int) ((valeurs[i] - minimum) / largeur);
            if (classe >= nb_classes)
            {
                classe = nb_classes - 1;
            }
        }
        effectifs[classe]++;
    }

    *p_minimum = minimum;
    *p_largeur = largeur;

    return effectifs;
}

/*
 * Une ligne par classe : [début ; fin[ (la dernière classe contient sa borne de droite),
 * l'effectif, puis la barre.
 */
void displayHistogram(int effectifs[], int nb_classes, double minimum, double largeur)
{
    int effectif_max = 0;

    for (int i = 0; i < nb_classes; i++)
    {
        if (effectifs[i] > effectif_max)
        {
            effectif_max = effectifs[i];
        }
    }

    for (int i = 0; i < nb_classes; i++)
    {
        int est_derniere = (i == nb_classes - 1);
        int longueur_barre = 0;

        if (effectif_max > 0)
        {
            longueur_barre = (int) (effectifs[i] * (double) LARGEUR_BARRE_MAX / effectif_max + 0.5);
        }
        printf("[%9.3f ; %9.3f%c %6d ",
               minimum + i * largeur, minimum + (i + 1) * largeur, est_derniere ? ']' : '[', effectifs[i]);
        for (int j = 0; j < longueur_barre; j++)
        {
            putchar('#');
        }
        putchar('\n');
    }
}

/*
 * Le dessin : un titre, une grille horizontale graduée de 0 au plus grand effectif, une barre par classe,
 * puis l'axe horizontal avec quelques bornes de classes (au plus SVG_NB_BORNES_MAX) et une légende.
 */
void histoToSVG(int effectifs[], int nb_classes, double minimum, double largeur,
                const char *titre, const char *nom_fichier)
{
    FILE *fichier = fopen(nom_fichier, "wt");
    double largeur_zone = SVG_LARGEUR - SVG_MARGE_GAUCHE - SVG_MARGE_DROITE;
    double hauteur_zone = SVG_HAUTEUR - SVG_MARGE_HAUT - SVG_MARGE_BAS;
    double largeur_barre = largeur_zone / nb_classes;
    double y_axe = SVG_HAUTEUR - SVG_MARGE_BAS;
    int pas_des_bornes = (nb_classes + SVG_NB_BORNES_MAX - 1) / SVG_NB_BORNES_MAX;
    int effectif_max = 1;

    if (fichier == NULL)
    {
        perror(nom_fichier);
        return;
    }
    for (int i = 0; i < nb_classes; i++)
    {
        if (effectifs[i] > effectif_max)
        {
            effectif_max = effectifs[i];
        }
    }

    fprintf(fichier, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%d\" height=\"%d\" viewBox=\"0 0 %d %d\" "
                     "font-family=\"sans-serif\" font-size=\"%d\">\n",
            SVG_LARGEUR, SVG_HAUTEUR, SVG_LARGEUR, SVG_HAUTEUR, SVG_TAILLE_TEXTE);
    fprintf(fichier, "<rect width=\"100%%\" height=\"100%%\" fill=\"white\"/>\n");
    fprintf(fichier, "<text x=\"%d\" y=\"%d\" text-anchor=\"middle\" font-size=\"%d\" font-weight=\"bold\">%s</text>\n",
            SVG_LARGEUR / 2, SVG_Y_TITRE, SVG_TAILLE_TITRE, titre);

    for (int graduation = 0; graduation <= SVG_NB_GRADUATIONS; graduation++)
    {
        double y = y_axe - hauteur_zone * graduation / SVG_NB_GRADUATIONS;

        fprintf(fichier, "<line x1=\"%d\" y1=\"%.1f\" x2=\"%.1f\" y2=\"%.1f\" stroke=\"%s\"/>\n",
                SVG_MARGE_GAUCHE, y, SVG_MARGE_GAUCHE + largeur_zone, y, SVG_COULEUR_GRILLE);
        fprintf(fichier, "<text x=\"%d\" y=\"%.1f\" text-anchor=\"end\">%.0f</text>\n",
                SVG_MARGE_GAUCHE - SVG_ECART_GRADUATION, y + SVG_DECALAGE_GRADUATION,
                (double) effectif_max * graduation / SVG_NB_GRADUATIONS);
    }

    for (int i = 0; i < nb_classes; i++)
    {
        double hauteur_barre = hauteur_zone * effectifs[i] / effectif_max;

        fprintf(fichier, "<rect x=\"%.1f\" y=\"%.1f\" width=\"%.1f\" height=\"%.1f\" fill=\"%s\" stroke=\"white\"/>\n",
                SVG_MARGE_GAUCHE + i * largeur_barre, y_axe - hauteur_barre, largeur_barre, hauteur_barre,
                SVG_COULEUR_BARRES);
    }

    fprintf(fichier, "<line x1=\"%d\" y1=\"%.1f\" x2=\"%.1f\" y2=\"%.1f\" stroke=\"black\"/>\n",
            SVG_MARGE_GAUCHE, y_axe, SVG_MARGE_GAUCHE + largeur_zone, y_axe);
    for (int i = 0; i <= nb_classes; i++)
    {
        double x = SVG_MARGE_GAUCHE + i * largeur_barre;

        if (i % pas_des_bornes != 0 && i != nb_classes)
        {
            continue;
        }
        fprintf(fichier, "<line x1=\"%.1f\" y1=\"%.1f\" x2=\"%.1f\" y2=\"%.1f\" stroke=\"black\"/>\n",
                x, y_axe, x, y_axe + SVG_LONGUEUR_TRAIT_BORNE);
        fprintf(fichier, "<text x=\"%.1f\" y=\"%.1f\" text-anchor=\"middle\">%.2f</text>\n",
                x, y_axe + SVG_ECART_BORNE, minimum + i * largeur);
    }

    fprintf(fichier, "<text x=\"%d\" y=\"%d\" text-anchor=\"middle\" fill=\"%s\">%d classes de largeur %.3f</text>\n",
            SVG_LARGEUR / 2, SVG_Y_LEGENDE, SVG_COULEUR_LEGENDE, nb_classes, largeur);
    fprintf(fichier, "</svg>\n");
    fclose(fichier);
}
