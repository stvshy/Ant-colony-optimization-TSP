#ifndef MROWKOWY_H
#define MROWKOWY_H

#include "Graf.h"
#include <vector>
#include <random>

struct Mrowka {
    std::vector<int> trasa;
    std::vector<bool> odwiedzone;
    int kosztTrasy;
};

struct WynikMrowkowy {
    std::vector<int> najlepszaTrasa;
    int najlepszyKoszt;
};

class Mrowkowy {
private:
    std::vector<std::vector<int>> macierzKosztow;
    std::vector<std::vector<double>> feromony;
    int liczbaMiast;
    void optymalizuj2Opt(std::vector<int>& trasa, int& koszt);
    // Parametry algorytmu
    int liczbaMrowek;
    double alpha; // Wplyw feromonu
    double beta;  // Wplyw odleglosci (widocznosci)
    double rho;   // Wspolczynnik parowania (0.0 - 1.0)
    double Q;     // Stala feromonowa (ile feromonu zostawia mrowka)
    int czasTrwania; // Kryterium stopu w sekundach
    int obliczGreedy();
    std::mt19937 generator;

    // Metody pomocnicze
    void inicjalizujFeromony();
    int wybierzNastepneMiasto(int aktualneMiasto, const std::vector<bool>& odwiedzone);
    int obliczKosztTrasy(const std::vector<int>& trasa);
    void aktualizujFeromony(const std::vector<Mrowka>& mrowki);

public:
    WynikMrowkowy najlepszeRozwiazanie;
    double czasNajlepszegoRozwiazania;

    Mrowkowy(Graf& g, int czas, int lMrowek, double a, double b, double r);
    ~Mrowkowy();

    void algorytm(bool trybCichy = false);
    void wypiszTrase(const std::vector<int>& trasa);
};

#endif