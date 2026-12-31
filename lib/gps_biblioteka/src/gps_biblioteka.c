#include "gps_biblioteka.h"
static uint8_t adres_gps=0;
static uint8_t dane[256]={0};
static uint8_t ramka[100];
void wypisanie_pozycji(struct pozycja polozenie)
{
    printf("liczba satelitow: %d\t",polozenie.liczba_satelitow);
    printf("dlugosc geograficzna: %lf\t",polozenie.dlugosc_geograficzna);
    printf("szerokosc geograficzna: %lf\t\n",polozenie.szerokosc_geograficzna);
    printf("wysokosc nad elipsoida: %lf\t", polozenie.wysokosc_nad_elipsoida);
    printf("wysokosc nad poziomem morza: %lf\t\n", polozenie.wysokosc_nad_poz_morza);
    printf("dokladnosc pozioma: %lf\t",polozenie.dokladnosc_pozioma);
    printf("dokladnosc pionowa: %lf\t\n",polozenie.dokladnosc_pionowa);
}
static bool czy_adres(uint8_t adres)
{
    int a; //zapisujemy ilosc odczytanych bajtow
    uint8_t pom;
    a=i2c_read_blocking(I2C_PORT,adres,&pom,1,0);
    if(a==1) return true;
    return false;
}
static void ustaw_gps_0xFD() //potrzebne by moc odczytac liczbe bajtow w buforze, to sa dwa nastepne bajty
{
    uint8_t do_wyslania=0xFD;
    i2c_write_blocking(I2C_PORT,adres_gps, &do_wyslania, 1,true);

}
static bool odczytaj_liczbe_bajtow_w_buforze(uint16_t* liczba_bajtow_w_buforze) 
{
    ustaw_gps_0xFD();
    uint8_t pierwszy;
    uint8_t drugi;
    *liczba_bajtow_w_buforze=0;
    if(i2c_read_blocking(I2C_PORT,adres_gps,&pierwszy,1,true)!=1)
    {
        printf("blad czytania");
        return false;
    }
    if(i2c_read_blocking(I2C_PORT,adres_gps,&drugi,1,false)!=1)
    {
        printf("blad czytania");
        return false;
    }
    *liczba_bajtow_w_buforze=pierwszy*256+drugi;
    return true;
}
static void oproznij_bufor() //powtorka po to bo w trakcie czyszczenia moze doslac, my chcemy miec w miare czysty
{
    uint16_t liczba_bajtow_w_buforze=0;
    uint8_t niepotrzebne_dane[64];
    for(int i=0;i<3;i++)
    {
        if(!odczytaj_liczbe_bajtow_w_buforze(&liczba_bajtow_w_buforze)) return;
        if(liczba_bajtow_w_buforze==0) return;
        while(liczba_bajtow_w_buforze>64)
        {
            i2c_read_blocking(I2C_PORT,adres_gps,niepotrzebne_dane,64,true);
            liczba_bajtow_w_buforze-=64;
        }
        i2c_read_blocking(I2C_PORT,adres_gps,niepotrzebne_dane,liczba_bajtow_w_buforze,false);
    }

}
static void sprawdzenie_adresu()
{
    if (czy_adres(0x42)) adres_gps = 0x42;
    else {
        while (true)
        {
            printf("Nie znaleziono gpsa pod 0x42 - sprawdz kable\n");
        } 
    }
}
static bool prosba_o_przeslanie_pozycji()
{
    const uint8_t dane_do_wyslania[8]={0xB5,0x62,0x01,0x07,0x00,0x00,0x08,0x19};
    if(i2c_write_blocking(I2C_PORT,adres_gps,dane_do_wyslania,8,false)!=8)
    {
        printf("blad prosby o dane\n");
        return false;
    }
    return true;
}
static void wypisz(uint8_t* dane,uint16_t dlugosc)
{
    for(int i=0;i<dlugosc;i++)
    {
        printf("%x\t",dane[i]);
    }
    printf("\n\n\n\n");
}
static void oproznij_dane()
{
    for(int i=0;i<256;i++)
    {
        dane[i] = 0;
    }
}
static void oproznij_ramke()
{
    for(int i=0;i<100;i++)
    {
        ramka[i] = 0;
    }
}
static bool czytanie_danych() 
{
    oproznij_bufor();
    oproznij_dane();
    uint16_t liczba_bajtow_w_buforze=0;
    int limit_czasowy=0;
    if(!prosba_o_przeslanie_pozycji()) return false;
    do
    {
        if(limit_czasowy>21) return false;
        odczytaj_liczbe_bajtow_w_buforze(&liczba_bajtow_w_buforze);
        sleep_ms(50);
        limit_czasowy+=1;
    }
    while(liczba_bajtow_w_buforze<100); //czekamy az bedzie cala ramka
    if(liczba_bajtow_w_buforze<256)
    {
        i2c_read_blocking(I2C_PORT,adres_gps,dane,liczba_bajtow_w_buforze,0);
    } 
    return true;
}
static int szukanie_poczatku_ramki(uint16_t dlugosc)
{
    int indeks=0;
    for(int i=0;i<dlugosc;i++)
    {
        indeks=dane[i];
        if(indeks==0xB5) return i;
    }
    return -1;
}
static uint16_t dlugosc_ramki(int poczatek_ramki)
{
    uint16_t dlugosc;
    dlugosc = dane[poczatek_ramki+4]+dane[poczatek_ramki+5]*256;
    return dlugosc;
}
static bool sprawdzenie_czy_dobra_ramka(int poczatek_ramki)
{
    if(dane[poczatek_ramki+1]==0x62 && dane[poczatek_ramki+2]==0x01 
    && dane[poczatek_ramki+3]==0x07 && dlugosc_ramki(poczatek_ramki)==92) return true;
    return false;
}

static bool suma_kontrolna(int poczatek_ramki)
{
    uint8_t pierwszy=0, drugi=0;
    for(int i=2;i<dlugosc_ramki(poczatek_ramki)+6;i++)
    {
        pierwszy+=dane[poczatek_ramki+i];
        drugi+=pierwszy;
    }
    if(pierwszy == dane[poczatek_ramki+98] && drugi == dane[poczatek_ramki+99]) return true;
    return false;
}
static bool interpretacja_danych(int *poczatek_ramki)
{
    *poczatek_ramki=szukanie_poczatku_ramki(156);
    if(*poczatek_ramki == -1) return false;
    if(!sprawdzenie_czy_dobra_ramka(*poczatek_ramki)) return false;
    if(!suma_kontrolna(*poczatek_ramki)) return false;
    return true;

}
static void dane_do_ramki(int poczatek_ramki)
{
    oproznij_ramke();
    for(int i=0; i<100; i++)
    {
        ramka[i] = dane[poczatek_ramki+i];
    }
}
static uint32_t zlozenie_4_bajtow(int poczatek)
{
    uint32_t zlozenie;
    zlozenie = (uint32_t)ramka[poczatek] + ((uint32_t)ramka[poczatek+1] << 8) + ((uint32_t)ramka[poczatek+2] << 16) + ((uint32_t)ramka[poczatek+3] << 24);
    return zlozenie;
}
static bool czy_ramka_ma_dane()
{
    uint32_t dokladnosc_pozioma;
    if(ramka[26]!=3) return false;
    if(!(ramka[27] & 1)) return false;
    dokladnosc_pozioma = zlozenie_4_bajtow(46);
    if(dokladnosc_pozioma > 25000 ) return false; // sprawdzanie czy dokladnosc jest ponizej 25 metrow
    return true; 
}
static double liczenie_szerokosci_lub_dlugosci(uint8_t poczatek)
{
    double wynik;
    int32_t stopnie;
    stopnie = zlozenie_4_bajtow(poczatek);
    wynik = (double)stopnie / 10000000;
    return wynik;
}
static double liczenie_wysokosci(int poczatek)
{
    double wynik;
    int32_t pomocnicza = (int32_t)zlozenie_4_bajtow(poczatek);
    wynik = (double)pomocnicza / 1000;
    return wynik;
}
static double liczenie_dokladnosci(int poczatek)
{
    double wynik;
    uint32_t pomocnicza = zlozenie_4_bajtow(poczatek);
    wynik = (double) pomocnicza / 1000;
    return wynik;
}
static void przekazanie_danych_do_struktury(struct pozycja* polozenie)
{
    polozenie->liczba_satelitow = ramka[29];
    polozenie->dlugosc_geograficzna = liczenie_szerokosci_lub_dlugosci(30);
    polozenie->szerokosc_geograficzna = liczenie_szerokosci_lub_dlugosci(34);
    polozenie->dokladnosc_pionowa = liczenie_dokladnosci(50);
    polozenie->dokladnosc_pozioma = liczenie_dokladnosci(46);
    polozenie->wysokosc_nad_elipsoida = liczenie_wysokosci(38);
    polozenie->wysokosc_nad_poz_morza = liczenie_wysokosci(42);
}
void inicjalizacja_gps()
{
    i2c_init(I2C_PORT, 100000);  //wlaczenie kontrolera
    gpio_set_function(PIN_SDA, GPIO_FUNC_I2C); 
    gpio_set_function(PIN_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(PIN_SDA); //rezystory
    gpio_pull_up(PIN_SCL);
    sprawdzenie_adresu();
    oproznij_bufor();

}
bool pelen_odczyt_danych(struct pozycja* polozenie)
{
    int poczatek_ramki;
    if(!czytanie_danych()) return false;
    if(!interpretacja_danych(&poczatek_ramki)) return false;
    dane_do_ramki(poczatek_ramki);
    if(!czy_ramka_ma_dane()) return false;
    przekazanie_danych_do_struktury(polozenie);  
    return true;            
}
static double stopnie_na_radiany(double stopnie)
{
    double radiany = 0;
    double pi = acos(-1);
    radiany = stopnie * pi / 180;
    return radiany;

}
double kat_do_obrotu(struct pozycja antena, struct pozycja lazik)
{
    double kat = 0;
    double pierwszy, drugi;
    pierwszy = stopnie_na_radiany(lazik.dlugosc_geograficzna) - stopnie_na_radiany(antena.dlugosc_geograficzna);
    pierwszy = sin(pierwszy) * cos(stopnie_na_radiany(lazik.szerokosc_geograficzna));
    drugi = stopnie_na_radiany(lazik.dlugosc_geograficzna) - stopnie_na_radiany(antena.dlugosc_geograficzna);
    drugi = cos(drugi);
    drugi = drugi * sin(stopnie_na_radiany(antena.szerokosc_geograficzna)) * cos(stopnie_na_radiany(lazik.szerokosc_geograficzna));
    drugi = cos(stopnie_na_radiany(antena.szerokosc_geograficzna)) * sin(stopnie_na_radiany(lazik.szerokosc_geograficzna)) - drugi;
    kat = atan2(pierwszy, drugi);
    return kat;
}
bool pelen_odczyt_danych_srednia(struct pozycja* polozenie)
{
    polozenie->dlugosc_geograficzna = 0;
    polozenie->szerokosc_geograficzna = 0;
    polozenie->dokladnosc_pionowa = 0;
    polozenie->dokladnosc_pozioma = 0;
    polozenie->liczba_satelitow = 0;
    polozenie->wysokosc_nad_elipsoida = 0;
    polozenie->wysokosc_nad_poz_morza = 0;
    struct pozycja pozycja_pomocnicza;
    int licznik=0;
    while(licznik!=10)
    {
        if(pelen_odczyt_danych(&pozycja_pomocnicza)) 
        {
            licznik+=1;
            polozenie->dlugosc_geograficzna += pozycja_pomocnicza.dlugosc_geograficzna;
            polozenie->szerokosc_geograficzna += pozycja_pomocnicza.szerokosc_geograficzna;
            polozenie->dokladnosc_pionowa += pozycja_pomocnicza.dokladnosc_pionowa;
            polozenie->dokladnosc_pozioma += pozycja_pomocnicza.dokladnosc_pozioma;
            polozenie->liczba_satelitow += pozycja_pomocnicza.liczba_satelitow;
            polozenie->wysokosc_nad_elipsoida += pozycja_pomocnicza.wysokosc_nad_elipsoida;
            polozenie->wysokosc_nad_poz_morza += pozycja_pomocnicza.wysokosc_nad_poz_morza;
        }

    }
    polozenie->dlugosc_geograficzna /= 10;
    polozenie->szerokosc_geograficzna /=10;
    polozenie->dokladnosc_pionowa /= 10;
    polozenie->dokladnosc_pozioma /= 10;
    polozenie->liczba_satelitow /= 10;
    polozenie->wysokosc_nad_elipsoida /= 10;
    polozenie->wysokosc_nad_poz_morza /= 10;
}
/*
 * Pola UBX-NAV-PVT w tablicy ramka[] (pozycja od poczatku ramki, od B5)
 * Wartosci wielobajtowe: little-endian (mlodszy bajt pierwszy)
 *
 * +------------------------------+---------+---------+----------+------------------+----------------------------+
 * | Pole                         | Pozycja | Bajty   | Typ      | Jednostka        | Jednostka po przeliczeniu  |
 * +------------------------------+---------+---------+----------+------------------+----------------------------+
 * | typ fixa (3 = 3D)            |   26    |    1    | uint8_t  | kod 0..5         | kod 0..5                   |
 * | flagi (bit 0 = fix OK)       |   27    |    1    | uint8_t  | bity             | bity                       |
 * | liczba satelitow             |   29    |    1    | uint8_t  | szt.             | szt.                       |
 * | dlugosc geograficzna         |   30    |    4    | int32_t  | stopnie * 1e-7   | stopnie                    |
 * | szerokosc geograficzna       |   34    |    4    | int32_t  | stopnie * 1e-7   | stopnie                    |
 * | wysokosc nad elipsoida       |   38    |    4    | int32_t  | mm               | m                          |
 * | wysokosc nad poz. morza      |   42    |    4    | int32_t  | mm               | m                          |
 * | dokladnosc pozioma           |   46    |    4    | uint32_t | mm               | m                          |
 * | dokladnosc pionowa           |   50    |    4    | uint32_t | mm               | m                          |
 * +------------------------------+---------+---------+----------+------------------+----------------------------+
 */
/*
 * Połączenie I2C: SparkFun ZED-F9P (Qwiic) -> Raspberry Pi Pico
 *
 *  Przewód Qwiic | Sygnał | Pico      | Nr nóżki
 *  --------------+--------+-----------+---------
 *  Czarny        | GND    | GND       | 8
 *  Czerwony      | 3,3 V  | 3V3(OUT)  | 36
 *  Niebieski     | SDA    | GP4       | 6
 *  Żółty         | SCL    | GP5       | 7
 *
 *  Magistrala: i2c0
 *  UWAGA: tylko 3,3 V, nie podłączać do VBUS ani VSYS!
 */