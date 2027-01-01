# Żywa wioska · 0.15.0

Od wersji 0.9.0 można odczytać początkową wiarę po dwóch sekundach wskazywania agory. [Wiara i świadkowie](BeliefWitnesses.md) opisuje zakres pomiarów dostępnych pod F3.

## Jak obserwować osadę

Uruchom Play.cmd i wybierz **Graj**. Widok początkowy obejmuje spichlerz. **2** pokazuje centrum wioski, **8** wraca do magazynu, **6** przywraca wcześniejszy widok samouczka. Zbliż kamerę i wskaż postać, aby zobaczyć imię, wiek, preferencję, czynność i potrzebę. Wskaźniki nad spichlerzem to kłos, drzewo, dom i sylwetka z plusem. Im dłuższa i bardziej pomarańczowa kreska, tym większy niedobór. Symbole znikają po rozwiązaniu problemu. **F3** pokazuje bilans i diagnostykę. Wskaż osobę przy włączonym panelu, aby obejrzeć jej decyzję.

Kliknij **PPM** na mieszkańcu, przenieś go i ponownie kliknij **PPM** nad lądem. Przy drzewach preferuje wyrąb, na polu uprawę, przy tyczce nad wodą połów, przy spichlerzu transport. Odłożenie przy domu może zlecić powrót do własnego gospodarstwa. **F** podczas trzymania dorosłego odkłada go ze wskazaniem priorytetu rodziny. Dzieci nie przyjmują pracy. Zbyt odległe lub niedostępne miejsce pozostawia mieszkańca w dłoni. Można wtedy wrócić klawiszem **8** do wioski. Dla drzewa użyj **8** po wyrwaniu i upuść je bez zamachu nad spichlerzem. Gdy nie ma miejsca na całość, drzewo pozostaje w świecie. **Esc** wstrzymuje czas. **Backspace** przywraca całą sesję wyspy, w tym początkowe rodziny i zapasy.

## Dane i założenia

`Tools/village.py` sprawdza łańcuch `Scripts/map.txt` → `Scripts/Land1.txt` → `Data/Landscape/Land1.lnd` oraz sumy SHA-256 terenu i `Scripts/info.dat` z podstawowej kampanii. Konwersja nie wykonuje skryptu. `Content/Local/Village.json` ma schemat 1 i wymaga sekcji `villageRules`. Po przejściu na 0.15.0 trzeba odtworzyć go poleceniem `python Tools/village.py`. `Saved/VillageAudit.json` zawiera raport powiązań i pominięć. Dane wejściowe, wyniki konwersji, kadry i pakiety zostają na komputerze. Moduł nie wymaga kodu OpenBlack ani zapisu do katalogu gry.

| ID mapy | Osoby | Dorośli | Dzieci | Domy | Miejsca | Pola | Łowiska | Żywność / drewno |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 0 | 44 | 25 | 19 | 13 | 67 | 17 | 5 | 20 000 / 30 000 |
| 4 | 11 | 8 | 3 | 11 | 49 | 2 | 0 | 10 000 / 10 000 |

Osady 1, 2, 3 i 5 są wyłączone przez SET_TOWN_UNINHABITABLE. Pomijamy m.in. osiem łowisk osady 2. Żłobek i magazyn nie zwiększają liczby domów. Zapis CREATE_VILLAGER_POS łączymy z poprzedzającym domem, sprawdzając zgodność plemienia i wspólnej pierwszej pary współrzędnych. Ta para jest przyjętym punktem dojścia, druga pozycją startową, ostatnia liczba wiekiem. Identyczny start kilku osób nie usuwa członków rodziny. Pozycje postaci są rzutowane na dostępny grunt. Dla dwóch pustych domów wejścia oszacowano według obrotu. Płeć na starcie wynika z etykiety roli, pokrewieństwo początkowe jest przybliżeniem na podstawie gospodarstw. Liczbę miejsc obliczamy jako sumę miejsc dla dorosłych i dzieci, bez odrębnych limitów wewnątrz domu.

## Jak odczytać wartości

`village_rules()` w `Tools/village.py` podaje przesunięcia w pliku `Scripts/info.dat`. Układ rekordów w pamięci gry jest inny. Poniżej podano początek tabeli w bajtach, rozmiar rekordu i przesunięcie pola. Importer weryfikuje rewizję i nazwy wybranych rekordów. [Odczyt mapy](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/core/LevelLoader.cpp), [zapasy](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/core/Pot.cpp), [pola](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/core/Field.cpp), [wiek](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/core/Villager.cpp) i [apetyt](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/core/VillagerStates.cpp) w projekcie sp00nznet/bw to pomoc w interpretowaniu danych, a nie potwierdzenie każdego zachowania gry.

| Tabela | Początek i rozmiar w bajtach | Pola i wykorzystanie |
|---|---|---|
| Domy A–F | Norse 125844, Aztec 90644, krok 440 | +356 i +360 dają odpowiednio 3, 3, 5, 8, 10, 4 miejsca łącznie dla Norse oraz 3, 4, 5, 6, 7, 3 dla Azteków. |
| Mieszkańcy | 141244, krok 916, Norse 49–55, Aztec 14–20 | +296, +300 i +304 wyznaczają progi wieku 13, 60 i 100 lat. +572 to 100 tur snu. |
| Transport | te same rekordy mieszkańców | +596 i +600 dają maksymalnie 150 żywności lub 250 drewna na kurs. +868 i +872 to mnożniki prędkości z pełnym ładunkiem drewna 0,75 i żywności 0,85. |
| Potrzeby | te same rekordy mieszkańców | +684 określa spadek sytości 0,00009 na turę. +688 i +692 to progi sytości 0,5 i 0,25. +712 określa posiłek bazowy kobiet i mężczyzn, odpowiednio 90 i 95 dla Norse, 60 i 70 dla Azteków. |
| Drzewa | 221836, krok 302 | +92 to ilość drewna dla każdego z 23 typów przy skali 1. |
| Osada | 231582 | +204 ustala zapas pięciu racji na osobę. +208, +212 i +216 dają dwa progi drewna, 500 i 5000, skalowane po przekroczeniu 10 budynków. |
| Zapasy spichlerza | 285732, krok 308 | +268 daje 15 000 dla żywności i po 5000 dla pięciu stosów drewna. +276 łączy kolejne stosy drewna. |
| Pola | 301208, krok 324 | +272 i +276 wyznaczają zmianę tempa przy 80 i pełny wzrost przy 1200. +288 to plon 350. +296 i +300 dają suche tempo 0,5 oraz 1,5. |

### Pełny spichlerz

Końcowe parametry `CREATE_ABODE` dla `STORAGE_PIT` trafiają do bilansu bez przelicznika. Dawne dzielenie przez 1000 zaniżało widoczne stany i gubiło resztę. Jednostki mają tę samą wartość w spichlerzu, w dłoni, u pracownika, na ziemi i przy rzucaniu czaru. Żywność na starcie osady 0 przekracza nominalny stos o 5000, podobnie drewno. Wzorem przepełnienia ostatniego stosu w rekonstrukcji `Pot` zachowujemy całą nadwyżkę. Progi 15 000 i 25 000 oznaczają pełny obraz zapasów. Dalsze dostawy zwiększają stan licznika. Limit miliarda na każdy zasób jest zabezpieczeniem arytmetyki w Eden. Brak potwierdzenia twardego limitu magazynu w oryginale. W EDCT0004 używamy siatek 230–234 na pięciu pierwszych mocowaniach modelu 228 i siatki 225 na szóstym. Model 222 ma identyczne pierwsze sześć macierzy. Gdy ubywa zapasów, wysokość zboża maleje liniowo, a wysokość stosów drewna zależy od pierwiastka z udziału zapasu. Ten sposób zmiany wysokości jest roboczy. Zastępczy model zawartości spichlerza mieści do 196 worków i 36 pni. Układ rzędów uwzględnia krzywiznę murów.

### Potrzeby osady

Zgodnie z [TownStats](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/core/TownStats.cpp) i [TownDesire](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/core/TownDesire.cpp) punkt odniesienia dla żywności to pięciokrotność sumy bazowych racji żyjących mieszkańców, aktualizowana także przy narodzinach i śmierci. W Eden na starcie daje to 20 350 w osadzie 0 i 3650 w osadzie 4. Wartość 12 025 z przykładu w [opisie rekonstrukcji](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/docs/town-economy.md) dotyczy innego przypisania mieszkańców. Eden zachowuje wszystkie rodziny na podstawie kolejności domów w skrypcie. Rekonstrukcja wyszukuje dom w komórce mapy i pozostawia część osób poza osadą.

W obu osadach uwzględniamy istniejące budynki, w tym agorę. Pomijamy pola oraz zaplanowane budowy. Przy 17 budynkach progi drewna rosną do 850 i 8500, a przy 15 budynkach do 750 i 7500. Wskaźniki nad spichlerzem i ocena pracy uwzględniają rzeczywisty stan oraz niesione ładunki. Dodatkowo zmniejszają potrzebę o udział zapasów i dostaw w drodze. Eden korzysta z dokładnych rezerwacji i pomija modyfikatory budowy, plemienia i liczby uczniów drwala. Preferencja zawodowa pozostaje osobnym składnikiem decyzji.

### Ludność i posiłki

Wiek z mapy pozostaje w JSON. W osadzie 0 jest 29 osób poniżej 18 lat, w tym 10 w wieku 13–17 lat. Zgodnie z interpretacją `SetAge` i `GrowUp` po przekroczeniu progu 13 lat symulacja ustawia wiek na co najmniej 18 lat i przełącza osobę do grupy dorosłych. W wyniku tego podziału osada ma 19 dzieci. Próg 18% totemu liczymy ze wszystkich 44 osób, co daje osiem miejsc. Do pracy i modlitwy kwalifikują się osoby zależnie od wieku, stanu i przydziału.

Spichlerz rezerwuje pełną rację przed wymarszem mieszkańca. Przy jedzeniu odejmuje część równą `racja × (1 − sytość³)` po zaokrągleniu w dół, co najmniej jedną jednostkę przy dodatnim głodzie. Zwalnia niewykorzystaną część. Sytość to `1 − głód`. Głód 0,5 skłania do posiłku, a 0,75 sygnalizuje pilną potrzebę. Eden pomija współczynnik zamożności osady, który w rekonstrukcji może zmniejszyć rację nawet o 30%. Modlący się mogą jeść z kopca przy placu, z osobnym rozliczeniem faktycznie zjedzonego ziarna.

### Plony

Pole ma na początku pełny zapas 350. Pracownicy zabierają kolejno po 150, 150 i 50. Podniesienie reszty ręką kończy zbiory bez duplikowania poprzednich kursów. W wariancie bez deszczu i bez wpływu gracza tempo mnożymy przez dwa. Najpierw potrzeba 80 przyrostów po 1, potem 374 przyrostów po 3, co przy aktualizacji co 10 tur daje 4540 tur, czyli 454 s w Eden. Symulacja upraszcza ponowny zasiew i prezentację wzrostu. Po wyczerpaniu pola uruchamia odrost automatycznie.

## Czas i podział odpowiedzialności

- `VillageSimulation` utrzymuje tablice mieszkańców, domów, osad i stanowisk. ID mieszkańca jest stałym indeksem, także po śmierci. Osada ma dodatkowo ID mapy. Stan logiczny nie zawiera aktorów poszczególnych mieszkańców. Współrzędne UE są w centymetrach. Do przyszłego zapisu trzeba zachować wersję schematu, stan generatora, zegar, rekordy i powiązania, a indeksy przestrzenne i komponenty odbudować. W tej wersji nie ma zapisu na dysk.
- `VillageRuntime` wykonuje kroki po 100 ms. Potrzeby są rozłożone według ID co 300 ms, demografia i aktualizacja przeszkód co sekundę. Kamera interpoluje pozycje w czasie prezentacji. Pauza UE i blokada aktualizacji podczas menu zatrzymują zegar. Oddalenie kamery wpływa tylko na koszt prezentacji.
- `VillagerDecision` porównuje dostępne działania. Wysoki głód, zmęczenie, wolne stanowisko, cechy, popyt, długość drogi, specjalizacja i konkurencja wpływają na wynik. Zmiana zadania kosztuje 0,04 punktu. Rezerwacja obowiązuje do końca czynności albo przerwania. Przed zebraniem zasobu pracę może przerwać krytyczna potrzeba. Z ładunkiem dostawa ma pierwszeństwo. Tragarz preferuje zadania przynoszące zasoby. Nie przekazuje się paczek między postaciami.
- `VillagerMovement` obsługuje drogę i stan czynności. `VillageEconomy` rezerwuje pojemność przed wymarszem i fizyczne miejsce przy magazynie na czas jedzenia lub rozładunku. Rezerwacja źródła przechodzi w ładunek, a zapas rośnie dopiero po odłożeniu. Przerwanie niesienia pozostawia ładunek i rezerwację miejsca w magazynie. Drzewo ma jeden identyfikator wspólny dla pracy i dłoni. Odrost drzewa po wyczerpaniu zapasu trwa 360 s, odnowienie łowiska 48 s. Łowisko dostarcza jednorazowo 150 jednostek. Czasy te oraz wydajność połowu są założeniami Eden. Drewno nie ma jeszcze wydatków budowlanych.
- `VillageFamily` przypisuje dzieciom opiekunów i sprawdza wspólnych przodków do dziadków. Dwie dorosłe osoby muszą dojść do tego samego domu, spotkać się i zarezerwować miejsce. Po upływie czasu przychodzi dziecko z ID rodziców, domem i mieszanką cech obojga. Rok trwa 1500 tur, czyli 150 s w Eden. Starość zaczyna się w wieku 60 lat. Eden upraszcza śmierć do stałej górnej granicy 100 lat. Czas oczekiwania 95 s i odstęp 280 s to nadal założenia projektu. Śmierć jest odroczona do zakończenia transportu, trzymania lub oczekiwania na dziecko. Głód wpływa na zdrowie i decyzje. Nie wprowadzono śmierci głodowej.
- `VillageInteraction` porównuje odległość uproszczonej sylwetki z wynikiem testu dłoni dla terenu, drzew i ruchomych obiektów. Ustawienie preferencji nie omija ograniczeń rodziny ani zapasów. `VillageHUD` korzysta z istniejącego Canvas.

## Nawigacja i obraz

Wybrano A* na siatce o kroku 80 cm z wysokością FIslandGrid. Korzysta z przekątnych terenu używanych do renderowania. Instancje roślin i część obiektów nie mają stałych kolizji. Recast wymagałby dodatkowej reprezentacji tych przeszkód i generowania kafli przy zmianach sceny. Nie wykonywano porównania czasów dwóch wdrożeń. Siatka obejmuje okolice magazynów z marginesem 340 m. Odrzuca wodę i nachylenie powyżej 70%, uwzględnia obrysy budowli, skał, płotów i pni. Skracanie trasy bada przecinane komórki. Ruch korzysta z lokalnej siatki sąsiadów i uniku w bok. Po utracie przejścia podejmowane są trzy próby zmiany trasy, a nieudane stanowisko lub wejście jest pomijane przez 24 s. Przybliżone obrysy i unikanie nie zapewniają pełnej separacji postaci w tłoku.

Autorskie modele i animacje powstają w `VillagerVisual` z przekrojów siatki i obliczanej pozy stawów. Długość kroku wynika z przebytej drogi. Bliski model ma palce i kciuk, warstwy ubioru, twarz, włosy i dodatki. Trzy wspólne grupy siatek aktualizują się co klatkę, do 30 Hz i do 15 Hz. Progi odległości to 14,5 m, 52 m i 300 m. `VillageLandscape` aktualizuje zagony w 11 fazach, słupki łowisk i zawartość obu silosów. Materiał M_Grove wykorzystuje kolor wierzchołków. Nie dodano zewnętrznych modeli ani zależności.

## Kontrola

`VillageValidation` odtwarza bilanse z osób, stanowisk i magazynów. Sprawdza także zgodność drzew z instancjami, poprawność celu i drogi, obłożenie domów oraz wzajemność rezerwacji i relacji. `VillageChecks` obejmuje przypadki graniczne ekonomii i demografii. Procedura uruchomienia jest w [Docs/Build.md](Build.md), wyniki w [PROJECT_STATE.md](../PROJECT_STATE.md).

## Zbiory dłonią

PPM na dojrzałym polu zbiera pozostałe ziarno w 2,4 s, do 350 jednostek. Kolejne rzędy znikają, a w dłoni rośnie snopek z kłosami. Przy oddawaniu plonu widać strumień ziaren. Gdy pole miało przydzielonego pracownika, zbiór zwalnia jego rezerwację. Klawisz 8 pokazuje spichlerz. PPM nad budynkiem oddaje zapasy do odpowiedniej części. Można je też odłożyć na lądzie i zabrać ponownie w tej samej sesji.

Pusta dłoń nad zbożem pobiera ziarno, nad stosem drewna podnosi deski. Kliknięcie pobiera do 1500 jednostek, a przytrzymanie nad tą samą częścią budynku powtarza pobranie do 9000 jednostek. Porcję dobrano według pojemności pojedynczych pojemników żywności i drewna w `info.dat`. Limit sześciu porcji pozostaje założeniem Eden. Zwolnienie przycisku kończy bieżącą porcję. Czas nabierania ziarna wynosi 0,68 s, wysypywania 1,05 s, podnoszenia desek 0,58 s i odkładania 0,76 s. Są to wartości dobrane dla projektu. Zapasy są zdejmowane na początku pobrania i dodawane przy końcu dostawy. Magazyn zachowuje porcje posiłków i miejsce na dostawy mieszkańców. Nadmiar pozostaje w ręce.

Rzut drzewa liczy się po wejściu środka jego bryły w obszar spichlerza poniżej 9 m nad podstawą. Nadal działa spokojne odłożenie PPM. Przyjęcie drzewa rezerwuje pozostały zapas jego drewna. Pełny zapas to wartość gatunku pomnożona przez początkową skalę i zaokrąglona w dół. Zakładamy zdrowe drzewo i brak dodatkowych modyfikatorów. Każdy wcześniejszy kurs drwala pomniejsza dostępny zapas. Pień obraca się nad stosem, a po dwóch cięciach deski opadają na stos. Po 1,56 s zapas powiększa się o zarezerwowaną ilość. Próba automatyczna EdenSupplyTest sprawdza promień kursora, plon, dwie porcje ziarna, pobranie i odłożenie drewna, odzyskanie stosu i rzut. Używaj stałego kroku 30, 60 lub 120 FPS. Przy 60 FPS powstają kadry Supply*.png.
