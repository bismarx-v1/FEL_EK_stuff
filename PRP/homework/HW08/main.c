#include <stdio.h>
#include <stdlib.h>

#define ERROR_HISTOGRAM 100
#define DELKA_SLOUPCE 25
#define POCATECNI_KAPACITA 16

int porovnej(const void *a, const void *b)
{
    int x = *(const int *)a;
    int y = *(const int *)b;
    return (x > y) - (x < y);
}

/* Nacte cisla ze vstupu do dynamicky rostouciho pole. Vraci pocet cisel nebo -1 pri chybe pameti. */
int nacti_cisla(int **cisla)
{
    int kapacita = POCATECNI_KAPACITA;
    int pocet = 0;
    int cislo;
    int *pole = malloc(sizeof(int) * kapacita);

    if (pole == NULL) {
        return -1;
    }
    while (scanf("%d", &cislo) == 1) {
        if (pocet == kapacita) {
            kapacita *= 2;
            int *nove = realloc(pole, sizeof(int) * kapacita);
            if (nove == NULL) {
                free(pole);
                return -1;
            }
            pole = nove;
        }
        pole[pocet++] = cislo;
    }
    *cisla = pole;
    return pocet;
}

double median(const int *serazena, int pocet)
{
    if (pocet % 2 == 1) {
        return serazena[pocet / 2];
    }
    return (serazena[pocet / 2 - 1] + serazena[pocet / 2]) / 2.0;
}

void vypis_histogram(const int *cisla, int pocet, int sloupcu)
{
    int min = cisla[0];
    int max = cisla[pocet - 1];
    double velikost = (double)(max - min) / sloupcu;
    int *cetnosti = calloc(sloupcu, sizeof(int));
    int nejvetsi = 0;

    if (cetnosti == NULL) {
        return;
    }
    for (int j = 0; j < pocet; j++) {
        /* floor((x - min) / SIZE) pocitany presne v celych cislech */
        int bin = max == min ? 0 : (long long)(cisla[j] - min) * sloupcu / (max - min);
        if (bin >= sloupcu) {
            bin = sloupcu - 1;
        }
        cetnosti[bin]++;
    }
    for (int i = 0; i < sloupcu; i++) {
        if (cetnosti[i] > nejvetsi) {
            nejvetsi = cetnosti[i];
        }
    }

    printf("Histogram:\n");
    for (int i = 0; i < sloupcu; i++) {
        printf("%5.1f - %5.1f |", min + i * velikost, min + (i + 1) * velikost);
        int delka = cetnosti[i] * DELKA_SLOUPCE / nejvetsi;
        for (int k = 0; k < delka; k++) {
            putchar('=');
        }
        putchar('\n');
    }
    free(cetnosti);
}

int main(void)
{
    int sloupcu;
    int *cisla = NULL;

    if (scanf("%d", &sloupcu) != 1 || sloupcu <= 0) {
        fprintf(stderr, "Error: Chyba histogramu!\n");
        return ERROR_HISTOGRAM;
    }

    int pocet = nacti_cisla(&cisla);
    if (pocet < 0) {
        return EXIT_FAILURE;
    }
    if (pocet == 0) {
        free(cisla);
        return 0;
    }

    qsort(cisla, pocet, sizeof(int), porovnej);

    printf("Median %.2f\n", median(cisla, pocet));
    printf("Pocet cisel: %d\n", pocet);
    printf("Min. hodnota: %d\n", cisla[0]);
    printf("Max. hodnota: %d\n", cisla[pocet - 1]);
    vypis_histogram(cisla, pocet, sloupcu);

    free(cisla);
    return 0;
}
