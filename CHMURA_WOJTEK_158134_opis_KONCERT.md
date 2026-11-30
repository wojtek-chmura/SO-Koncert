# Opis projektu — Temat 14: Koncert

* **Autor:** Wojtek Chmura
* **Nr albumu:** 158134
* **Repozytorium GitHub:** https://github.com/wojtek-chmura/SO-Koncert

---

## 1. Szczegółowy opis projektu i założenia symulacyjne

Przedmiotem projektu jest symulacja wieloprocesowa funkcjonowania sali koncertowej (muzyka klasyczna). Model odwzorowuje pełną dynamikę obsługi widzów: od internetowej rezerwacji biletów z limitem czasu, przez rynek wtórny (odsprzedaż i zwroty), aż po organizację ruchu wewnątrz budynku za pomocą gongów akustycznych oraz obsługę sytuacji awaryjnych.

### Układ przestrzenny i pojemność sali
Całkowita pojemność obiektu wyliczana jest ze wzoru $N = P + B + 10 \cdot L$:
* **Parter:** Widownia centralna mieści $P$ miejsc siedzących, rozmieszczonych precyzyjnie w 12 rzędach (dokładnie $P/12$ miejsc w każdym rzędzie).
* **Balkony i Loże:** $B$ miejsc na balkonach oraz 10 lóż $L$, z których każda mieści po 4 widzów.
* **Foyer:** Przestrzeń wokół sali koncertowej (obejmująca korytarze, szatnie oraz bufety), stanowiąca naturalną śluzę akustyczną odizolowującą widownię od hałasów zewnętrznych.

---

## 2. Architektura procesowa (fork / exec)

Symulacja opiera się na architekturze zdecentralizowanej. Poszczególne komponenty systemu działają jako niezależne procesy powoływane przy użyciu `fork()` oraz `exec()`:

1. **`dyrektor` (Proces zarządcy):** Inicjalizuje struktury IPC, kontroluje przebieg koncertu, generuje sygnały akustyczne (gongi) oraz wysyła sygnały sterujące (`SIGUSR1`, `SIGUSR2`, `SIGINT`) do pozostałych modułów.
2. **`rezerwacja` (Moduł rezerwacji online):** Zarządza pulą wolnych miejsc przed koncertem. Implementuje timer czasowy $T_i$ dający klientowi określony czas na dokonanie opłaty.
3. **`kasa` (Stacjonarny punkt sprzedaży i zwrotów):** Prowadzi bezpośrednią sprzedaż biletów oraz przyjmowanie zwrotów (z potrąceniem 10% prowizji) najpóźniej na 24 godziny przed koncertem.
4. **`posrednik` (Spekulant / Rynek wtórny):** Odkupuje bilety od widzów tuż przed koncertem (z 50% prowizją) i odprzedaje je po dynamicznie zmiennych cenach zależnych od fazy gongów.
5. **`kontroler` (Pracownik kontroli biletowej):** Weryfikuje bilety widzów wchodzących ze strefy zewnętrznej do foyer.
6. **`szatnia` (Pracownik szatni):** Przyjmuje odzież wierzchnią od widzów, wydając w zamian unikalny numerowany żeton.
7. **`klient` (Proces widza):** Dynamicznie generowane procesy reprezentujące pojedynczych widzów przybywających na koncert.

---

## 3. Wykorzystane mechanizmy systemowe i IPC

* **Tworzenie i zarządzanie procesami:** Funkcje `fork()`, `exec()`, `exit()` oraz `waitpid()` do bezpiecznego zbierania kodów wyjścia procesów potomnych.
* **Pamięć dzielona (`shmget`, `shmat`, `shmdt`, `shmctl`):** Segment pamięci współdzielonej przechowuje tablicę stanu widowni (status każdego fotela: `WOLNY`, `ZAREZERWOWANY`, `ZAKUPIONY`) oraz aktualne wskaźniki finansowe.
* **Drobnoziarnista synchronizacja (`semget`, `semctl`, `semop`):** Zastosowanie tablicy semaforów, gdzie każdy fotel/loża posiada własny zasób semaforowy. Wyklucza to zjawisko zakleszczenia (deadlock) i umożliwia równoległy zakup biletów na różne miejsca przez wielu klientów jednocześnie.
* **Kolejki komunikatów (`msgget`, `msgsnd`, `msgrcv`, `msgctl`):** Przekazywanie żądań rezerwacji, transakcji finansowych oraz obsługi szatni pomiędzy procesami Klientów, Kasa, Pośrednikiem i Szatnią.
* **Asynchroniczna obsługa sygnałów (`sigaction`, `kill`):**
  * `SIGUSR1` (Sygnał 1 od Dyrektora): Zamknięcie kas i wstrzymanie oficjalnej sprzedaży biletów.
  * `SIGUSR2` (Sygnał 2 od Dyrektora): Zamknięcie szatni i blokada przyjmowania odzieży wierzchniej.
  * `SIGINT` / `SIGTERM` (Sygnał 3 od Dyrektora): Ewakuacja budynku — natychmiastowe opuszczenie obiektu przez wszystkich widzów oraz bezpieczne zwolnienie zasobów IPC.
* **Obsługa błędów:** Pełna kontrola wartości zwracanych przez funkcje systemowe z użyciem `perror()` oraz sprawdzaniem zmiennej `errno`.

---

## 4. Logika przebiegu symulacji i sekwencja gongów

### Rezerwacje, płatności i zwroty biletów
1. **Rezerwacja czasowa:** Wybór fotela rezerwuje go na czas $T_i$. Jeśli płatność nie wpłynie przed upływem timera, dedykowany wątek/proces czyszczący automatycznie zwalnia blokadę i przywraca status `WOLNY`.
2. **Anulowanie / Odsprzedaż:** Zwrot w Kasie do 24h przed koncertem skutkuje zwrotem 90% kwoty (10% prowizji). Ponizej 24h bilet można jedynie odprzedać Pośrednikowi za 50% wartości.

### Harmonogram gongów i dynamika cen Pośrednika
* **Pierwszy Gong (10–15 min przed rozpoczęciem):** Sygnał do przejścia z Foyer na salę. Ok. 90% widzów zajmuje miejsca. Pośrednik obniża ceny posiadanych biletów o 10%.
* **Drugi Gong (5 min przed rozpoczęciem):** Ostrzeżenie przed zamknięciem sali. Ok. 9,99% widzów bezzwłocznie zajmuje fotele; obsługa rozpoczyna zamykanie pierwszych drzwi. Pośrednik obniża ceny biletów o kolejne 40% (łącznie 50% zniżki).
* **Trzeci Gong (Start koncertu):** Ostateczny dźwięk obwieszczający początek wydarzenia. Drzwi sali zostają zaryglowane. Pozostałe 0,01% spóźnionych widzów opuszcza budynek. Pośrednik rozdaje nieprzedane bilety za darmo chętnym widzom lub rezygnuje ze sprzedaży.

---

## 5. Scenariusze testowe i weryfikacja poprawności

| ID | Nazwa testu | Scenariusz testowy | Oczekiwany rezultat |
| :--- | :--- | :--- | :--- |
| **TEST_01** | Synchronizacja drobnoziarnista foteli | 50 procesów `klient` próbuje w tej samej milisekundzie zarezerwować dokładnie ten sam fotel na Parterze. | Tylko jeden proces uzyskuje dostęp i kupuje bilet. Brak podwójnej rezerwacji, brak zakleszczenia (deadlock), stan w pamięci dzielonej pozostaje spójny. |
| **TEST_02** | Obsługa wygaśnięcia rezerwacji ($T_i$) | Klient rezerwuje miejsce, ale nie wysyła potwierdzenia wpłaty. Inny klient czeka na wolny fotel. | Po upływie czasu $T_i$ następuje automatyczne zwolnienie fotela. Miejsce staje się wolne i drugi klient może je kupić. |
| **TEST_03** | Prowizje rynkowe i sekwencja gongów | Symulacja zwrotów w Kasie (-10%) i u Pośrednika (-50%), a następnie weryfikacja spadku cen biletów po 1., 2. i 3. gongu. | Kasa i Pośrednik poprawnie przeliczają kwoty. Ceny u Pośrednika spadają o 10% po 1. gongu i o 40% po 2. gongu. Po 3. gongu spóźnieni gracze wycofują się. |
| **TEST_04** | Sygnały Dyrektora i sprzątanie IPC | Wysyłanie przez Dyrektora Sygnału 1 (stop kasy), Sygnału 2 (stop szatni) oraz Sygnału 3 (ewakuacja) w trakcie trwania koncertu. | Kasa i Szatnia przerywają pracę. Klienci bezpiecznie opuszczają budynek. Skrypt weryfikujący potwierdza usunięcie pamięci dzielonej, semaforów i kolejek (`ipcs`). |
