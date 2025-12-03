#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <chrono>
#include <limits>
#include <iomanip>

#include "Graf.h"
#include "Mrowkowy.h"

using namespace std;

// Struktura do przechowywania najlepszej znalezionej konfiguracji
struct NajlepszaKonfiguracja {
    double alpha;
    double beta;
    double rho;
    int liczbaMrowek;
    int najlepszyKoszt;
};

// Globalna zmienna do śledzenia lidera
NajlepszaKonfiguracja lider = {1.0, 5.0, 0.5, 50, numeric_limits<int>::max()};

// Funkcja uruchamiająca pojedynczy test i zapisująca wynik do CSV
// Zwraca osiągnięty koszt, aby main() mógł zdecydować czy to nowy rekord
int uruchomTest(const string& nazwaPliku, Graf& graf, ofstream& plikWynikowy,
                int kryteriumStopu, int lMrowek, double alpha, double beta, double rho, const string& faza) {

    cout << "Faza [" << faza << "]: Mr:" << lMrowek
         << " A:" << alpha << " B:" << beta << " R:" << rho
         << " | Czas: " << kryteriumStopu << "s ... " << flush;

    // Uruchomienie algorytmu
    Mrowkowy aco(graf, kryteriumStopu, lMrowek, alpha, beta, rho);
    aco.algorytm(true); // tryb cichy

    // Zapis do pliku
    // Format: Plik;Algorytm;Faza;Czas;Mrowki;Alpha;Beta;Rho;Koszt;CzasZnalezienia
    plikWynikowy << nazwaPliku << ";ACO;" << faza << ";" << kryteriumStopu << ";"
                 << lMrowek << ";" << alpha << ";" << beta << ";" << rho << ";"
                 << aco.najlepszeRozwiazanie.najlepszyKoszt << ";"
                 << aco.czasNajlepszegoRozwiazania << "\n";

    // Wypisanie wyniku na ekran
    cout << "Koszt: " << aco.najlepszeRozwiazanie.najlepszyKoszt << endl;

    return aco.najlepszeRozwiazanie.najlepszyKoszt;
}

int main() {
    string nazwaPliku = "a280.tsp";
    Graf graf;
    graf.wczytajPlik(nazwaPliku);

    if (graf.macierzKosztow.empty()) {
        cerr << "Nie udalo sie wczytac grafu: " << nazwaPliku << endl;
        return 1;
    }

    ofstream plikWynikowy("wyniki_aco.csv");
    // Nagłówek CSV
    plikWynikowy << "Plik;Algorytm;FazaTestu;CzasStopu;LiczbaMrowek;Alpha;Beta;Rho;NajlepszyKoszt;CzasZnalezienia\n";

    cout << "Rozpoczynam badania Algorytmu Mrowkowego (ACO + 2-OPT)..." << endl;

    // =================================================================================================
    // FAZA 1: Dostrajanie parametrów fizyki feromonowej (Alpha, Beta, Rho)
    // Ustalamy stałą liczbę mrówek (50), aby znaleźć najlepsze zależności między parametrami.
    // =================================================================================================
    cout << "\n--- FAZA 1: Poszukiwanie idealnych Alpha, Beta, Rho ---\n" << endl;

    // Parametry do przetestowania (po 3 wartości dla każdego)
    vector<double> test_alpha = {0.5, 1.0, 2.0};
    vector<double> test_beta = {2.0, 4.0, 5.0}; // Beta jest kluczowa dla TSP
    vector<double> test_rho = {0.1, 0.5, 0.9};  // Parowanie wolne, średnie, szybkie

    int stala_liczba_mrowek = 50;
    int czas_krotki = 60; // Krótszy czas na szybki przesiew (45s wystarczy przy 2-opt)

    for (double a : test_alpha) {
        for (double b : test_beta) {
            for (double r : test_rho) {
                int koszt = uruchomTest(nazwaPliku, graf, plikWynikowy, czas_krotki,
                                        stala_liczba_mrowek, a, b, r, "1_Parametry");

                // Dynamiczne sprawdzanie czy to najlepsza konfiguracja
                if (koszt < lider.najlepszyKoszt) {
                    lider.najlepszyKoszt = koszt;
                    lider.alpha = a;
                    lider.beta = b;
                    lider.rho = r;
                    lider.liczbaMrowek = stala_liczba_mrowek;
                    cout << "   >>> NOWY LIDER FAZY 1! (Koszt: " << koszt << ")" << endl;
                }
            }
        }
    }

    cout << "\n--- Wynik Fazy 1 ---" << endl;
    cout << "Najlepsze parametry: Alpha=" << lider.alpha << ", Beta=" << lider.beta << ", Rho=" << lider.rho << endl;

    // =================================================================================================
    // FAZA 2: Dobór wielkości populacji (Liczby Mrówek)
    // Bierzemy wygrane parametry A, B, R z Fazy 1 i testujemy różne liczby mrówek.
    // =================================================================================================
    cout << "\n--- FAZA 2: Dobor liczby mrowek (dla zwyciezcow Fazy 1) ---\n" << endl;

    vector<int> test_mrowki = {25, 50, 100}; // Mało, Średnio, Dużo

    for (int m : test_mrowki) {
        // Pomijamy testowanie 50, jeśli już to zrobiliśmy w fazie 1 (optymalizacja czasu)
        if (m == 50 && lider.liczbaMrowek == 50) continue;

        int koszt = uruchomTest(nazwaPliku, graf, plikWynikowy, czas_krotki,
                                m, lider.alpha, lider.beta, lider.rho, "2_Populacja");

        if (koszt < lider.najlepszyKoszt) {
            lider.najlepszyKoszt = koszt;
            lider.liczbaMrowek = m;
            cout << "   >>> NOWY LIDER FAZY 2! (Mrowki: " << m << ", Koszt: " << koszt << ")" << endl;
        }
    }

    cout << "\n--- Wynik Fazy 2 ---" << endl;
    cout << "Najlepsza konfiguracja: Mr=" << lider.liczbaMrowek
         << ", A=" << lider.alpha << ", B=" << lider.beta << ", R=" << lider.rho << endl;

    // =================================================================================================
    // FAZA 3: Ostateczne starcie - Długie testy
    // Uruchamiamy absolutnie najlepszą konfigurację na długim czasie, aby zobaczyć limit możliwości.
    // =================================================================================================
    cout << "\n--- FAZA 3: Dlugie testy dla ZLOTEJ KONFIGURACJI ---\n" << endl;

    vector<int> dlugie_czasy = {180, 300}; // 3 minuty i 5 minut

    for (int czas : dlugie_czasy) {
        uruchomTest(nazwaPliku, graf, plikWynikowy, czas,
                    lider.liczbaMrowek, lider.alpha, lider.beta, lider.rho, "3_Final");
    }

    plikWynikowy.close();
    cout << "\n----------------------------------------------------" << endl;
    cout << "Wszystkie testy zakonczone. Wyniki w pliku 'wyniki_aco.csv'." << endl;

    return 0;
}