#include <stdio.h>
#include <stdlib.h>

#define POCET_PISMEN 52

enum {
    ERROR_VSTUP = 100,
    ERROR_DELKA = 101
};

int je_pismeno(int c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

/* Prevede pismeno na index v abecede a-z, A-Z a zpet. */
int index_pismena(char c)
{
    return c >= 'a' ? c - 'a' : c - 'A' + 26;
}

char pismeno_z_indexu(int i)
{
    return i < 26 ? 'a' + i : 'A' + i - 26;
}

char rotate(char original, int offset)
{
    return pismeno_z_indexu((index_pismena(original) + offset) % POCET_PISMEN);
}

void shift(const char *src, char *dst, int offset)
{
    int i;
    for (i = 0; src[i] != '\0'; i++) {
        dst[i] = rotate(src[i], offset);
    }
    dst[i] = '\0';
}

int compare(const char *str1, const char *str2)
{
    int shodnych = 0;
    for (int i = 0; str1[i] != '\0' && str2[i] != '\0'; i++) {
        if (str1[i] == str2[i]) {
            shodnych++;
        }
    }
    return shodnych;
}

/* Nacte jeden radek o delce delka do text. Vraci 0 nebo kod chyby. */
int nacti_text(char *text, int delka)
{
    int pocet = 0;
    int c;

    while ((c = getchar()) != EOF && c != '\n') {
        if (!je_pismeno(c)) {
            return ERROR_VSTUP;
        }
        if (pocet < delka) {
            text[pocet] = c;
        }
        pocet++;
    }
    text[delka] = '\0';

    return pocet == delka ? 0 : ERROR_DELKA;
}

int chyba(int kod)
{
    if (kod == ERROR_VSTUP) {
        fprintf(stderr, "Error: Chybny vstup!");
    } else {
        fprintf(stderr, "Error: Chybna delka vstupu!");
    }
    return kod;
}

int main(void)
{
    int delka;
    int c;

    if (scanf("%d", &delka) != 1 || delka < 0) {
        return chyba(ERROR_VSTUP);
    }
    while ((c = getchar()) != '\n' && c != EOF) {
    }

    char *zasifrovany = malloc(delka + 1);
    char *odposlechnuty = malloc(delka + 1);
    char *dekodovany = malloc(delka + 1);
    char *nejlepsi = malloc(delka + 1);
    if (!zasifrovany || !odposlechnuty || !dekodovany || !nejlepsi) {
        free(zasifrovany);
        free(odposlechnuty);
        free(dekodovany);
        free(nejlepsi);
        return EXIT_FAILURE;
    }

    int kod = nacti_text(zasifrovany, delka);
    if (kod == 0) {
        kod = nacti_text(odposlechnuty, delka);
    }

    if (kod == 0) {
        int nejvic_shod = -1;
        for (int posun = 0; posun < POCET_PISMEN; posun++) {
            shift(zasifrovany, dekodovany, posun);
            int shod = compare(dekodovany, odposlechnuty);
            if (shod > nejvic_shod) {
                nejvic_shod = shod;
                shift(zasifrovany, nejlepsi, posun);
            }
        }
        printf("%s\n", nejlepsi);
    } else {
        chyba(kod);
    }

    free(zasifrovany);
    free(odposlechnuty);
    free(dekodovany);
    free(nejlepsi);

    return kod;
}
