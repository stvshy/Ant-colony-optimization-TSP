#ifndef MENU_H
#define MENU_H

#include "Graf.h"
#include "Mrowkowy.h"
#include <iostream>
#include <string>

class Menu {
private:
    Graf graf;
    int kryteriumStopu;

    // --- Parametry Algorytmu Mrówkowego ---
    int liczbaMrowek;
    double alpha; // Wpływ feromonu
    double beta;  // Wpływ widoczności (odległości)
    double rho;   // Współczynnik parowania

public:
    Menu();
    int mainMenu();
    void wyswietlAktualneParametry();
};

#endif