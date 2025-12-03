#include "Mrowkowy.h"
#include <iostream>
#include <cmath>
#include <ctime>
#include <limits>
#include <algorithm>
#include <vector>

using namespace std;

Mrowkowy::Mrowkowy(Graf& g, int czas, int lMrowek, double a, double b, double r) {
    macierzKosztow = g.macierzKosztow;
    liczbaMiast = g.liczbaMiast;
    czasTrwania = czas;

    liczbaMrowek = lMrowek;
    alpha = a; // Waga Feromonu. Instynkt stadny. To parametr decydujący o tym, jak bardzo mrówka sugeruje się zapachem zostawionym przez inne mrówki.
    beta = b; // Waga Odległości. Instynkt indywidualny. To parametr decydujący o tym, jak bardzo mrówka sugeruje się odległością do celu.
    rho = r; // Współczynnik parowana feromonu (0.0 - 1.0). Im wyższy, tym szybciej feromon znika z krawędzi.
    Q = 100.0; // Stała feromonowa. Skaluje ilość zostawianego zapachu. Wartość 100 jest dobrana dla pliku a280.tsp (długość optymalnej trasy to 2579).
    // Idealnie więc powinno się ją dobrać w zależności od rozmiaru problemu.
    // Q używamy we wzorze: Delta_Feromon = Q / Koszt_Trasy.
    // Dlaczego 100.0?
    // Chodzi o skalowanie liczb. Jeśli trasa ma długość np. 2600 (jak w a280):
    // - Gdyby Q = 1.0, to mrówka zostawiłaby ślad: 1/2600 = 0.00038 (bardzo mało, blisko zera).
    // - Przy Q = 100.0, mrówka zostawia ślad: 100/2600 = 0.038 (konkretna wartość).
    // Dzięki temu 100, feromon jest "wyczuwalny" numerycznie i ma realny wpływ na wybór trasy.

    najlepszeRozwiazanie.najlepszyKoszt = numeric_limits<int>::max(); // Maksymalna wartość na start

    random_device rd; // Pobierz losowe ziarno z systemu (za każdym uruchomieniem programu inne)
    generator.seed(rd()); // Ustaw to ziarno w generatorze, żeby nie generował tych samych liczb co ostatnio
}

Mrowkowy::~Mrowkowy() { // Destruktor
    feromony.clear();
    macierzKosztow.clear();
}

// Algorytm 2-OPT do wygładzania trasy (usuwa przecięcia)
void Mrowkowy::optymalizuj2Opt(vector<int>& trasa, int& koszt) {
    bool poprawa = true; // Flaga do sprawdzania, czy dokonano poprawy
    while (poprawa) {  // Dopóki dokonujemy poprawek (jeśli dokona się przynajmniej jedna zamiana wśród wszystkich możliwych kombinacji
    // to pętla się powtarza). Jeśli została dokonana choć jedna zamiana, to układ miast się zmienił i mogą pojawić się nowe możliwości optymalizacji.

        poprawa = false; // Reset flagi na początek każdej iteracji
        for (int i = 0; i < liczbaMiast - 1; i++) {
            for (int j = i + 2; j < liczbaMiast; j++) {
                // Dla każdej krawędzi (i, i+1) oraz (j, j+1)
                // Sprawdzamy, czy zamiana na (i, j) oraz (i+1, j+1) daje zysk

                int A = trasa[i];
                int B = trasa[i + 1];
                int C = trasa[j];
                int D = trasa[(j + 1) % liczbaMiast]; // modulo dla pętli

                int obecnyKoszt = macierzKosztow[A][B] + macierzKosztow[C][D];
                int nowyKoszt = macierzKosztow[A][C] + macierzKosztow[B][D];

                if (nowyKoszt < obecnyKoszt) {
                    // Wykonaj zamianę (odwrócenie fragmentu trasy)
                    reverse(trasa.begin() + i + 1, trasa.begin() + j + 1); // j+1 bo reverse nie obejmuje końcowego iteratora
                    // Przykładowo i to punkt A, i+1 to punkt B, j to punkt C, j+1 to punkt D
                    // Obecnie mamy krawędzie: A-B oraz C-D. Chcemy je usunąć i połączyć na krzyż: A-C oraz B-D
                    // Przed zmianą: Start -> A -> [B -> ... -> C] -> D -> Koniec | Po zmianie: Start -> A -> [C -> ... -> B] -> D -> Koniec
                    poprawa = true;
                }
            }
        }
    }
    // Aktualizuj koszt po optymalizacji
    koszt = obliczKosztTrasy(trasa);
}

void Mrowkowy::inicjalizujFeromony() {
    // KROK 1: Obliczenie wartości startowej feromonów
    // Musi być ona BARDZO MAŁA. Dlaczego?
    // Wzór wyboru miasta to: P = (Feromon^Alpha) * (Widoczność^Beta).
    // Na starcie nie znamy dobrych tras, więc chcemy, żeby Feromon nie miał znaczenia.
    // Mrówki mają kierować się "Widocznością" (czyli wybierać najbliższe miasta - działać zachłannie).
    // Gdybyśmy dali tu np. 1.0, mrówki ignorowałyby odległości i błądziły losowo.

    // Wzór: 1.0 / (LiczbaMiast * 100).
    // Mianownik jest duży (dla 280 miast to 28000), więc wynik to ok. 0.000035.
    // To zapewnia "czystą kartę" - śladowy zapach wszędzie taki sam.
    double startowyFeromon = 1.0 / (double)(liczbaMiast * 100); // Wartość ta jest dobra dla pliku a280.tsp
    // Idealnie byłoby dostosować tę wartość do odległości w danym problemie, ale to wymagałoby dodatkowych obliczeń.

    // KROK 2: Wypełnienie macierzy feromonów.
    // Funkcja assign() czyści wektor i wypełnia go na nowo.
    // Parametr 1 (liczbaMiast): Tworzymy tyle wierszy, ile jest miast (macierz NxN).
    // Parametr 2 (vector<double>...): Każdy wiersz to wektor liczb typu double.
    // Wnętrze (...liczbaMiast, startowyFeromon): Każdy wiersz ma N kolumn wypełnionych naszą małą wartością.
    // Efekt: Każda ścieżka między dowolnymi miastami ma na start identyczny, minimalny poziom feromonu.
    feromony.assign(liczbaMiast, vector<double>(liczbaMiast, startowyFeromon));
}

int Mrowkowy::obliczKosztTrasy(const vector<int>& trasa) {
    int suma = 0;
    for (size_t i = 0; i < trasa.size() - 1; i++) { // -1 bo ostatni element łączy się z pierwszym poza pętlą
        suma += macierzKosztow[trasa[i]][trasa[i+1]];
    }
    suma += macierzKosztow[trasa.back()][trasa[0]]; // Dodaj jeśli powrót z ostatniego do pierwszego
    // .back() zwraca ostatni element wektora
    return suma;
}

int Mrowkowy::wybierzNastepneMiasto(int aktualneMiasto, const vector<bool>& odwiedzone) {
    vector<double> p(liczbaMiast, 0.0); // Prawdopodobieństwa wyboru każdego miasta, zainicjalizowane na 0.0
    double sumaP = 0.0;
    bool znaleziono = false;

    for (int i = 0; i < liczbaMiast; i++) { // Iterujemy po wszystkich miastach
        if (!odwiedzone[i]) { // Jeśli miasto nie zostało jeszcze odwiedzone
            znaleziono = true; // Czyli przynajmniej jedno miasto jest dostępne
            double dist = (double)macierzKosztow[aktualneMiasto][i]; // Odległość do miasta i
            if (dist < 0.1) dist = 0.1; // Unikamy dzielenia przez zero (jeśli odległość jest 0, ustawiamy na małą wartość)

            // Standardowy wzór ACO
            // Beta musi być wysoka (np. 5.0), żeby mrówki szanowały odległość
            double eta = 1.0 / dist; // Widoczność (im bliżej, tym większa widoczność)
            double tau = feromony[aktualneMiasto][i]; // Poziom feromonu na krawędzi

            double val = pow(tau, alpha) * pow(eta, beta); // Wzór na prawdopodobieństwo wyboru: P = (Feromon^Alpha) * (Widoczność^Beta)
            p[i] = val; // Przechowujemy wartość prawdopodobieństwa dla miasta i
            sumaP += val; // Sumujemy wszystkie wartości
        }
    }

    if (!znaleziono || sumaP == 0.0) { // Jeśli nie ma dostępnych miast lub suma prawdopodobieństw to 0 (błąd numeryczny)
        return -1; // Zwracamy -1 jako błąd
    }

    // Ruletka
    uniform_real_distribution<> dist(0.0, sumaP); // Losowanie liczby z zakresu od 0 do sumaP
    double los = dist(generator); // To jest nasza "kulka", która wylądowała w jakimś punkcie na obwodzie koła.
    double cur = 0.0; // Bieżąca suma

    for (int i = 0; i < liczbaMiast; i++) { // Iterujemy po wszystkich miastach
        if (!odwiedzone[i]) { // Tylko te, które nie zostały odwiedzone
            cur += p[i]; // Dodajemy prawdopodobieństwo miasta "i" do bieżącej sumy
            if (cur >= los) return i; // Jeśli bieżąca suma przekroczyła wylosowaną wartość, to znaczy, że kulka zatrzymała się na tym mieście
        }
    }

    // Zabezpieczenie na wypadek błędów numerycznych
    return -1;
}

void Mrowkowy::aktualizujFeromony(const vector<Mrowka>& mrowki) {
    // 1. Parowanie
    for (auto& row : feromony) { // Dla każdego wiersza w macierzy feromonów
        for (auto& val : row) { // Dla każdej wartości w wierszu
            val *= (1.0 - rho); // Parowanie feromonu
            if (val < 1e-9) val = 1e-9; // Jeśli feromon spadnie poniżej bardzo małej wartości, ustawiamy go na tę wartość (zapobiega zerowaniu)
        }
    }

    // 2. Wzmocnienie ELITARNE (Tylko najlepsza mrówka w historii znaczy teren)
    // To zapobiega rozmywaniu feromonów przez słabe mrówki.
    if (!najlepszeRozwiazanie.najlepszaTrasa.empty()) { // Jeśli mamy już jakieś najlepsze rozwiązanie
        // Waga elity: Q / koszt
        double delta = Q / (double)najlepszeRozwiazanie.najlepszyKoszt; // Ilość feromonu do dodania na krawędziach najlepszej trasy

        const auto& trasa = najlepszeRozwiazanie.najlepszaTrasa; // Skrót do najlepszej trasy
        for (size_t i = 0; i < trasa.size() - 1; i++) { // Aktualizacja feromonów na krawędziach najlepszej trasy
            int u = trasa[i]; // Aktualne miasto
            int v = trasa[i+1]; // Następne miasto
            feromony[u][v] += delta; // Dodajemy feromon na krawędzi u->v
            feromony[v][u] += delta; // Dodajemy feromon na krawędzi v->u (graf nieskierowany)
        }
        // Powrót
        int u = trasa.back(); // Ostatnie miasto
        int v = trasa[0]; // Pierwsze miasto
        feromony[u][v] += delta; // Dodajemy feromon na krawędzi u->v
        feromony[v][u] += delta; // Dodajemy feromon na krawędzi v->u (graf nieskierowany)
    }
}

void Mrowkowy::algorytm(bool trybCichy) {
    inicjalizujFeromony(); // Inicjalizacja feromonów na start (mała wartość niezerowa wszędzie)
    clock_t start = clock(); // Pobierz czas startu algorytmu
    double czas = 0; // Zmienna do śledzenia upływającego czasu

    if(!trybCichy) cout << "Start ACO + 2-OPT..." << endl; // Informacja o starcie algorytmu

    while (czas < czasTrwania) { // Główna pętla algorytmu, działa do osiągnięcia kryterium stopu (czasTrwania w sekundach)
        vector<Mrowka> populacja(liczbaMrowek); // Tworzymy wektor mrówek o rozmiarze liczbaMrowek

        // --- Etap 1: Konstrukcja rozwiązań ---
        for (int k = 0; k < liczbaMrowek; k++) { // Dla każdej mrówki w populacji
            populacja[k].odwiedzone.assign(liczbaMiast, false); // Inicjalizacja wektora odwiedzonych miast na false

            // Losowy start
            uniform_int_distribution<> d(0, liczbaMiast - 1); // Narzędzie do losowania liczb z zakresu [0, liczbaMiast-1]
            int startNode = d(generator); // Losujemy miasto startowe dla mrówki

            populacja[k].trasa.reserve(liczbaMiast); // Rezerwujemy miejsce na trasę (optymalizacja)
            populacja[k].trasa.push_back(startNode); // Dodajemy miasto startowe do trasy
            populacja[k].odwiedzone[startNode] = true; // Oznaczamy miasto startowe jako odwiedzone

            for (int i = 0; i < liczbaMiast - 1; i++) { // Budujemy trasę, aż odwiedzimy wszystkie miasta (poza startowym)
                int curr = populacja[k].trasa.back(); // Bieżące miasto to ostatnie dodane do trasy
                int next = wybierzNastepneMiasto(curr, populacja[k].odwiedzone); // Wybieramy następne miasto na podstawie feromonów i odległości
                populacja[k].trasa.push_back(next); // Dodajemy wybrane miasto do trasy
                populacja[k].odwiedzone[next] = true; // Oznaczamy je jako odwiedzone
            }

            populacja[k].kosztTrasy = obliczKosztTrasy(populacja[k].trasa); // Obliczamy koszt trasy mrówki

            // --- Etap 2: Lokalna optymalizacja (2-OPT) ---
            // Optymalizujemy każdą mrówkę (lub tylko te obiecujące, tu: każdą)
            // To jest klucz do pobicia wyniku < 2800
            optymalizuj2Opt(populacja[k].trasa, populacja[k].kosztTrasy); // Optymalizacja trasy i aktualizacja kosztu

            // Sprawdzenie rekordu
            if (populacja[k].kosztTrasy < najlepszeRozwiazanie.najlepszyKoszt) {
                najlepszeRozwiazanie.najlepszyKoszt = populacja[k].kosztTrasy;
                najlepszeRozwiazanie.najlepszaTrasa = populacja[k].trasa;
                czasNajlepszegoRozwiazania = (clock() - start) / (double)CLOCKS_PER_SEC;
                if(!trybCichy) {
                    // cout << "Nowy rekord: " << najlepszeRozwiazanie.najlepszyKoszt << endl;
                }
            }
        }

        // --- Etap 3: Aktualizacja Feromonów ---
        aktualizujFeromony(populacja);

        czas = (clock() - start) / (double)CLOCKS_PER_SEC;
    }

    if (!trybCichy) {
        cout << "------------------------------------------" << endl;
        cout << "Algorytm Mrowkowy zakonczony." << endl;
        cout << "Najlepszy znaleziony koszt: " << najlepszeRozwiazanie.najlepszyKoszt
             << " w czasie: " << czasNajlepszegoRozwiazania << "s" << endl;
        cout << "------------------------------------------" << endl;
    }
}

void Mrowkowy::wypiszTrase(const vector<int>& trasa) {
    if (trasa.empty()) return;
    for (size_t i = 0; i < trasa.size(); ++i) {
        cout << trasa[i];
        if (i < trasa.size() - 1) cout << "->";
    }
    cout << "->" << trasa[0] << endl;
}