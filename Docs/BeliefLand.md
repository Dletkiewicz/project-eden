# Wiara w skryptach wejściowych wysp

Od wersji 0.9.0 importer w [village.py](../Tools/village.py) zachowuje te deklaracje w osobnej tablicy `beliefTowns`. [Odczyt w grze](BeliefWitnesses.md) wykorzystuje pola `centreX` i `centreY` do znalezienia agory. Poniższy audyt opisuje stan sprzed tej zmiany.

Stan z 31 grudnia 2026. **Dla pierwszej wyspy potwierdzono sześć deklaracji wiary i dwa mnożniki wpływu.** To argumenty skryptu w lokalnym wydaniu Complete Collection. Ich odczyt nie rozstrzyga, jak silnik je przelicza, czy część z nich ignoruje ani co po uruchomieniu zmienia scenariusz. W szczególności nie wyznaczają progu przejęcia Azteków.

## Pierwsza wyspa

`Scripts/map.txt` w wierszu 1 wskazuje `Scripts/Land1.txt`. W tym pliku wiersze 2 i 4 wybierają numer 1 oraz `Data/Landscape/Land1.lnd`. Wiersze 7 i 8 ustawiają kolejno `SET_TOWN_INFLUENCE_MULTIPLIER` oraz `SET_PLAYER_INFLUENCE_MULTIPLIER` na `1.000000`. Są to ustawienia wpływu. Nie wprowadzaj ich jako mnożników przyrostu wiary bez potwierdzenia miejsca użycia.

W tabeli zachowano oryginalny zapis dziesiętny argumentu `SET_TOWN_BELIEF`. Wszystkie numery wierszy w dokumencie liczone są od 1. Na tej wyspie adresat wpisu odpowiada stronie zadeklarowanej przy tworzeniu miasta. Nie jest to reguła dla każdej wyspy.

| ID osady | Plemię | Strona wpisu | Wartość wejściowa | Wiersze utworzenia i wiary | Stan w obecnej symulacji Eden |
|---:|---|---|---:|---|---|
| 0 | NORSE | PLAYER_ONE | `9.238012` | 9, 10 | Indeks 0, 44 osoby |
| 1 | CELTIC | NEUTRAL | `0.500000` | 96, 98 | Wyłączona w wierszu 97 |
| 2 | NORSE | NEUTRAL | `0.500000` | 101, 103 | Wyłączona w wierszu 102 |
| 3 | JAPANESE | NEUTRAL | `0.500000` | 113, 115 | Wyłączona w wierszu 114 |
| 4 | AZTEC | NEUTRAL | `0.300000` | 117, 118 | Indeks 1, 11 osób |
| 5 | CELTIC | NEUTRAL | `0.500000` | 152, 154 | Wyłączona w wierszu 153 |

Wpis `0.300000` dotyczy strony neutralnej. Nie ma tu jawnego wpisu dla PLAYER_ONE w osadzie 4, limitu `SET_TOWN_BELIEF_CAP` ani wywołania `CREATE_WORSHIP_SITE`. Brak instrukcji sam w sobie nie określa wartości domyślnej. Liczebność oznacza osoby z bieżącego importu, nie liczbę wyznawców. Współczynnika `9.238012` nie należy na etapie importu obcinać do jedności, przedstawiać jako procentu ani mnożyć przez populację.

## Gdzie szukać danych w Eden

| Miejsce | Co sprawdzić |
|---|---|
| [Tools/fidelity.py](../Tools/fidelity.py) | `commands` zachowuje kolejność powtarzanych poleceń i tekst argumentów. `dict(commands(...))` utraci kolejne wpisy o tej samej nazwie z wyjątkiem ostatniego. |
| [Tools/village.py](../Tools/village.py) | `read` weryfikuje wejście i LND. `convert` w chwili audytu zachowywał plemię do rozpoznawania domów. Pomijał stronę, wpisy wiary oraz limity. Miasta aktywne to miasta ze spichlerzem po odjęciu oznaczonych `SET_TOWN_UNINHABITABLE`. Deklaracje wiary zbieraj przed filtrowaniem. |
| [VillageSimulation.cpp](../Source/ProjectEden/VillageSimulation.cpp) | `FVillageSimulation::Init` ustala `T.MapId`. Do znalezienia osady po ID mapy służy wzorzec z `TownIndex`. Indeks tablicy 1 w Land1 wskazuje osadę 4. Pole `Owners` zainicjalizowane według liczby `Docks` dotyczy miejsc przy spichlerzu. |
| [VillageSimulation.h](../Source/ProjectEden/VillageSimulation.h) | Rozdziel identyfikator osady, indeks tablicy i stronę gracza. Zapis danych początkowych musi dopuszczać wiele stron, w tym NEUTRAL, osobno dla wpisów wiary i limitów. |
| [Docs/Fidelity.md](Fidelity.md) | Dla pomiaru odległości od zdarzenia rozróżnij punkt deklaracji miasta, centrum i spichlerz. Na Land1 odpowiadają im wiersze 9, 57, 50 dla miasta 0 i 117, 124, 148 dla miasta 4. Obecne `T.Store` wskazuje spichlerz. |

## Przypadki kontrolne poza Land1

Wszystkie liczby w kolumnach „Wiara” i „Limity” to liczby wywołań, a nie liczby różnych miast. Sprawdzono nazwy skryptów i istnienie wskazanych LND. Dla pozostałych map badano wyłącznie deklaracje. Pełny test geometrii dotyczył Land1.

| Skrypt w Scripts | Nr | Plik w Data/Landscape | Osady | Wiara | Limity | Wpływ miasta | Wpływ gracza |
|---|---:|---|---:|---:|---:|---:|---:|
| Land1.txt | 1 | Land1.lnd | 6 | 6 | 0 | 1 | 1 |
| Land2.txt | 2 | Land2.lnd | 15 | 11 | 20 | 1 | 1 |
| Land3.txt | 3 | Land3.lnd | 6 | 6 | 4 | 0,5 | 1 |
| Land4.txt | 4 | Land4.lnd | 8 | 9 | 0 | 0,8 | 1 |
| Land5.txt | 5 | Land5.lnd | 8 | 8 | 0 | 0,6 | 1 |
| LandT.txt | 6 | LandT.lnd | 3 | 2 | 0 | 1 | 1 |
| Playgrounds/TwoGods.txt | 0 | MULTI_PLAYER/MPM_2P_1.lnd | 10 | 9 | 10 | 0,4 | 1 |
| Playgrounds/ThreeGods.txt | 0 | MULTI_PLAYER/MPM_3P_1.lnd | 13 | 13 | 26 | 0,4 | 0,7 |
| Playgrounds/FourGods.txt | 0 | MULTI_PLAYER/MPM_4P_1.lnd | 13 | 4 | 39 | 0,5 | 1 |

- **Limit dotyczy strony.** Land2, wiersze 54–56. Miasto 1 ma wpis `0.650000` dla PLAYER_TWO i dwa osobne limity `0.7500000` dla PLAYER_TWO oraz PLAYER_THREE. Wpis dla strony i limit tej strony są niezależnymi danymi.
- **Limit może przekraczać jeden.** Land3, wiersze 55–56 i 120–121. Dla PLAYER_TWO pary wiara i limit to `1.900000` i `2.000000` w mieście 1 oraz `0.728683` i `1.500000` w mieście 2.
- **Jedno miasto może mieć dwa wpisy.** Land4, wiersze 15–16. Miasto 0 ma `1.499984` dla PLAYER_ONE i `0.500000` dla NEUTRAL. Zapisanie jednej liczby na miasto nadpisze pierwszą wartość.
- **Liczba wpisów może wprowadzić w błąd.** Land5, wiersze 140 i 377–380. Miasto 3 nie ma jawnej wartości. Miasto 6 ma po `5.000000` dla PLAYER_TWO i NEUTRAL, następnie otrzymuje oznaczenie niezamieszkiwalności. Łączna liczba wywołań jest równa liczbie miast mimo braku wpisu dla 3.
- **Wartość ujemna występuje w danych.** LandT, wiersz 10, miasto 0, PLAYER_ONE, `-3.602941`. Potwierdza to konieczność zachowania znaku przy odczycie. Bez sprawdzenia wykonania polecenia nie wiadomo, jak interpretuje go silnik.

## Jak zweryfikować zmianę wiary

Polski `Scripts/InfoScript2.txt` ma kodowanie UTF-16. Wiersze 1514–1518 omawiają imponowanie i strach. Wiersze 4027–4047 łączą zadanie azteckie ze spichlerzem, demonstracją chowańca, niedoborem i cudem jedzenia. Wiersze 3039 i 3116 odnoszą poziom wiary do wskaźnika w centrum osady. Wiersze 6292–6293 nazywają dwie fazy reakcji mieszkańca. Teksty te pozwalają wybrać sytuacje do testu. Nie podają wartości zmiany, skali wskaźnika ani warunku przejęcia.

1. Porównaj stan po wykonaniu poleceń mapy, po uruchomieniu scenariusza i po pierwszym kroku symulacji. Dla każdej strony zapisz osobno właściciela, wpis wiary, limit i wskazanie interfejsu. Dla brakujących pól zaznacz brak pomiaru.
2. Na tym samym etapie zadania porównaj brak działania, dostawę jedzenia i użycie cudu jedzenia. Zanotuj zapotrzebowanie, rzeczywiście przyjętą ilość, pozycje i reakcje mieszkańców. Oddziel przywiązanie chowańca od jego późniejszej czynności.
3. Powtórz tę samą czynność przy różnych odległościach i po upływie różnych odstępów czasu. Zarejestruj moment zmiany właściciela. Nie przypisuj efektów scenariusza zwykłej dostawie bez porównania kontrolnego.

## Kontrola wersji

Odczytane lokalnie SHA-256 pozwalają rozpoznać wydanie danych przed porównaniem liczbowym.

| Plik | SHA-256 |
|---|---|
| Scripts/Land1.txt | `e665683ae4b0d361f5a7eff1fe489d75a291cbdcaf7fb1742f6041e65e5c7955` |
| Data/Landscape/Land1.lnd | `82df97c1e8eefd69b076407e2c503ab794a7c1521ddc508b7f6064571b237094` |
| Scripts/InfoScript2.txt | `83a595fe228d46506b6b00c5b53031ed8d641fb28794a6919e6ddf1f7a67ebf8` |

Podczas audytu `village.read` zwróciło dane zgodne z lokalnym `Village.json`. Funkcje `terrain` i `placements` dla Land1 potwierdziły 47 025 węzłów, zero rozbieżności przekątnych i wody oraz komplet pasujących pozycji. Te kontrole dotyczą mapy i spisu ludności. Zgodność symulacji wiary wymaga odrębnych pomiarów.
