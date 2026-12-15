#include <stdio.h>
#include <stdlib.h>

#define ERROR_VSTUP 100

typedef struct {
    int n;
    int m;
    int *data;
} Matice;

Matice *vytvor_matici(int n, int m)
{
    Matice *mat = malloc(sizeof(Matice));
    if (mat == NULL) {
        return NULL;
    }
    mat->n = n;
    mat->m = m;
    mat->data = malloc(sizeof(int) * n * m);
    if (mat->data == NULL) {
        free(mat);
        return NULL;
    }
    return mat;
}

void uvolni_matici(Matice *mat)
{
    if (mat != NULL) {
        free(mat->data);
        free(mat);
    }
}

/* Nacte matici ze vstupu. Pri chybe vraci NULL. */
Matice *nacti_matici(void)
{
    int n, m;

    if (scanf("%d %d", &n, &m) != 2 || n <= 0 || m <= 0) {
        return NULL;
    }
    Matice *mat = vytvor_matici(n, m);
    if (mat == NULL) {
        return NULL;
    }
    for (int i = 0; i < n * m; i++) {
        if (scanf("%d", &mat->data[i]) != 1) {
            uvolni_matici(mat);
            return NULL;
        }
    }
    return mat;
}

void vypis_matici(const Matice *mat)
{
    printf("%d %d\n", mat->n, mat->m);
    for (int r = 0; r < mat->n; r++) {
        for (int s = 0; s < mat->m; s++) {
            printf(s == 0 ? "%d" : " %d", mat->data[r * mat->m + s]);
        }
        printf("\n");
    }
}

/* Secte (znamenko 1) nebo odecte (znamenko -1) matici b od a. Vysledek ulozi do a. */
int secti(Matice *a, const Matice *b, int znamenko)
{
    if (a->n != b->n || a->m != b->m) {
        return 0;
    }
    for (int i = 0; i < a->n * a->m; i++) {
        a->data[i] += znamenko * b->data[i];
    }
    return 1;
}

/* Vynasobi matice a a b. Pri chybe vraci NULL. */
Matice *vynasob(const Matice *a, const Matice *b)
{
    if (a->m != b->n) {
        return NULL;
    }
    Matice *c = vytvor_matici(a->n, b->m);
    if (c == NULL) {
        return NULL;
    }
    for (int r = 0; r < a->n; r++) {
        for (int s = 0; s < b->m; s++) {
            int soucet = 0;
            for (int k = 0; k < a->m; k++) {
                soucet += a->data[r * a->m + k] * b->data[k * b->m + s];
            }
            c->data[r * c->m + s] = soucet;
        }
    }
    return c;
}

int main(void)
{
    Matice *vysledek = NULL; /* soucet uz vyhodnocenych clenu */
    Matice *clen = nacti_matici(); /* aktualni clen (soucin matic) */
    Matice *dalsi = NULL;
    int znamenko = 1; /* znamenko aktualniho clenu */
    int ok = clen != NULL;
    char operace;

    while (ok && scanf(" %c", &operace) == 1) {
        dalsi = nacti_matici();
        if (dalsi == NULL) {
            ok = 0;
        } else if (operace == '*') {
            Matice *soucin = vynasob(clen, dalsi);
            ok = soucin != NULL;
            uvolni_matici(clen);
            clen = soucin;
        } else if (operace == '+' || operace == '-') {
            if (vysledek == NULL) {
                vysledek = clen;
            } else {
                ok = secti(vysledek, clen, znamenko);
                uvolni_matici(clen);
            }
            clen = dalsi;
            dalsi = NULL;
            znamenko = operace == '+' ? 1 : -1;
        } else {
            ok = 0;
        }
        uvolni_matici(dalsi);
        dalsi = NULL;
    }

    if (ok) {
        if (vysledek == NULL) {
            vysledek = clen;
            clen = NULL;
        } else {
            ok = secti(vysledek, clen, znamenko);
        }
    }

    if (ok) {
        vypis_matici(vysledek);
    } else {
        fprintf(stderr, "Error: Chybny vstup!\n");
    }

    uvolni_matici(vysledek);
    uvolni_matici(clen);

    return ok ? 0 : ERROR_VSTUP;
}
