#include <stdio.h>
#include <stdbool.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include <math.h>


#ifndef GPS_BIBLIOTEKA_H
#define GPS_BIBLIOTEKA_H
#define I2C_PORT i2c0
#define PIN_SDA  4
#define PIN_SCL  5

struct pozycja
{
    int liczba_satelitow;
    double dlugosc_geograficzna;
    double szerokosc_geograficzna;
    double wysokosc_nad_elipsoida;
    double wysokosc_nad_poz_morza;
    double dokladnosc_pozioma;
    double dokladnosc_pionowa;
};

void wypisanie_pozycji(struct pozycja polozenie);
bool pelen_odczyt_danych(struct pozycja* polozenie);
bool pelen_odczyt_danych_srednia(struct pozycja* polozenie);
void inicjalizacja_gps();
double kat_do_obrotu(struct pozycja antena, struct pozycja lazik);



#endif