//
// Created by Mati on 01.12.2025.
//

#ifndef ANT_ALGORITHM_TSP_GRAF_H
#define ANT_ALGORITHM_TSP_GRAF_H


#include <vector>
#include <iostream>
#include <fstream>
#include <filesystem>
#include <string>
using namespace std;

class Graf
{
private:
    //
public:
    int liczbaMiast;

    Graf();
    ~Graf();
    void wczytajPlik();
    void wczytajPlik(const string& nazwaPliku);
    vector<vector<int>> macierzKosztow;
    string nazwaZaladowanegoPliku;
};


#endif //ANT_ALGORITHM_TSP_GRAF_H
