/*
 * arbre.c
 * Construction d'un arbre, file de rameaux, mesures récursives, lecture et écriture des fichiers.
 */

/* === Inclusions === */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#include "arbre.h"

/* === Constantes === */

#define CAPACITE_INITIALE_LECTURE 16
#define NB_CHAMPS_PAR_LIGNE 7

/* === Types === */

/* Une ligne d'un fichier d'arbre : un rameau autre que le pied. */
typedef struct s_ligne
{
    int numero;
    int saison;
    int parent;
    float direction;
    float longueur;
    int generation;
    int etat;
} t_ligne;

/* === Prototypes locaux === */

static void *allocate(size_t taille, const char *appelant);
static void stopReading(const char *nom_fichier, const char *message);
static void findMaxGeneration(t_rameau *rameau, int *p_max);
static void findMaxAltitude(t_rameau *rameau, float *p_max);
static void widenExtension(t_rameau *rameau, float *p_xmin, float *p_xmax);
static int readLine(FILE *fichier, t_ligne *p_ligne);
static void storeByNumber(t_rameau *rameau, t_rameau **par_numero, int nb_rameaux);

/* === Fonctions locales === */

/* malloc qui arrête le programme si la mémoire manque */
static void *allocate(size_t taille, const char *appelant)
{
    void *zone = malloc(taille);

    if (zone == NULL)
    {
        perror(appelant);
        exit(EXIT_FAILURE);
    }

    return zone;
}

/* arrête le programme sur une erreur dans un fichier d'arbre */
static void stopReading(const char *nom_fichier, const char *message)
{
    fprintf(stderr, "%s : %s\n", nom_fichier, message);
    exit(EXIT_FAILURE);
}

static void findMaxGeneration(t_rameau *rameau, int *p_max)
{
    if (rameau->generation > *p_max)
    {
        *p_max = rameau->generation;
    }
    for (int i = 0; i < rameau->nb_fils; i++)
    {
        findMaxGeneration(rameau->fils[i], p_max);
    }
}

static void findMaxAltitude(t_rameau *rameau, float *p_max)
{
    if (rameau->y > *p_max)
    {
        *p_max = rameau->y;
    }
    for (int i = 0; i < rameau->nb_fils; i++)
    {
        findMaxAltitude(rameau->fils[i], p_max);
    }
}

static void widenExtension(t_rameau *rameau, float *p_xmin, float *p_xmax)
{
    if (rameau->x < *p_xmin)
    {
        *p_xmin = rameau->x;
    }
    else if (rameau->x > *p_xmax)
    {
        *p_xmax = rameau->x;
    }
    for (int i = 0; i < rameau->nb_fils; i++)
    {
        widenExtension(rameau->fils[i], p_xmin, p_xmax);
    }
}

/* lit la ligne suivante d'un fichier d'arbre ; renvoie 1 si elle a pu être lue, 0 sinon */
static int readLine(FILE *fichier, t_ligne *p_ligne)
{
    int nb_lus = fscanf(fichier, "%d %d %d %f %f %d %d",
                        &p_ligne->numero, &p_ligne->saison, &p_ligne->parent,
                        &p_ligne->direction, &p_ligne->longueur, &p_ligne->generation, &p_ligne->etat);

    return nb_lus == NB_CHAMPS_PAR_LIGNE;
}

/* range le rameau et tous ses descendants dans par_numero, chacun à l'indice de son numéro */
static void storeByNumber(t_rameau *rameau, t_rameau **par_numero, int nb_rameaux)
{
    if (rameau->numero >= 0 && rameau->numero < nb_rameaux)
    {
        par_numero[rameau->numero] = rameau;
    }
    for (int i = 0; i < rameau->nb_fils; i++)
    {
        storeByNumber(rameau->fils[i], par_numero, nb_rameaux);
    }
}

/* === Construction === */

t_rameau *createBranch(float x, float y, float direction, float longueur, int saison, int generation, int numero)
{
    t_rameau *rameau = allocate(sizeof(t_rameau), "createBranch");

    rameau->numero = numero;
    rameau->longueur = longueur;
    rameau->x = x;
    rameau->y = y;
    rameau->direction = direction;
    rameau->saison = saison;
    rameau->generation = generation;
    rameau->etat = BOURGEON;
    rameau->nb_fils = 0;
    rameau->fils = NULL;

    return rameau;
}

t_arbre createTree(float x, float y)
{
    t_arbre arbre;

    arbre.pied = createBranch(x, y, 0.0f, y, 0, 0, 0);
    arbre.nb_rameaux = 1;

    return arbre;
}

t_rameau *growBranch(t_arbre *arbre, t_rameau *parent, int saison, float direction, float longueur)
{
    double angle = direction * PI / DEGRES_PAR_DEMI_TOUR;
    float x = parent->x + longueur * (float) sin(angle);
    float y = parent->y + longueur * (float) cos(angle);
    t_rameau *rameau = createBranch(x, y, direction, longueur, saison, parent->generation + 1, arbre->nb_rameaux);

    parent->etat = BOIS;
    arbre->nb_rameaux++;

    return rameau;
}

void freeBranches(t_rameau *racine)
{
    for (int i = 0; i < racine->nb_fils; i++)
    {
        freeBranches(racine->fils[i]);
    }
    free(racine->fils);
    free(racine);
}

/* === File === */

t_file createEmptyQueue(void)
{
    t_file file;

    file.tete = NULL;
    file.queue = NULL;

    return file;
}

int isEmptyQueue(t_file file)
{
    return file.tete == NULL;
}

void enqueue(t_file *p_file, t_rameau *rameau)
{
    t_cellule *nouvelle = allocate(sizeof(t_cellule), "enqueue");

    nouvelle->rameau = rameau;
    nouvelle->suivante = NULL;
    if (isEmptyQueue(*p_file))
    {
        p_file->tete = nouvelle;
    }
    else
    {
        p_file->queue->suivante = nouvelle;
    }
    p_file->queue = nouvelle;
}

t_rameau *dequeue(t_file *p_file)
{
    t_cellule *tete = p_file->tete;
    t_rameau *rameau;

    if (tete == NULL)
    {
        return NULL;
    }

    rameau = tete->rameau;
    p_file->tete = tete->suivante;
    if (p_file->tete == NULL)
    {
        p_file->queue = NULL;
    }
    free(tete);

    return rameau;
}

void clearQueue(t_file *p_file)
{
    while (!isEmptyQueue(*p_file))
    {
        dequeue(p_file);
    }
}

/* === Mesures === */

int countBranches(t_rameau *racine)
{
    int nb_rameaux = 1;

    for (int i = 0; i < racine->nb_fils; i++)
    {
        nb_rameaux += countBranches(racine->fils[i]);
    }

    return nb_rameaux;
}

int countLeaves(t_rameau *racine)
{
    int nb_feuilles = 0;

    if (racine->nb_fils == 0)
    {
        nb_feuilles = 1;
    }
    for (int i = 0; i < racine->nb_fils; i++)
    {
        nb_feuilles += countLeaves(racine->fils[i]);
    }

    return nb_feuilles;
}

int computeHeight(t_rameau *racine)
{
    int hauteur = racine->generation;

    findMaxGeneration(racine, &hauteur);

    return hauteur;
}

float computeTop(t_rameau *racine)
{
    float cime = racine->y;

    findMaxAltitude(racine, &cime);

    return cime;
}

void computeExtension(t_rameau *racine, float *p_xmin, float *p_xmax)
{
    *p_xmin = racine->x;
    *p_xmax = racine->x;
    widenExtension(racine, p_xmin, p_xmax);
}

/* === Fichiers et affichage === */

/*
 * Parcours en largeur. Un rameau ne connaît pas son père : on écrit donc chaque fils
 * au moment où l'on traite son père.
 */
void writeTree(FILE *fichier, t_rameau *pied)
{
    t_file a_traiter = createEmptyQueue();

    fprintf(fichier, "%.2f %.2f\n", pied->x, pied->y);

    enqueue(&a_traiter, pied);
    while (!isEmptyQueue(a_traiter))
    {
        t_rameau *parent = dequeue(&a_traiter);

        for (int i = 0; i < parent->nb_fils; i++)
        {
            t_rameau *fils = parent->fils[i];

            fprintf(fichier, "%d %d %d %.2f %.2f %d %d\n",
                    fils->numero, fils->saison, parent->numero,
                    fils->direction, fils->longueur, fils->generation, (int) fils->etat);
            enqueue(&a_traiter, fils);
        }
    }
}

int saveTree(t_arbre arbre, const char *nom_fichier)
{
    FILE *fichier = fopen(nom_fichier, "wt");

    if (fichier == NULL)
    {
        perror(nom_fichier);
        return 0;
    }
    writeTree(fichier, arbre.pied);
    fclose(fichier);

    return 1;
}

/*
 * Dans un fichier écrit en largeur, les fils d'un même rameau sont sur des lignes consécutives :
 * on lit d'abord tout le groupe de frères, pour connaître leur nombre avant d'allouer le tableau de fils.
 *
 * deja_lus contient les rameaux lus, dans l'ordre du fichier. Un parent apparaît toujours après les parents
 * des lignes précédentes : les rameaux avant premier_parent ne peuvent donc plus avoir de fils.
 */
t_arbre readTree(const char *nom_fichier)
{
    FILE *fichier = fopen(nom_fichier, "rt");
    t_arbre arbre;
    float x_pied, y_pied;
    t_rameau **deja_lus;
    int capacite = CAPACITE_INITIALE_LECTURE;
    int nb_lus = 0;
    int premier_parent = 0;
    t_ligne ligne;
    int ligne_lue;

    if (fichier == NULL)
    {
        perror(nom_fichier);
        exit(EXIT_FAILURE);
    }
    if (fscanf(fichier, "%f %f", &x_pied, &y_pied) != 2)
    {
        stopReading(nom_fichier, "position du pied illisible");
    }

    arbre = createTree(x_pied, y_pied);
    deja_lus = allocate(capacite * sizeof(t_rameau *), "readTree");
    deja_lus[nb_lus++] = arbre.pied;

    ligne_lue = readLine(fichier, &ligne);
    while (ligne_lue)
    {
        int numero_parent = ligne.parent;
        t_ligne freres[NB_FILS_MAX];
        int nb_freres = 0;
        t_rameau *parent;

        while (ligne_lue && ligne.parent == numero_parent)
        {
            if (nb_freres == NB_FILS_MAX)
            {
                stopReading(nom_fichier, "un rameau a trop de fils");
            }
            freres[nb_freres++] = ligne;
            ligne_lue = readLine(fichier, &ligne);
        }

        while (premier_parent < nb_lus && deja_lus[premier_parent]->numero != numero_parent)
        {
            premier_parent++;
        }
        if (premier_parent == nb_lus || deja_lus[premier_parent]->nb_fils > 0)
        {
            stopReading(nom_fichier, "parent introuvable (le fichier n'est pas écrit en largeur ?)");
        }

        parent = deja_lus[premier_parent];
        parent->fils = allocate(nb_freres * sizeof(t_rameau *), "readTree");
        for (int i = 0; i < nb_freres; i++)
        {
            t_rameau *rameau = growBranch(&arbre, parent, freres[i].saison, freres[i].direction, freres[i].longueur);

            rameau->numero = freres[i].numero;
            rameau->generation = freres[i].generation;
            rameau->etat = (freres[i].etat == BOIS) ? BOIS : BOURGEON;
            parent->fils[i] = rameau;
            parent->nb_fils++;

            if (nb_lus == capacite)
            {
                capacite *= 2;
                deja_lus = realloc(deja_lus, capacite * sizeof(t_rameau *));
                if (deja_lus == NULL)
                {
                    perror("readTree");
                    exit(EXIT_FAILURE);
                }
            }
            deja_lus[nb_lus++] = rameau;
        }
    }

    free(deja_lus);
    fclose(fichier);

    return arbre;
}

void displayTree(t_arbre arbre)
{
    t_rameau **par_numero = calloc(arbre.nb_rameaux, sizeof(t_rameau *));

    if (par_numero == NULL)
    {
        perror("displayTree");
        exit(EXIT_FAILURE);
    }
    storeByNumber(arbre.pied, par_numero, arbre.nb_rameaux);

    printf("Arbre : %d rameaux\n", arbre.nb_rameaux);
    for (int numero = 0; numero < arbre.nb_rameaux; numero++)
    {
        t_rameau *rameau = par_numero[numero];

        if (rameau == NULL)
        {
            printf("Rameau %d absent\n", numero);
            continue;
        }
        printf("Rameau %d (saison %d, generation %d, %s) (%.2f ; %.2f)",
               rameau->numero, rameau->saison, rameau->generation,
               rameau->etat == BOIS ? "bois" : "bourgeon", rameau->x, rameau->y);
        if (rameau->nb_fils > 0)
        {
            printf(" fils");
            for (int i = 0; i < rameau->nb_fils; i++)
            {
                printf(" -> %d", rameau->fils[i]->numero);
            }
        }
        printf("\n");
    }

    free(par_numero);
}
