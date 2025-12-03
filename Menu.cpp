#include "Menu.h"
#include <limits>
#include <clocale>

using namespace std;

Menu::Menu() {
    // Domyślne wartości dla Algorytmu Mrówkowego
    kryteriumStopu = 60;

    graf.wczytajPlik("a280.tsp"); // Domyślny plik, jeśli istnieje

    liczbaMrowek = 50; // Liczba "robotników", których wypuszczamy na mapę w jednej turze
    alpha = 1.0; // Waga Feromonu. Instynkt stadny. To parametr decydujący o tym, jak bardzo mrówka sugeruje się zapachem zostawionym przez inne mrówki.
    beta = 5.0; // Waga Odległości. Instynkt indywidualny. To parametr decydujący o tym, jak bardzo mrówka sugeruje się odległością do celu.
    rho = 0.5; // Współczynnik parowania feromonu (0.0 - 1.0). Im wyższy, tym szybciej feromon znika z krawędzi.
}

void Menu::wyswietlAktualneParametry() {
    cout << endl;
    cout << " ------------------------------------------ " << endl;
    cout << "         AKTUALNE PARAMETRY (ACO) " << endl;
    cout << " ------------------------------------------ " << endl;
    cout << " 1. Zaladowany graf        : " << graf.nazwaZaladowanegoPliku << endl;
    cout << " 2. Kryterium stopu        : " << kryteriumStopu << "s" << endl;
    cout << " --- Parametry Algorytmu --- " << endl;
    cout << " 3. Liczba mrowek          : " << liczbaMrowek << endl;
    cout << " 4. Alpha (wplyw feromonu) : " << alpha << endl;
    cout << " 5. Beta (wplyw odleglosc): " << beta << endl;
    cout << " 6. Rho (parowanie 0-1)    : " << rho << endl;
    cout << " ------------------------------------------ " << endl;
}

int Menu::mainMenu() {
    // Ustawienie polskiej lokalizacji
    setlocale(LC_CTYPE, "Polish");

    cout << endl << "TIO, Projekt 3 - Algorytm Mrowkowy" << endl;

    char wybor = 0;
    int temp_int;
    double temp_double;

    while (true) {
        cout << endl;
        cout << "             Menu ACO " << endl;
        cout << " ----------------------------- " << endl;
        cout << "Wybierz opcje: " << endl
             << "1. Wczytaj dane z pliku" << endl
             << "2. Wprowadz kryterium stopu" << endl
             << "3. Ustaw liczbe mrowek" << endl
             << "4. Ustaw wspolczynnik Alpha" << endl
             << "5. Ustaw wspolczynnik Beta" << endl
             << "6. Ustaw wspolczynnik Rho" << endl
             << "9. Wyswietl aktualne parametry" << endl
             << "s. Start Algorytmu Mrowkowego" << endl
             << "0. Wyjscie" << endl << endl;
        cout << "Wpisz swoj wybor: ";

        cin >> wybor;
        cout << endl;

        // Wykonanie akcji zgodnie z wyborem użytkownika
        if (cin.fail()) { // Sprawdzenie, czy wystąpił błąd podczas wczytywania
            cout << "Wprowadzono niepoprawny znak. Sprobuj ponownie." << endl;
            cin.clear();// Resetowanie flagi błędu i "odblokowanie" strumienia cin
            cin.ignore(numeric_limits<streamsize>::max(), '\n'); // Czyszczenie bufora wejściowego z błędnych danych
            continue; // Pomiń resztę pętli i wyświetl menu od nowa
        }

        switch (wybor) {
            case '1':
                graf.wczytajPlik();
                break;
            case '2':
                cout << "Wprowadz kryterium stopu (w sekundach): ";
                cin >> temp_int;
                if (cin.fail() || temp_int <= 0) {
                    cout << "Blad: Wymagana dodatnia liczba calkowita." << endl;
                    cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
                } else {
                    kryteriumStopu = temp_int;
                    cout << "Ustawiono kryterium stopu na: " << kryteriumStopu << "s" << endl;
                }
                break;
            case '3':
                cout << "Wprowadz liczbe mrowek: ";
                cin >> temp_int;
                if (cin.fail() || temp_int < 1) {
                    cout << "Blad: Liczba mrowek musi byc wieksza od 0." << endl;
                    cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
                } else {
                    liczbaMrowek = temp_int;
                    cout << "Ustawiono liczbe mrowek na: " << liczbaMrowek << endl;
                }
                break;
            case '4':
                cout << "Wprowadz Alpha (zazwyczaj 0.5 - 2.0): ";
                cin >> temp_double;
                if (cin.fail() || temp_double < 0.0) {
                    cout << "Blad: Wymagana liczba nieujemna." << endl;
                    cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
                } else {
                    alpha = temp_double;
                    cout << "Ustawiono Alpha na: " << alpha << endl;
                }
                break;
            case '5':
                cout << "Wprowadz Beta (zazwyczaj 2.0 - 5.0): ";
                cin >> temp_double;
                if (cin.fail() || temp_double < 0.0) {
                    cout << "Blad: Wymagana liczba nieujemna." << endl;
                    cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
                } else {
                    beta = temp_double;
                    cout << "Ustawiono Beta na: " << beta << endl;
                }
                break;
            case '6':
                cout << "Wprowadz Rho (parowanie, zakres 0.0 - 1.0): ";
                cin >> temp_double;
                if (cin.fail() || temp_double < 0.0 || temp_double > 1.0) {
                    cout << "Blad: Wymagana liczba z przedzialu [0.0, 1.0]." << endl;
                    cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
                } else {
                    rho = temp_double;
                    cout << "Ustawiono Rho na: " << rho << endl;
                }
                break;
            case '9':
                wyswietlAktualneParametry();
                break;
            case 's':
                if (!graf.macierzKosztow.empty()) {
                    cout << "--- Uruchamianie Algorytmu Mrowkowego ---" << endl;
                    Mrowkowy aco(graf, kryteriumStopu, liczbaMrowek, alpha, beta, rho);
                    aco.algorytm();
                    cout << "Znaleziona trasa:" << endl;
                    aco.wypiszTrase(aco.najlepszeRozwiazanie.najlepszaTrasa);
                } else {
                    cout << "Blad: Nie wczytano grafu!" << endl;
                }
                break;
            case '0':
                cout << "Zakonczenie programu" << endl;
                return 0;
            default:
                cout << "Wybrana opcja jest niepoprawna!" << endl;
                break;
        }
    }
}