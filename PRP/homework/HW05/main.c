#include <stdio.h>

#define MIN 3
#define MAX 69

enum {
    ERROR_VSTUP = 100,
    ERROR_INTERVAL = 101,
    ERROR_SIRKA = 102,
    ERROR_PLOT = 103
};

/* Nacte jedno cislo. Vraci 1 pri uspechu, 0 pri konci vstupu, jinak kod chyby. */
int nacti_cislo(int *cislo)
{
    int r = scanf("%d", cislo);

    if (r == EOF) {
        return 0;
    }
    if (r != 1) {
        fprintf(stderr, "Error: Chybny vstup!\n");
        return ERROR_VSTUP;
    }
    if (*cislo < MIN || *cislo > MAX) {
        fprintf(stderr, "Error: Vstup mimo interval!\n");
        return ERROR_INTERVAL;
    }
    return 1;
}

void vypis_znak(char znak, int pocet)
{
    for (int i = 0; i < pocet; i++) {
        putchar(znak);
    }
}

void vypis_strechu(int sirka)
{
    int vyska = sirka / 2;

    for (int r = 0; r < vyska; r++) {
        vypis_znak(' ', vyska - r);
        putchar('X');
        if (r > 0) {
            vypis_znak(' ', 2 * r - 1);
            putchar('X');
        }
        putchar('\n');
    }
}

/* Vypise jeden radek plotu; okraj je prvni nebo posledni radek plotu. */
void vypis_plot(int velikost, int okraj)
{
    for (int i = 0; i < velikost; i++) {
        if ((velikost - 1 - i) % 2 == 0) {
            putchar('|');
        } else {
            putchar(okraj ? '-' : ' ');
        }
    }
}

void vypis_dum(int sirka, int vyska, int plot, int vypln)
{
    for (int r = 0; r < vyska; r++) {
        int okraj_domu = r == 0 || r == vyska - 1;

        for (int s = 0; s < sirka; s++) {
            if (okraj_domu || s == 0 || s == sirka - 1) {
                putchar('X');
            } else if (vypln) {
                putchar((r + s) % 2 == 0 ? 'o' : '*');
            } else {
                putchar(' ');
            }
        }

        if (plot > 0 && r >= vyska - plot) {
            vypis_plot(plot, r == vyska - plot || r == vyska - 1);
        }
        putchar('\n');
    }
}

int main(void)
{
    int cisla[3];
    int pocet = 0;

    while (pocet < 3) {
        int r = nacti_cislo(&cisla[pocet]);
        if (r == 0) {
            break;
        }
        if (r != 1) {
            return r;
        }
        pocet++;
    }

    if (pocet == 0) {
        fprintf(stderr, "Error: Chybny vstup!\n");
        return ERROR_VSTUP;
    }

    if (pocet == 1) {
        vypis_dum(cisla[0], cisla[0], 0, 0);
        return 0;
    }

    int sirka = cisla[0];
    int vyska = cisla[1];
    int plot = pocet == 3 ? cisla[2] : 0;

    if (sirka % 2 == 0) {
        fprintf(stderr, "Error: Sirka neni liche cislo!\n");
        return ERROR_SIRKA;
    }
    if (pocet == 3 && plot >= vyska) {
        fprintf(stderr, "Error: Neplatna velikost plotu!\n");
        return ERROR_PLOT;
    }

    vypis_strechu(sirka);
    vypis_dum(sirka, vyska, plot, sirka == vyska);

    return 0;
}
