/* arbre.c : l'arbre, la file de rameaux, les mesures d'un sous-arbre, lecture et écriture des fichiers */

/* ---------------------------------------------------------------- inclusions */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#include "arbre.h"

/* ---------------------------------------------------------------- types locaux */

/** @brief une ligne d'un fichier d'arbre : un rameau autre que le pied */
typedef struct s_ligne
{
    int num, saison, parent, gen, etat;
    float dir, longueur;
} t_ligne;

/* ---------------------------------------------------------------- prototypes locaux */

static void *allocate(size_t taille, const char *qui);
static void maxGen(t_rameau *r, int *p_max);
static void maxY(t_rameau *r, float *p_max);
static void extendX(t_rameau *r, float *p_xmin, float *p_xmax);
static int readLine(FILE *f, t_ligne *l);
static void storeByNumber(t_rameau *r, t_rameau **tab, int n);

/* ---------------------------------------------------------------- fonctions locales */

/* malloc qui arrête le programme en cas d'échec */
static void *allocate(size_t taille, const char *qui)
{
    void *p = malloc(taille);

    if (p == NULL)
    {
        perror(qui);
        exit(EXIT_FAILURE);
    }

    return p;
}

/* *p_max devient la plus grande génération d'un rameau du sous-arbre de r, si elle le dépasse */
static void maxGen(t_rameau *r, int *p_max)
{
    if (r->gen > *p_max)
    {
        *p_max = r->gen;
    }
    for (int i = 0; i < r->nb_fils; i++)
    {
        maxGen(r->p_fils[i], p_max);
    }
}

/* *p_max devient la plus grande altitude d'une extrémité du sous-arbre de r, si elle le dépasse */
static void maxY(t_rameau *r, float *p_max)
{
    if (r->y > *p_max)
    {
        *p_max = r->y;
    }
    for (int i = 0; i < r->nb_fils; i++)
    {
        maxY(r->p_fils[i], p_max);
    }
}

/* élargit [*p_xmin ; *p_xmax] aux abscisses des extrémités du sous-arbre de r */
static void extendX(t_rameau *r, float *p_xmin, float *p_xmax)
{
    if (r->x < *p_xmin)
    {
        *p_xmin = r->x;
    }
    else if (r->x > *p_xmax)
    {
        *p_xmax = r->x;
    }
    for (int i = 0; i < r->nb_fils; i++)
    {
        extendX(r->p_fils[i], p_xmin, p_xmax);
    }
}

/* lit la ligne suivante d'un fichier d'arbre ; 1 si elle a pu être lue, 0 sinon */
static int readLine(FILE *f, t_ligne *l)
{
    return fscanf(f, "%d %d %d %f %f %d %d",
                  &l->num, &l->saison, &l->parent, &l->dir, &l->longueur, &l->gen, &l->etat) == 7;
}

/* range r et ses descendants dans tab, à l'indice de leur numéro */
static void storeByNumber(t_rameau *r, t_rameau **tab, int n)
{
    if (r->num >= 0 && r->num < n)
    {
        tab[r->num] = r;
    }
    for (int i = 0; i < r->nb_fils; i++)
    {
        storeByNumber(r->p_fils[i], tab, n);
    }
}

/* ---------------------------------------------------------------- construction */

t_rameau *createBranch(float x, float y, float dir, float longueur, int saison, int gen, int num)
{
    t_rameau *r = allocate(sizeof(t_rameau), "createBranch");

    r->num = num;
    r->longueur = longueur;
    r->x = x;
    r->y = y;
    r->dir = dir;
    r->saison = saison;
    r->gen = gen;
    r->etat = BOURGEON;
    r->nb_fils = 0;
    r->p_fils = NULL;

    return r;
}

t_arbre createTree(float x, float y)
{
    t_arbre a;

    a.pied = createBranch(x, y, 0.0f, y, 0, 0, 0);
    a.nb_rameaux = 1;

    return a;
}

t_rameau *growBranch(t_arbre *a, t_rameau *parent, int saison, float dir, float longueur)
{
    /* l'extrémité du nouveau rameau part de celle du parent */
    float x = parent->x + longueur * (float) sin(dir * PI / 180);
    float y = parent->y + longueur * (float) cos(dir * PI / 180);
    t_rameau *r = createBranch(x, y, dir, longueur, saison, parent->gen + 1, a->nb_rameaux);

    parent->etat = BOIS;
    a->nb_rameaux++;

    return r;
}

void freeBranches(t_rameau *r)
{
    for (int i = 0; i < r->nb_fils; i++)
    {
        freeBranches(r->p_fils[i]);
    }
    free(r->p_fils);
    free(r);
}

/* ---------------------------------------------------------------- file */

t_queue createEmptyQueue(void)
{
    t_queue q = {NULL, NULL};

    return q;
}

int isEmptyQueue(t_queue q)
{
    return q.head == NULL;
}

void enqueue(t_queue *p_q, t_rameau *r)
{
    t_qcell *nouv = allocate(sizeof(t_qcell), "enqueue");

    nouv->data = r;
    nouv->next = NULL;
    if (isEmptyQueue(*p_q))
    {
        p_q->head = nouv;
    }
    else
    {
        p_q->tail->next = nouv;
    }
    p_q->tail = nouv;
}

t_rameau *dequeue(t_queue *p_q)
{
    t_qcell *tete = p_q->head;
    t_rameau *res = NULL;

    if (tete != NULL)
    {
        res = tete->data;
        p_q->head = tete->next;
        if (p_q->head == NULL)
        {
            p_q->tail = NULL;
        }
        free(tete);
    }

    return res;
}

void clearQueue(t_queue *p_q)
{
    while (!isEmptyQueue(*p_q))
    {
        dequeue(p_q);
    }
}

/* ---------------------------------------------------------------- mesures */

int countBranches(t_rameau *r)
{
    int res = 1;

    for (int i = 0; i < r->nb_fils; i++)
    {
        res += countBranches(r->p_fils[i]);
    }

    return res;
}

int countBuds(t_rameau *r)
{
    int res = (r->nb_fils == 0);

    for (int i = 0; i < r->nb_fils; i++)
    {
        res += countBuds(r->p_fils[i]);
    }

    return res;
}

int computeHeight(t_rameau *r)
{
    int res = r->gen;

    maxGen(r, &res);

    return res;
}

float computeTop(t_rameau *r)
{
    float res = r->y;

    maxY(r, &res);

    return res;
}

void computeExtension(t_rameau *r, float *p_xmin, float *p_xmax)
{
    *p_xmin = r->x;
    *p_xmax = r->x;
    extendX(r, p_xmin, p_xmax);
}

/* ---------------------------------------------------------------- fichiers et affichage */

void writeTree(FILE *f, t_rameau *pied)
{
    t_queue q = createEmptyQueue();

    fprintf(f, "%.2f %.2f\n", pied->x, pied->y);

    /* parcours en largeur : un rameau ne connaît pas son père, on écrit chaque fils quand on traite son père */
    enqueue(&q, pied);
    while (!isEmptyQueue(q))
    {
        t_rameau *r = dequeue(&q);

        for (int i = 0; i < r->nb_fils; i++)
        {
            t_rameau *fils = r->p_fils[i];

            fprintf(f, "%d %d %d %.2f %.2f %d %d\n",
                    fils->num, fils->saison, r->num, fils->dir, fils->longueur, fils->gen, (int) fils->etat);
            enqueue(&q, fils);
        }
    }
}

int saveTree(t_arbre a, const char *nom_fichier)
{
    FILE *f = fopen(nom_fichier, "wt");

    if (f == NULL)
    {
        perror(nom_fichier);
        return 0;
    }
    writeTree(f, a.pied);
    fclose(f);

    return 1;
}

t_arbre readTree(const char *nom_fichier)
{
    FILE *f = fopen(nom_fichier, "rt");
    float x, y;
    t_arbre a;
    int capacite = 16, tete = 0, fin = 0;
    t_rameau **file;
    t_ligne l;
    int lu;

    if (f == NULL)
    {
        perror(nom_fichier);
        exit(EXIT_FAILURE);
    }
    if (fscanf(f, "%f %f", &x, &y) != 2)
    {
        fprintf(stderr, "%s : position du pied illisible\n", nom_fichier);
        exit(EXIT_FAILURE);
    }
    a = createTree(x, y);

    /* rameaux déjà lus, dans l'ordre du parcours en largeur : file[tete .. fin - 1] peuvent encore être parents */
    file = allocate(capacite * sizeof(t_rameau *), "readTree");
    file[fin++] = a.pied;

    lu = readLine(f, &l);
    while (lu)
    {
        /* les fils d'un même rameau sont sur des lignes consécutives : on lit le groupe avant d'allouer p_fils */
        int parent = l.parent, nb = 0;
        t_ligne groupe[NB_FILS_MAX];
        t_rameau *p;

        while (lu && l.parent == parent)
        {
            if (nb == NB_FILS_MAX)
            {
                fprintf(stderr, "%s : le rameau %d a plus de %d fils\n", nom_fichier, parent, NB_FILS_MAX);
                exit(EXIT_FAILURE);
            }
            groupe[nb++] = l;
            lu = readLine(f, &l);
        }

        /* les rameaux passés en tête de file n'auront plus de fils */
        while (tete < fin && file[tete]->num != parent)
        {
            tete++;
        }
        if (tete == fin || file[tete]->nb_fils > 0)
        {
            fprintf(stderr, "%s : parent %d du rameau %d introuvable (fichier pas en largeur ?)\n",
                    nom_fichier, parent, groupe[0].num);
            exit(EXIT_FAILURE);
        }

        p = file[tete];
        p->p_fils = allocate(nb * sizeof(t_rameau *), "readTree");
        for (int i = 0; i < nb; i++)
        {
            t_rameau *r = growBranch(&a, p, groupe[i].saison, groupe[i].dir, groupe[i].longueur);

            /* numéro, génération et état : ceux du fichier */
            r->num = groupe[i].num;
            r->gen = groupe[i].gen;
            r->etat = (groupe[i].etat == BOIS) ? BOIS : BOURGEON;
            p->p_fils[i] = r;
            p->nb_fils++;

            if (fin == capacite)
            {
                t_rameau **plus_grande;

                capacite *= 2;
                plus_grande = realloc(file, capacite * sizeof(t_rameau *));
                if (plus_grande == NULL)
                {
                    perror("readTree");
                    exit(EXIT_FAILURE);
                }
                file = plus_grande;
            }
            file[fin++] = r;
        }
    }
    free(file);
    fclose(f);

    return a;
}

void displayTree(t_arbre a)
{
    t_rameau **tab = calloc(a.nb_rameaux, sizeof(t_rameau *));

    if (tab == NULL)
    {
        perror("displayTree");
        exit(EXIT_FAILURE);
    }
    storeByNumber(a.pied, tab, a.nb_rameaux);

    printf("Arbre : %d rameaux\n", a.nb_rameaux);
    for (int i = 0; i < a.nb_rameaux; i++)
    {
        t_rameau *r = tab[i];

        if (r == NULL)
        {
            printf("Rameau %d absent\n", i);
            continue;
        }
        printf("Rameau %d (saison %d, generation %d, %s) (%.2f ; %.2f)",
               r->num, r->saison, r->gen, r->etat == BOIS ? "bois" : "bourgeon", r->x, r->y);
        if (r->nb_fils > 0)
        {
            printf(" fils");
            for (int j = 0; j < r->nb_fils; j++)
            {
                printf(" -> %d", r->p_fils[j]->num);
            }
        }
        printf("\n");
    }
    free(tab);
}
