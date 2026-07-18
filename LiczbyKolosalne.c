// Projekt na przedmiot Wstęp do Programowania: Liczby Kolosalne
// Autor: Bartosz Ogórkiewicz
//
// Program implementuje kalkulator działający na tzw. liczbach kolosalnych.
// Liczby te są reprezentowane rekurencyjnie jako listy wykładników potęg
// dwójki. Wartością liczby jest suma 2^(wartość_wykładnika).
// Wykładniki są także w postaci liczb kolosalnych.
//
// Program obsługuje operacje dodawania, mnożenia, potęgowania (2^x)
// oraz operacje na stosie, zarządzając dynamicznie pamięcią.
// Kod realizuje arytmetykę o dowolnej precyzji (ograniczonej pamięcią).
//
// Niezmienniki:
// Funkcja wczytaj_kolosalna konstruuje liczbę wyłącznie przez wywołania dodaj_skladnik,
// więc zwracana liczba jest znormalizowana (lista wykładników ściśle malejąca,
// bez duplikatów, cyfry są znormalizowane).
// Na stosie znajdują się jedynie liczby w postaci znormalizowanej.
// Operacje na liczbach kolosalnych zwracają wynik w postaci znormalizowanej.
//
// Własność pamięci:
// Funkcje dodaj_skladnik(k, exp) oraz potega_dwojki(exp)
// przejmują własność exp i mogą exp zwolnić lub użyć.
// Funkcje dodaj(a, b) i mnoz(a, b) zużywają argumenty (zwalniają struktury a i b,
// a węzły cyfr przepinają/zwalniają w trakcie).
// Funkcja kopia_kolosalna tworzy nową strukturę.

#include <stdio.h>
#include <stdlib.h>

// DEFINICJE STRUKTUR

typedef struct Kolosalna Kolosalna;
typedef struct Cyfra Cyfra;

// Struktura Cyfra reprezentuje pojedynczy składnik sumy (jeden bit).
// Przechowuje wskaźnik na wykładnik (będący również liczbą kolosalną)
// oraz wskaźnik na kolejny element listy.
struct Cyfra {
    Kolosalna *wykladnik;
    Cyfra *nast;
};

struct Kolosalna {
    Cyfra *cyfry;
};

// PROTOTYPY FUNKCJI

void zwolnij_kolosalna(Kolosalna *k);
Kolosalna *zrob_zero(void);
Kolosalna *kopia_kolosalna(Kolosalna *k);
int porownaj_kolosalne(Kolosalna *a, Kolosalna *b);
void dodaj_skladnik(Kolosalna *k, Kolosalna *exp);
Kolosalna *dodaj(Kolosalna *a, Kolosalna *b);
Kolosalna *mnoz(Kolosalna *a, Kolosalna *b);
Kolosalna *potega_dwojki(Kolosalna *wykladnik);
Kolosalna *wczytaj_kolosalna(void);
void wypisz_kolosalna(Kolosalna *k);

// IMPLEMENTACJA LISTY I PAMIĘCI

// Funkcja odwraca kolejność elementów w liście jednokierunkowej.
Cyfra *odwroc_liste(Cyfra *glowa)
{
    Cyfra *poprz = NULL;
    Cyfra *akt = glowa;

    while(akt != NULL)
    {
        Cyfra *nast = akt->nast;
        akt->nast = poprz;
        poprz = akt;
        akt = nast;
    }

    return poprz;
}

// Funkcja pomocnicza dopinająca element na koniec listy.
// Używa wskaźnika na ogon (**ogon), dzięki czemu operacja wstawiania
// odbywa się w czasie stałym O(1), bez konieczności przechodzenia listy.
void dopnij_na_koniec(Cyfra **glowa, Cyfra **ogon, Cyfra *w)
{
    w->nast = NULL;

    if (*glowa == NULL)
    {
        *glowa = w;
        *ogon = w;
    }
    else
    {
        (*ogon)->nast = w;
        *ogon = w;
    }
}

// Funkcja rekurencyjnie zwalnia całą pamięć zajmowaną przez liczbę.
// Usuwa listę cyfr, a dla każdej cyfry wywołuje się rekurencyjnie,
// aby zwolnić pamięć zajmowaną przez jej wykładnik (liczbę kolosalną).
void zwolnij_kolosalna(Kolosalna *k)
{
    if(k == NULL)
    {
        return;
    }

    Cyfra *aktualna_cyfra = k->cyfry;

    while(aktualna_cyfra != NULL)
    {
        Cyfra *nastepnik = aktualna_cyfra->nast;
        // Rekurencyjne zwalnianie wykładnika aktualnej cyfry.
        zwolnij_kolosalna(aktualna_cyfra->wykladnik);
        free(aktualna_cyfra);
        aktualna_cyfra = nastepnik;
    }

    free(k);
}

// Funkcja tworzy kopię liczby kolosalnej.
// Jest niezbędna przy operacji duplikacji na stosie (':'), aby operacje
// na jednej liczbie nie psuły drugiej (zapewnia niezależność danych w pamięci).
Kolosalna *kopia_kolosalna(Kolosalna *k)
{
    if(k == NULL)
    {
        return NULL;
    }

    Kolosalna *nowa = malloc(sizeof(Kolosalna));
    nowa->cyfry = NULL;
    Cyfra *ostatnia = NULL;
    Cyfra *aktualna_cyfra = k->cyfry;

    while(aktualna_cyfra != NULL)
    {
        Cyfra *nowa_cyfra = malloc(sizeof(Cyfra));

        // Kopiowanie rekurencyjne wykładnika dla bieżącej cyfry.
        nowa_cyfra->wykladnik = kopia_kolosalna(aktualna_cyfra->wykladnik);
        nowa_cyfra->nast = NULL;

        if(nowa->cyfry == NULL)
        {
            nowa->cyfry = nowa_cyfra;
        }
        else
        {
            ostatnia->nast = nowa_cyfra;
        }

        ostatnia = nowa_cyfra;
        aktualna_cyfra = aktualna_cyfra->nast;
    }

    return nowa;
}

// IMPLEMENTACJA STOSU

typedef struct ElemStosu
{
    Kolosalna *wartosc;
    struct ElemStosu *nast;
} ElemStosu;

typedef struct Stos
{
    ElemStosu *gora;
} Stos;

// Inicjalizacja pustego stosu.
void stos_inicjalizacja(Stos *s)
{
    s->gora = NULL;
}

// Wstawienie liczby kolosalnej na wierzchołek stosu.
void stos_push(Stos *s, Kolosalna *k)
{
    ElemStosu *e = malloc(sizeof(ElemStosu));
    e->wartosc = k;
    e->nast = s->gora;
    s->gora = e;
}

// Zdjęcie liczby ze stosu. Funkcja zwraca wskaźnik na liczbę
// i zwalnia element listy stosu (ale nie samą liczbę).
Kolosalna *stos_pop(Stos *s)
{
    ElemStosu *e = s->gora;
    Kolosalna *k = e->wartosc;
    s->gora = e->nast;
    free(e);

    return k;
}

// Czyszczenie całego stosu przed zakończeniem programu.
// Zwalnia zarówno elementy stosu, jak i przechowywane liczby.
void stos_zwolnij(Stos *s)
{
    while(s->gora != NULL)
    {
        Kolosalna *k = stos_pop(s);
        zwolnij_kolosalna(k);
    }
}

// LOGIKA: PORÓWNYWANIE LICZB KOLOSALNYCH ORAZ TWORZENIE ZERA

// Funkcja porównuje dwie liczby kolosalne.
// Zwraca:
//  1 gdy a > b
// -1 gdy a < b
//  0 gdy a == b
// Porównanie odbywa się leksykograficznie na posortowanych listach
// wykładników. Większa liczba to ta, która ma większy "najstarszy" wykładnik.
int porownaj_kolosalne(Kolosalna *a, Kolosalna *b)
{
    Cyfra *cyfra_a = a->cyfry;
    Cyfra *cyfra_b = b->cyfry;

    while(cyfra_a != NULL && cyfra_b != NULL)
    {
        // Porównujemy wykładniki na bieżącej pozycji.
        int w = porownaj_kolosalne(cyfra_a->wykladnik, cyfra_b->wykladnik);

        if(w != 0)
        {
            return w;
        }

        cyfra_a = cyfra_a->nast;
        cyfra_b = cyfra_b->nast;
    }
    if(cyfra_a == NULL && cyfra_b == NULL)
    {
        return 0;
    }
    if(cyfra_a != NULL)
    {
        return 1;
    }

    return -1;
}

// Tworzy pustą liczbę kolosalną (reprezentującą matematyczne 0).
Kolosalna *zrob_zero(void)
{
    Kolosalna *k = malloc(sizeof(Kolosalna));
    k->cyfry = NULL;

    return k;
}

// FUNKCJA WCZYTUJĄCA I FUNKCJA WYPISUJĄCA LICZBĘ

// Funkcja wczytuje liczbę kolosalną z wejścia.
// Format danych to ciąg zer i jedynek interpretowany
// zgodnie z gramatyką:
// <kolosalna> ::= { "1" <cyfra> } "0"
// <cyfra> ::= <kolosalna>
// Wynik jest znormalizowany, ponieważ:
// dodaj_skladnik() wstawia wykładnik w odpowiednie miejsce (utrzymuje porządek malejący),
// oraz eliminuje duplikaty wykładników przez przeniesienie: 2^E + 2^E = 2^(E+1).
// Ponieważ wczytaj_kolosalna buduje wynik wyłącznie przez takie wstawienia,
// zwrócona liczba spełnia niezmiennik normalizacji.
Kolosalna *wczytaj_kolosalna(void)
{
    Kolosalna *wynik = zrob_zero();
    int znak;

    // Czytamy aż do zamknięcia bieżącego poziomu ('0').
    while((znak = getchar()) != '0')
    {
        // Rekurencyjne wczytanie wykładnika dla napotkanej jedynki.
        Kolosalna *wykladnik = wczytaj_kolosalna();
        dodaj_skladnik(wynik, wykladnik);
    }

    return wynik;
}

// Wypisuje liczbę w formacie tekstowym 1..0 (rekurencyjnie).
void wypisz_kolosalna(Kolosalna *k)
{
    Cyfra *aktualna_cyfra = k->cyfry;

    while(aktualna_cyfra != NULL)
    {
        putchar('1');
        wypisz_kolosalna(aktualna_cyfra->wykladnik);
        aktualna_cyfra = aktualna_cyfra->nast;
    }

    putchar('0');
}

// DZIAŁANIA NA LICZBACH KOLOSALNYCH

// Kluczowa funkcja algorytmu: wstawia składnik 2^exp do liczby kolosalnej k.
// Utrzymuje niezmiennik (k jest malejąca i bez duplikatów).
// Jeśli w liczbie k istnieje już taki sam wykładnik, następuje kolizja.
// Usuwa duplikat i robi przeniesienie: 2^E + 2^E = 2^(E+1),
// czyli exp := exp + 1 i próbuje wstawić ponownie.
void dodaj_skladnik(Kolosalna *k, Kolosalna *exp)
{
    Cyfra **pp = &k->cyfry;

    // Przeszukujemy listę, aby znaleźć miejsce dla wykładnika exp.
    // Lista jest utrzymywana w porządku malejącym.
    while (*pp != NULL)
    {
        int cmp = porownaj_kolosalne((*pp)->wykladnik, exp);

        // Jeśli bieżący wykładnik jest większy, idziemy dalej.
        if (cmp > 0)
        {
            pp = &(*pp)->nast;
            continue;
        }

        // Znaleziono identyczny wykładnik, a to oznacza przeniesienie.
        if (cmp == 0)
        {
            Cyfra *dup = *pp;
            *pp = dup->nast;

            zwolnij_kolosalna(dup->wykladnik);
            free(dup);

            // Inkrementacja wykładnika: exp = exp + 1.
            // Realizujemy to rekurencyjnie, dodając 2^0 do exp.
            dodaj_skladnik(exp, zrob_zero());

            // Wstawiamy nowy, powiększony wykładnik do liczby k.
            dodaj_skladnik(k, exp);
            return;
        }
        break;
    }

    // Brak kolizji: wstawiamy nowy składnik w znalezione miejsce.
    Cyfra *n = malloc(sizeof(Cyfra));
    n->wykladnik = exp;
    n->nast = *pp;
    *pp = n;
}

// Dodawanie a + b (zużywa argumenty).
// Algorytm scala trzy uporządkowane listy wykładników: a, b oraz przeniesienie.
// Pracujemy od najmniejszych wykładników (odwrócone listy), bo przeniesienie
// zawsze idzie do "wyższego" wykładnika (E -> E+1).
// Wynik składamy w kolejności rosnącej, dopinając węzły na koniec listy
// z użyciem wskaźnika ogona (bez przechodzenia listy). Na końcu odwracamy listę,
// aby otrzymać postać znormalizowaną (malejąca, bez duplikatów).
Kolosalna *dodaj(Kolosalna *a, Kolosalna *b)
{
    // Odwracamy listy, by zacząć dodawanie od najmniejszych potęg.
    Cyfra *cyfra_a = odwroc_liste(a->cyfry);
    Cyfra *cyfra_b = odwroc_liste(b->cyfry);

    // Zwalniamy same struktury główne, cyfry zostały "przejęte".
    a->cyfry = NULL;
    b->cyfry = NULL;
    free(a);
    free(b);

    Cyfra *wynik_odwrocony = NULL;
    Cyfra *ogon_wyniku = NULL;
    Cyfra *przeniesienie = NULL;

    // Pętla wykonuje się, dopóki mamy cyfry lub przeniesienie.
    while (cyfra_a != NULL || cyfra_b != NULL || przeniesienie != NULL)
    {
        // Pobieramy aktualne wykładniki z trzech źródeł (a, b, przeniesienie).
        Kolosalna *w_a = NULL;
        if (cyfra_a != NULL) w_a = cyfra_a->wykladnik;

        Kolosalna *w_b = NULL;
        if (cyfra_b != NULL) w_b = cyfra_b->wykladnik;

        Kolosalna *w_p = NULL;
        if (przeniesienie != NULL) w_p = przeniesienie->wykladnik;

        // Znalezienie najmniejszego wykładnika (aktualny "bit").
        Kolosalna *min_wykladnik = NULL;

        if (w_a != NULL) min_wykladnik = w_a;

        if (w_b != NULL)
        {
            if (min_wykladnik == NULL) min_wykladnik = w_b;
            else if (porownaj_kolosalne(w_b, min_wykladnik) < 0) min_wykladnik = w_b;
        }

        if (w_p != NULL)
        {
            if (min_wykladnik == NULL) min_wykladnik = w_p;
            else if (porownaj_kolosalne(w_p, min_wykladnik) < 0) min_wykladnik = w_p;
        }

        // Zliczenie wystąpień tego najmniejszego wykładnika.
        // Suma może wynosić: 0, 1, 2 lub 3.
        int suma = 0;
        Cyfra *uzyte_a = NULL;
        Cyfra *uzyte_b = NULL;
        Cyfra *uzyte_p = NULL;

        if (w_a != NULL && porownaj_kolosalne(w_a, min_wykladnik) == 0)
        {
            suma++;
            uzyte_a = cyfra_a;
            cyfra_a = cyfra_a->nast;
        }

        if (w_b != NULL && porownaj_kolosalne(w_b, min_wykladnik) == 0)
        {
            suma++;
            uzyte_b = cyfra_b;
            cyfra_b = cyfra_b->nast;
        }

        if (w_p != NULL && porownaj_kolosalne(w_p, min_wykladnik) == 0)
        {
            suma++;
            uzyte_p = przeniesienie;
            przeniesienie = NULL;
        }

        // Decyzja o bicie wyniku.
        // Jeśli suma jest nieparzysta (1 lub 3), bit trafia do wyniku.
        if (suma % 2 != 0)
        {
            Cyfra *do_wyniku = NULL;

            if (uzyte_a != NULL)
            {
                do_wyniku = uzyte_a;
                uzyte_a = NULL;
            }
            else if (uzyte_b != NULL)
            {
                do_wyniku = uzyte_b;
                uzyte_b = NULL;
            }
            else
            {
                do_wyniku = uzyte_p;
                uzyte_p = NULL;
            }

            dopnij_na_koniec(&wynik_odwrocony, &ogon_wyniku, do_wyniku);
        }

        // Decyzja o przeniesieniu.
        // Jeśli suma >= 2, tworzymy przeniesienie do wyższej potęgi.
        if (suma >= 2)
        {
            Cyfra *do_przeniesienia = NULL;

            if (uzyte_a != NULL)
            {
                do_przeniesienia = uzyte_a;
                uzyte_a = NULL;
            }
            else if (uzyte_b != NULL)
            {
                do_przeniesienia = uzyte_b;
                uzyte_b = NULL;
            }
            else
            {
                do_przeniesienia = uzyte_p;
                uzyte_p = NULL;
            }

            // Inkrementacja wykładnika przeniesienia (2^k + 2^k -> 2^(k+1))
            dodaj_skladnik(do_przeniesienia->wykladnik, zrob_zero());

            do_przeniesienia->nast = NULL;
            przeniesienie = do_przeniesienia;
        }

        // Usuwamy węzły, które brały udział w sumowaniu, ale nie zostały
        // użyte w wyniku ani w przeniesieniu.
        if (uzyte_a != NULL) { zwolnij_kolosalna(uzyte_a->wykladnik); free(uzyte_a); }
        if (uzyte_b != NULL) { zwolnij_kolosalna(uzyte_b->wykladnik); free(uzyte_b); }
        if (uzyte_p != NULL) { zwolnij_kolosalna(uzyte_p->wykladnik); free(uzyte_p); }
    }

    // Stworzenie i zwrócenie nowej liczby kolosalnej, która jest sumą a i b
    Kolosalna *wynik = malloc(sizeof(Kolosalna));

    // Odwrócenie listy cyfr posortowanej rosnąco, aby liczba była znormalizowana
    wynik->cyfry = odwroc_liste(wynik_odwrocony);

    return wynik;
}

// Tworzy liczbę kolosalną będącą potęgą dwójki: 2^wykladnik.
// Funkcja tworzy nową liczbę,
// której cyfrą jest dana liczba a, zatem jest w postaci 2^a
Kolosalna *potega_dwojki(Kolosalna *wykladnik)
{
    Kolosalna *k = malloc(sizeof(Kolosalna));
    Cyfra *aktualna_cyfra = malloc(sizeof(Cyfra));
    aktualna_cyfra->wykladnik = wykladnik;
    aktualna_cyfra->nast = NULL;
    k->cyfry = aktualna_cyfra;

    return k;
}

// Mnoży dwie liczby kolosalne a * b.
// Korzysta z prawa rozdzielności: (suma 2^ai) * (suma 2^bj)
// = suma wszystkich kombinacji 2^(ai + bj).
Kolosalna *mnoz(Kolosalna *a, Kolosalna *b)
{
    // Przypadek mnożenia przez zero.
    if (a->cyfry == NULL || b->cyfry == NULL)
    {
        zwolnij_kolosalna(a);
        zwolnij_kolosalna(b);
        return zrob_zero();
    }

    Kolosalna *wynik = zrob_zero();
    Cyfra *cyfra_a = a->cyfry;

    // Pętla "każdy z każdym".
    while(cyfra_a != NULL)
    {
        Cyfra *cyfra_b = b->cyfry;

        while(cyfra_b != NULL)
        {
            // Kopiujemy wykładniki, aby nie niszczyć liczb oryginalnych.
            Kolosalna *wykladnik_a = kopia_kolosalna(cyfra_a->wykladnik);
            Kolosalna *wykladnik_b = kopia_kolosalna(cyfra_b->wykladnik);

            // Mnożenie potęg to dodawanie wykładników: 2^x * 2^y = 2^(x+y).
            Kolosalna *suma_wykladnikow = dodaj(wykladnik_a, wykladnik_b);

            // Dodanie wyniku cząstkowego do sumy całkowitej.
            dodaj_skladnik(wynik, suma_wykladnikow);
            cyfra_b = cyfra_b->nast;
        }
        cyfra_a = cyfra_a->nast;
    }

    zwolnij_kolosalna(a);
    zwolnij_kolosalna(b);

    return wynik;
}

// Funkcja główna main(): obsługa kalkulatora,
// stworzenie stosu oraz obsługiwanie go w Odwrotnej Notacji Polskiej,
// wykonywanie operacji {. , : , ^ , + , *}.
int main()
{
    Stos s;
    stos_inicjalizacja(&s);
    int znak;

    while((znak = getchar()) != EOF)
    {
        switch(znak)
        {
            case '\n': // Ignorowanie końca wiersza.
                break;
            case '.': // Wypisanie i usunięcie liczby ze stosu.
            {
                // Założenie z treści zadania: stos_pop jest wywoływane tylko dla niepustego stosu.
                Kolosalna *liczba = stos_pop(&s);
                wypisz_kolosalna(liczba);
                putchar('\n');
                zwolnij_kolosalna(liczba);
                break;
            }
            case ':': // Duplikacja liczby kolosalnej będącej na szczycie stosu.
            {
                Kolosalna *liczba = stos_pop(&s);
                stos_push(&s, kopia_kolosalna(liczba));
                stos_push(&s, liczba);
                break;
            }
            case '^': // Operacja potęgi: 2^x.
            {
                Kolosalna *e = stos_pop(&s);
                stos_push(&s, potega_dwojki(e));
                break;
            }
            case '+': // Dodawanie dwóch liczb kolosalnych.
            {
                Kolosalna *b = stos_pop(&s);
                Kolosalna *a = stos_pop(&s);
                Kolosalna *wynik = dodaj(a, b);
                stos_push(&s, wynik);
                break;
            }
            case '*': // Mnożenie dwóch liczb kolosalnych.
            {
                Kolosalna *b = stos_pop(&s);
                Kolosalna *a = stos_pop(&s);
                Kolosalna *wynik = mnoz(a, b);
                stos_push(&s, wynik);
                break;
            }
            default: // Wczytanie nowej liczby.
            {
                // Jeśli znak nie jest poleceniem, zakładamy, że to początek
                // nowej liczby. Funkcja ungetc "zwraca" znak do bufora,
                // aby wczytaj_kolosalna mogła go poprawnie zinterpretować.
                ungetc(znak, stdin);
                Kolosalna *k = wczytaj_kolosalna();
                stos_push(&s, k);
                break;
            }
        }
    }
    // Zwolnienie stosu (stos po wykonaniu programu nie musi być pusty).
    stos_zwolnij(&s);

    return 0;
}
