# Wychowanie chowańca w Eden 0.20.0

## Plan prób przed strojeniem

1. Na mapie FirstIsland sprawdzić bazową grę, zmierzyć pierwsze 20 sekund przy 60 Hz. Zatrzymać oryginalny profil QA v1 do testu migracji.
2. Prześledzić decyzję przez podejście, chwyt, gest i restart. Testy T01–T04, T11 i T13 obejmują również osobny model w C++. Dla prób losowych ustalamy 30 par z ziarnami 21001–21030, wspólne warunki bez smyczy. Próg T01 to wzrost średniej oceny powyżej 0,05 oraz różnica wyboru powyżej 25 punktów procentowych. W T13 odpowiedni wybór ma być częstszy od kontroli o co najmniej 25 punktów. W T02 badamy oba porządki lekcji. W T11 wymagamy odwrócenia znaku.
3. Dodać przekonania, cel pokazu, relacje i planowanie. T05 wymaga naprawy błędnej lokalizacji, T06 samodzielnego doboru innej metody, T07 dwóch zastosowań, T08 zachowania bilansu, T09 wykonania nowego planu i kontroli bez wyszukiwania, T10 porównania z wyłączonym przypomnieniem.
4. T12 porównać prognozę i kolejną lekcję w dwóch procesach. T14 wykonać godzinę symulacji z zasobami i bez nich. T15 sprawdzić obrazy wraz z czasami kontaktu. Wszystkie próby wykonujemy w profilach QA lub bez pliku gracza.

## Audyt wejścia

Jeden moduł C++ ProjectEden, UE 5.9, mapa /Game/Generated/FirstIsland. Kamera prowadzi HandFrame, TickCalf i oddzielny TickVillage. Nie znaleziono równoległego kontrolera w Blueprintach ani w samouczku. Ruch autonomiczny korzysta z FCalfMind, chwyt z TickExperiment i AdvanceExperiment, ocena z BeginContact i TouchCalf, a smycz z CalfLeash i CalfOrder. Demonstracja wchodzi przez FCalfLessons::Observe. InitCalf otwiera profil, SaveCalf zleca kontrolowany zapis FCalfMemory. W 0.19.0 równoległe okna ocen, odczyt bieżącego położenia ukrytych przedmiotów i odwołania do pierwszej osady utrudniały jednoznaczną ocenę nauki.

## Od pokazu do samodzielnej pomocy

Po pokazie tworzenia zapasów ucząca się krowa miała 50% opanowania cudu. Gdy zabrakło zboża, po 10,27 s dostarczyła do magazynu 186 jednostek istniejącego pokarmu. Liczba jej własnych czarów wyniosła zero. Taki wynik wymaga rozdzielenia korzyści dla osady od sposobu jej osiągnięcia. [Nauka i próby kontrolne](CreatureLearning.md)

W świecie działają jedzenie i leczenie. Rozdzielenie znajomości czaru od odbiorcy sprawdzono na leczeniu siebie i mieszkańca w nowym miejscu. Gaszenie i podlewanie wymagają dalszej pracy nad światem.

## Co konkretnie zapamiętuje

W teście Win64 przy 60 Hz decyzja 1 dotyczyła podniesienia kamienia. Decyzja 2 o rzucie zapadła w 6,65 s. Fizyka potwierdziła wykonanie w 8,38 s. W 9,68 s zbliżenie przypięło ocenę do decyzji 2. Po skarceniu przewidywana aprobata spadła z 0 do −0,455. Kolejne dwie decyzje dotyczyły zboża. Pochwała dostawy zwiększyła jej ocenę z 0 do 0,364.

W drugim procesie metoda wyboru użycia kamienia wskazała rzut dla modelu kontrolnego oraz odłożenie dla wczytanego modelu. To porównanie metody wyboru w wyrównanych warunkach. Prognozę dla większego kamienia i następną lekcję sprawdzono na kopii wiedzy. [Wyniki 30 par oraz przykład Evansa](CreatureOpinion.md) · [Odzyskiwanie i migracja](CreatureMemory.md)

## Kiedy zawodzi gotowy plan

Bez znanego stosu, oferty gracza i bezpośredniego sposobu najedzenia się krowa z opanowanym cudem przeszukała stany 02, 01, 05 i 14. Plan obejmował utworzenie stosu, podejście i kęs. W scenariuszu testowym symulacja potwierdziła 181 zjedzonych jednostek. Jedno wyszukiwanie trwało 9,3 µs. Przy limicie jednego rozwinięcia oraz po wyłączeniu planera nie nastąpił posiłek. [Kod wyszukiwania](../Source/ProjectEden/CalfPlanner.cpp)

## Godzina swobodnej symulacji

W każdym wariancie wykonano 36 000 kroków po 0,1 s z aktualizacją wioski, bez renderowania każdej klatki. W pierwszej próbie uzupełniano trzy miejsca z pokarmem. W obu wariantach osiem razy przerywano działanie kontaktem. Wyniki opisują dwa konkretne przebiegi.

| Pomiar | Trzy źródła | Brak źródeł |
|---|---:|---:|
| Decyzje | 682 | 475 |
| Przebyty dystans | 7 707 m | 9 024 m |
| Posiłki | 16 | 0 |
| Czas krytycznego głodu | 0 s | 2 627,2 s |
| Bezczynność | 17,6 s | 37,6 s |
| Zakleszczenia | 0 | 0 |
| Powroty do przerwanego celu | 2/8 | 7/8 |
| Szczyt śledzonej pamięci umysłu | 40 904 B | 37 368 B |

Długa próba ujawniła dwie pułapki. Kamienie po odłożeniu zamykały wszystkie wyjścia z pola. Zdarzało się też, że ruchoma przeszkoda zajmowała pole pod stopami. Zmiana marginesu i krok na wolne sąsiednie pole usunęły oba zacięcia w powtórzonych przebiegach. Przy braku żywności krowa nadal szukała jedzenia, a jej głód pozostał krytyczny.

## Koszt i diagnostyka

Pomiar z iteracji integracyjnej Win64 Development na FirstIsland, Core i5-14500, RTX 4070 SUPER, 32 GB RAM, 1600 × 900, stałe 60 Hz, 1200 próbek, jeden chowaniec, 55 osób i 1749 pozycji sceny. Czasy CPU w mikrosekundach. TickCalf zawiera ruch i aktualizację wyglądu. Cała klatka obejmuje też pozostałe systemy.

| Zakres | p50 | p95 | p99 |
|---|---:|---:|---:|
| AI 0.19 | 1,60 | 2,80 | 29,20 |
| AI 0.20 w trakcie integracji | 3,20 | 131,50 | 344,60 |
| TickCalf 0.19 | 957,80 | 1 416,50 | 2 037,00 |
| TickCalf 0.20 w trakcie integracji | 948,20 | 1 480,10 | 2 142,30 |

Wersja Development udostępnia F4 do podglądu motywów i decyzji, F5 do zatrzymania zegarów wioski i chowańca, F6 do kroku 0,1 s, F7 do zmiany tempa i F8 do eksportu ostatnich 96 wpisów do `Saved/MindTrace.txt`. W osobnym profilu `-EdenMindSlot=Trial` klawisze F9 i F10 zmieniają głód i zmęczenie. Do porównań służą `-EdenSeed=21001`, `-EdenNoRecall`, `-EdenNoGOAP`, `-EdenFreezeMind` i `-EdenTrace`. [Procedura uruchomienia](Build.md#aktualizacja-do-0200)
