# Historia zmian

## 0.20.0 · 2027-01-01 · Wychowanie chowańca

- Krowa zapamiętuje miejsca i mieszkańców, ocenia skutki obserwowanych pokazów i dobiera własną metodę pomocy.
- Zbliżenie wskazuje zamiar lub wykonaną czynność. Jedna ocena aktualizuje wiedzę o kontekście decyzji.
- Profil v2 importuje wiedzę v1. Dodano laboratorium profili, panel F4 i próby porównawcze w osobnych procesach.
- Poprawiono wychodzenie spomiędzy odłożonych kamieni i z pola zajętego przez ruchomą przeszkodę.

## 0.19.0 · 2027-01-01 · Doświadczenia i pamięć krowy

- Krowa podbiega do dostępnych kamieni, zabawek i zapasów. Ogląda znalezisko, odkłada, rzuca na wolny teren, przynosi do domu lub zanosi zapasy do spichlerza. Kamera śledząca pokazuje ruch dłoni.
- Pokazy na smyczy nauki, rezultaty prób i oceny gracza wpływają na następne wybory. Podpis pod krową wskazuje, czy oceniasz podniesienie, czy późniejsze użycie przedmiotu. [Jak uczyć](Docs/CreatureObjects.md).
- [Pamięć krowy](Docs/CreatureMemory.md) zapisuje się automatycznie. Osobne profile dla szybkich i klasycznych lekcji zachowują również postęp w nauce cudów. Zapis obejmuje wiedzę i więź. Wyspa wciąż rozpoczyna nową sesję.

## 0.18.0 · 2027-01-01 · Samodzielna krowa i szybsze lekcje

- Krowa po odpięciu wybiera trasę po okolicy, obserwuje ludzi, podbiega do dłoni ze zbożem, szuka jedzenia i odpoczywa. Ocena wpływa na powtarzanie wizyt i wypraw.
- Kopyta pracują przy skręcie, głowa wyprzedza zakręt, a przy posiłku krowa pochyla się ku ziarnu. Shift + 9 pozwala śledzić ją w ruchu.
- Domyślnie wystarczają dwa pokazy jedzenia i dwa leczenia na smyczy nauki. Parametr `-EdenClassicLearning` przywraca poprzednie progi. [Opis](Docs/CreatureLearning.md) i [testy](Docs/Build.md#aktualizacja-do-0180).

## 0.17.0 · 2027-01-01 · Nauka cudów przez chowańca

- Krowa obserwuje udane rzuty i uczy się osobno jedzenia i leczenia. Na smyczy nauki zapamiętuje zastosowanie pokazu. Żarówka informuje o postępie, a zbliżenie pokazuje też własny zapas mocy krowy.
- Chowaniec podejmuje samodzielne próby, uzupełnia jedzenie i leczy. Gracz może pochwalić lub skarcić go za ostatni rzut.
- Dodano audyt danych nauki, próbę w UE oraz [mapę projektu](Docs/Index.md). Kontrola wersji, odnośników i nazw flag testowych działa bez uruchamiania edytora.

## 0.16.1 · 2027-01-01 · Gesty i odwoływanie cudów

- S działa od obu końców i w lustrze. Serce może mieć płytkie wcięcie i niedomknięty obrys. Łatwiej narysować mniejszą spiralę, E, zygzak i ukośną spiralę kwadratową.
- Usunięto pomijanie znaku przy zmiennej długości klatek. Rozpoznawanie uwzględnia dojazd kursorem, nierówne linie i przerwy w rysowaniu.
- Po odwołaniu cudu słychać potrząśnięcie, dłoń otwiera się, trzymany model kurczy się i wygasa poświata. Efekt nie blokuje następnej czynności.

## 0.16.0 · 2027-01-01 · Cuda przywoływane gestami

- Po okrągłej spirali w prawo litera S wybiera jedzenie, a serce leczenie. Gesty działają bez klikania. Wybór można odwołać potrząśnięciem dłoni lub klawiszem Esc.
- Wzory w prawym dolnym rogu pokazują kierunek rysowania. Rozpoznanie pozostawia czerwony ślad i odtwarza sygnał gestu. Po drugim znaku słychać polską nazwę cudu.
- Dodano próby z lokalnymi wzorcami i pokazem z samouczka oraz kontrolę całego przebiegu od ruchu myszy do zrzutu zboża i uzdrowienia.

## 0.15.1 · 2027-01-01 · Ładowanie cudu w dłoni

- Jeden półprzezroczysty czerwony okrąg kurczy się wokół środka dłoni. Częstotliwość i szybkość kurczenia rosną wraz z pokrytą częścią kosztu cudu. Położenie ołtarza nie wpływa na efekt.
- Testy mierzą tempo przy 10%, 50% i 90% mocy oraz sprawdzają widoczność okręgu na obrazie z gry. Nagranie `-EdenChargeFilm` porównuje kolejne poziomy mocy.

## 0.15.0 · 2027-01-01 · Cuda w dłoni i zapasy pierwszej wyspy

- Naładowany róg przechyla się po wciśnięciu PPM. Po puszczeniu zachowuje resztę zboża. Jednego czaru można użyć w kilku miejscach. Serce leczy po kliknięciu.
- Importer Data.zip odczytuje modele trzymanych cudów, efekty, kopce zboża i pięć stosów drewna w spichlerzu. [Porównanie źródeł](Docs/MiracleData.md#ile-zboża-daje-róg) wyjaśnia roboczą wydajność 704 jednostek.
- Wioski używają jednostek ze skryptu pierwszej wyspy. Ujednolicono stany magazynów, zbiory, posiłki, transport, potrzeby osad oraz progi wieku i pojemność domów.
- Parametry potrzeb i wzrostu krowy korzystają z odczytów info.dat. Widok agory rozróżnia wiarę gracza i strony neutralnej. Zasięg rejestrowania świadków wynosi 60 m dla czaru i 55 m dla posiłku chowańca.
- Test gry obejmuje przerwanie i wznowienie zrzutu, bilans zboża, koszt po odwołaniu cudu, głodnego wiernego, pełny spichlerz i czas działania przy trzech częstotliwościach klatek.

## 0.14.0 · 2027-01-01 · Pierścienie mocy i polskie głosy

- Czerwone obręcze z przezroczystym środkiem zbiegają się na palcu również przy nieruchomej dłoni, po przesunięciu kamery i poza zasięgiem wyboru symbolu.
- Wybór serca lub jabłka uruchamia polską zapowiedź z lokalnego archiwum. Zmiana czaru wygasza poprzedni głos. Przepływ mocy i uzyskanie gotowości mają własne dźwięki.
- Testy obejmują obraz podczas ładowania, liczbę zapowiedzi i nagranie przebiegu wraz z dźwiękiem z miksera.

## 0.13.0 · 2027-01-01 · Symbole cudów i światło modlitwy

- Na murze oraz przy agorze pojawiły się teksturowane serce i jabłko w złotych dłoniach z archiwum użytkownika. Przy kliknięciu symbolu gra sprawdza powierzchnię agory, jeśli obszar kolizji zasłania dłoń.
- Wąski promień nad wieżą, czerwony blask nad misą, iskry, pierścień ładowania i poświaty korzystają z lokalnych tekstur. Importer odczytuje 20 parametrów animacji z pięciu skryptów efektów.
- Dodano testy danych i renderowania oraz zgodność z poprzednim plikiem EDCT0002.

## 0.12.0 · 2027-01-01 · Świątynia pierwszej wyspy

- Dodano import z lokalnego `Data.zip`. Czytnik obsługuje zewnętrzne modele ZZZ i L3D, tekstury dołączone do siatki, punkty mocowania i podłoże. Ołtarz i dwa proporce pochodzą z archiwum G3D w tym samym pliku ZIP.
- Widok **T** obejmuje wieżę, bramę, zagrodę oraz plac modlitw. Do bryły dopasowano wykrywanie dłoni, trasę wiernych, wybór cudów i dostawę zboża. Wcześniejszy model pozostaje wariantem awaryjnym.
- Dodano testy danych i kontrolę wczytania kompletu w grze przez `-EdenMiraclesTest -EdenRequireCitadel`.

## 0.11.0 · 2027-01-01 · Chram, totem i żywienie wiernych

- Rozdzielono wieżę i plac modłów. Dodano kamienne mury, misę, czerwone światło i proporce wskazujące głód i zmęczenie. Serce i róg obfitości na murach oraz przy agorze obsługują wybór cudu prawym przyciskiem.
- Podnoszenie totemu ustala udział populacji. Stuknięcie wymienia grupę na dostępnych zastępców. Zmęczonych mogą zastępować wypoczęci dorośli.
- Zboże tworzy kopce na terenie. Dostawy można łączyć i podnosić. Wierni podchodzą do zapasu na placu, aby jeść. Każdy posiłek pomniejsza kopiec.
- Rozszerzono próby dłoni, widoku agory, posiłku, zastępstw i obu cudów. [Sterowanie](Docs/Miracles.md) i [źródła](Docs/Worship.md).

## 0.10.0 · 2027-01-01 · Modlitwy i cuda na pierwszej wyspie

- Dodano świątynię w punkcie planu cytadeli. Mieszkańcy omijają bryłę, idą do kręgu, modlą się i robią przerwy na jedzenie i wypoczynek.
- Dodano przydział przez agorę, świątynię, dłoń i panel. Panel pokazuje modlących się, liczbę przydzielonych, moc i koszt wybranego cudu.
- Dodano obszarowe leczenie oraz przywołanie zboża na ziemię lub do spichlerza. Nieudana próba nie zużywa mocy. Oba cuda są dostępne od początku tej wersji.
- Dodano cztery efekty dźwiękowe z archiwum użytkownika i automatyczne próby działania z dźwiękiem oraz bez niego. [Zakres i różnice](Docs/Miracles.md).

## 0.9.0 · 2027-01-01 · Wiara i agora

- Zapisano [mapę mechanik i testów](Docs/BWSystems.md), [źródła liczb dla wiary](Docs/Belief.md) oraz różnice między rekonstrukcją i materiałami win1.41.
- Dodano lokalny audyt map, tabel balansu, stanów mieszkańców i miejsc wywołań LHVM. Testy sprawdzają zachowanie dokładności odczytu.
- Po dwóch sekundach wskazywania agory pojawia się początkowa wiara z mapy. Dane gracza i strony neutralnej są rozdzielone. F3 pokazuje osoby w zasięgu wybranych działań dłoni. Przyrost wiary i zmiana właściciela oczekują na potwierdzenie reguł.

## 0.8.6 · 2026-12-31 · Dźwięki z archiwum

- Wspólne źródło nagrań dla menu, świata, wioski, chowańca i smyczy. W trybie archiwum gra pomija syntezę i nie odczytuje dźwięków z zewnętrznej instalacji.
- Dodano lokalne efekty tarcia i naprężenia smyczy przygotowane z próbek użytkownika.

## 0.8.5 · 2026-12-31 · Rozpoznawanie gestów

- Dym pokazuje cały znak dopiero po przyjęciu gestu.
- Zbieranie ruchu dłoni działa także nad obiektami. Krótka pauza na początku znaku nie kasuje pierwszego odcinka.

## 0.8.4 · 2026-12-31 · Przywoływanie smyczy

- E, serce i zygzak przywołują odpowiednią smycz pustą dłonią. Pozostawiono spiralę i skrót L.
- Czerwony dym zachowuje kształt rozpoznanego gestu. Opcjonalne lokalne nagrania polskiej lektorki nazywają rodzaj smyczy.
- Jedno kliknięcie PPM wywołuje bieg. Przyjęcie celu potwierdzają dźwięk i złoty krąg na ziemi. Dwuklik na obiekcie nadal steruje uwięzią.

## 0.8.3 · 2026-12-31 · Dźwięki chowańca

- W lokalnym wydaniu gra odtwarza efekty dostarczone przez użytkownika. Osobne zdarzenia obsługują przeżuwanie, odmowę, nagrodę i skarcenie. Ruch pyska uwzględnia długość aktywnego nagrania.
- Test miksera sprawdza także podanie i odmowę zboża. Nagrania pozostają poza repozytorium. [Zakres lokalnej podmiany](Docs/Audio.md#lokalny-zestaw-083).

## 0.8.2 · 2026-12-31 · Głaskanie i wygląd krowy

- Krótki ruch tam i z powrotem po brzuchu lub głowie wystarcza do pochwały. Można zatrzymać dłoń przy zmianie kierunku. Wskaźnik pokazuje postęp i potwierdzenie. Zgubione zdarzenie puszczenia PPM nie blokuje dotyku po zwolnieniu przycisku.
- Przebudowano głowę, powieki, uszy, rogi, łaty, tułów, kończyny i kopyta krowy. Skorygowano wysokość i odległość kamery oraz miejsce podania zboża.
- Dodano [opcjonalne lokalne efekty WAV](Docs/Audio.md#własne-nagrania-krowy-i-smyczy-od-082). W przypadku braku pliku lub błędu dekodowania działają dotychczasowe efekty.

## 0.8.1 · 2026-12-31 · Kontakt z chowańcem

- Znak smyczy rozpoznaje ruch dłoni bez klikania. Klawisz L pobiera lub zwalnia smycz. Dłoń rozdziela prowadzenie, karmienie i obsługę zapasów.
- PPM na krowie włącza zbliżenie z podglądem potrzeb i oceną. Dotyk sprawdza widoczną powierzchnię ciała. Pierwsza reakcja po wejściu na czas może ocenić posiłek tylko raz.
- Drzewa i zabudowa mają punkty mocowania. Kliknięcie i przeciągnięcie liny zmieniają zasięg poruszania się. Krowa ma osobną mapę przejść.
- Zwiększono rozmiar modelu, zmieniono sylwetkę, pracę kopyt, spojrzenie, reakcje na dotyk i tempo ruchu. Dodano warianty głosu, dźwięki gestów i liny oraz oddech w zbliżeniu.
- Rozszerzono próby ruchu, kamer, interakcji i dźwięku. [Opis sterowania i testów](Docs/Creatures.md).

## 0.8.0 · 2026-12-30 · Pierwszy chowaniec

- Dodano [analizę mechanik chowańców](Docs/Creatures.md) oraz lokalny indeks metadanych modeli, banków dźwiękowych i identyfikatorów pomocy.
- Przy pierwszym spichlerzu pojawia się krowa z animowanym modelem i sześcioma odgłosami. Klawisz 9 przenosi do niej kamerę.
- Dodano trzy obroże i smycze, znaki dłoni, prowadzenie, bieg, przywiązywanie do drzewa, głaskanie, karcenie i karmienie zbożem.

## 0.7.1 · 2026-12-30 · Snopki pszenicy i cięcie drewna

- Zbiór dłonią trwa 2,4 s. Pole daje 27 jednostek, a dłoń nabiera zapasy porcjami po 12 do limitu 72.
- Większy ładunek w dłoni. Widać związane źdźbła z kłosami, stopniowe ścinanie rzędów i wysypywanie ziarna.
- Drzewo dostarczone do spichlerza obraca się nad stosem. Dwóm cięciom towarzyszą odgłosy i wióry. Magazyn dolicza drewno po opadnięciu desek.

## 0.7.0 · 2026-12-30 · Zbiory i zapasy

- Dłoń zbiera plony i przenosi ziarno oraz deski między spichlerzami i lądem.
- Dodano porcjowanie zapasów przy przytrzymaniu PPM, ruch ziaren i desek oraz efekty przy pobraniu i dostawie.
- Spichlerz przyjmuje również rzucone drzewa. Przy pełnym magazynie nadwyżka zapasów zostaje w dłoni, a całe drzewo pozostaje w świecie.

## 0.6.2 · 2026-12-30 · Sylwetki mieszkańców

- Zmieniono proporcje postaci, rysy twarzy, włosy, mankiety, kołnierze i buty.
- Poprawiono rytm chodu, przenoszenie ciężaru i ruch głowy.

## 0.6.1 · 2026-12-29 · Przydzielanie profesji

- Podgląd zawodu przy trzymaniu mieszkańca, oznaczenie celu i potwierdzenie nad postacią.
- Przydział zawodu przy odłożeniu na stanowisku pracy lub przy drugim dorosłym. Specjalizacja rodzinna ma zwiększony priorytet i krótszą przerwę między próbami szukania partnera.
- Cztery lokalne polskie potwierdzenia głosowe, dostępne po przygotowaniu cache przez Tools/audio_events.py. Bez zmiany oryginalnych banków.


## 0.6.0 · 2026-12-29 · Dźwięk pierwszej wyspy

- Dodano lokalny indeks SAD oraz odczyt wybranych efektów z sześciu banków Complete Collection. W pakiecie znajduje się manifest, nagrania pozostają w instalacji źródłowej.
- Powiązano dźwięk z ruchem kamery, strefą brzegu, pracą i krokami mieszkańców, chwytem, oderwaniem korzeni, przyjęciem drewna, zderzeniami i przyciskiem menu. Zasady rozgrywki pozostają bez zmian.
- Dodano rejestrację miksu UE w trybie testowym oraz kontrolę synchronizacji, pauzy, obciążenia i bilansu symulacji. [Opis działania i pomiary](Docs/Audio.md).
- Przy aktualizacji źródeł z 0.5.0 uruchom `python Tools/eden_audio.py`, potem `python Tools/audio_events.py`, Build i Package.

## 0.5.0 · 2026-12-28 · Żywa wioska

- Dodano niezależne osady, trwałe w sesji rekordy mieszkańców, potrzeby, rodziny i przyrost ludności. Postacie poruszają się po terenie i wykonują pracę według ocen użyteczności.
- Dłoń pozwala podnosić mieszkańców, przydzielać preferencje i dostarczać drzewa do spichlerza. Klawisz 8 pokazuje spichlerz, F3 włącza diagnostykę.
- Przy aktualizacji z 0.4.0 uruchom `python Tools/village.py`, Build i Package.

## 0.4.0 · 2026-12-27 · Menu i pauza

- Dodano menu główne, ustawienia i pomoc sterowania. Esc zatrzymuje lub wznawia grę. Wyjście na pulpit wymaga potwierdzenia.
- Ustawienia obrazu, szybkość kamery i widoczność znacznika drzewa są przechowywane lokalnie w sekcji Eden.Menu pliku GameUserSettings.ini.

## 0.3.3 · 2026-12-27 · Wybór drzewa

- Dłoń uwzględnia głębokość trafionych trójkątów, przezroczystość korony i ruch gałęzi na wietrze. Złoty pierścień na ziemi pokazuje wybrane drzewo. Test Depth sprawdza wskazanie i chwyt obu drzew w tym samym kadrze.
- Importer drzew zapisuje również Content/Local/TreeAlpha.bin. Po aktualizacji źródeł ponów import drzew i pakowanie.

## 0.3.2 · 2026-12-27 · Szybki chwyt drzewa

- Chwyt trwa 0,14 s, pełne przejęcie drzewa 0,34 s. Pień zachowuje pion. Usunięto drżenie, odbicie, dodatkowy ruch nadgarstka i powiększenie dłoni. Zostały korzenie, ślad i krótki rozprysk ziemi.

## 0.3.1 · 2026-12-27 · Wyrywanie drzew

- Pierwszy chwyt napina pień i odsłania teksturowane korzenie, a w ziemi zostaje ślad. Przy wyrwaniu opadają liście i grudki. Podczas przenoszenia drzewo kołysze się zgodnie z ruchem dłoni.
- Klawisz 7 ustawia kamerę, by można było obejrzeć animację z bliska. Test Pickup sprawdza przerwanie chwytu, pojedyncze oderwanie, ponowne podniesienie i reset.

## 0.3.0 · 2026-12-27 · Drzewa, płoty i kamienie

- Dłoń obsługuje 1395 drzew, 102 segmenty płotu oraz 57 z 62 głazów i skał wapiennych. Początkowe rozmieszczenie pozostaje bez zmian. Backspace usuwa tymczasowe ciała drzew i przywraca scenę.

## 0.2.6 · 2026-12-22 · Widoczność dłoni

- Dłoń pozostaje widoczna przed koronami drzew i inną geometrią zasłaniającą wskaźnik. Zwykłe oświetlenie i cień dłoni nadal pochodzą z głównej siatki.

## 0.2.5 · 2026-12-22 · Dłoń i kamienie

- Mniejsza dłoń z uwzględnieniem odległości i nachylenia widoku. Skala przy oddaleniu odpowiada w przybliżeniu proporcjom z dwóch dostarczonych zrzutów.
- Przenoszenie bez opóźnienia i wyczuwalny opór tylko podczas zamachu po ponownym naciśnięciu PPM.
- Krótki PPM rozłupuje ruchomy głaz. Przytrzymanie lub przesunięcie podnosi go. Po mocnym rzucie kamień może pęknąć przy uderzeniu. Backspace przywraca oryginalne obiekty.
- Test Rock kontroluje rozpad, przenoszenie, zamach, podniesienie fragmentu, limit podziału i reset.

## 0.2.4 · 2026-12-22 · The Living Hand

- Import 18 ścieżek z lokalnego HBN. Szkielet dłoni korzysta z 22 kości, interpolacji lokalnych obrotów i kierunkowych ruchów palców.
- Nadgarstek reaguje na prędkość ruchu, nachylenie gruntu i poziom wody. Na płaskim piasku palec zbliża się do podłoża podczas przeciągania.
- Zmiana ułożenia przy najeździe, chwycie i puszczeniu. Margines wyjścia stabilizuje wskazanie przy brzegu obiektu. Po rzucie dłoń wraca do kursora niezależnie od lotu przedmiotu.
- Zadanie Living dla pakietu Win64 oraz opcjonalny zapis klatek przy użyciu -EdenFilm. Po aktualizacji z poprzedniej wersji odśwież Hand.json poleceniem `python Tools/hand.py` i przebuduj pakiet.

## 0.2.3 · 2026-12-21 · Kontakt dłoni z terenem

- Dłoń nad ziemią znajduje się przy trafieniu promienia. Nadgarstek reaguje na obie osie ruchu, zanika na końcu siatki i rzuca cień z bliska.
- Wskazanie startowe pochodzi z pierwszego pokazu przeciągania. Sterowanie myszą inicjalizuje się po przejęciu postaci przez kontroler.
- Zmieniono pole widzenia, kierunek obrotu przy krawędzi i reakcję przeciągania. Pochylenie przy krawędzi obraca widok wokół oka. Zoom zachowuje środek widoku.
- Tour odtwarza ruchy myszy z trzech lokalnych plików HND i mierzy błąd względem zapisu.

## 0.2.2 · 2026-12-21 · Kamera i skala dłoni

- Przeciąganie terenu zachowuje punkt uchwytu, a kółko myszy przybliża wybrane miejsce. Prędkość obrotu uwzględnia rozdzielczość.
- Zmieniono ułożenie palców i nadgarstka oraz płynną zmianę wielkości dłoni od zbliżenia do panoramy.
- Tour mierzy błąd kierunku po przeciąganiu i przybliżaniu oraz rozmiar rzutu siatki dłoni na ekran.

## 0.2.1 · 2026-12-21 · Dłoń gracza

- Dodano widoczny od startu model neutralnej dłoni z teksturą i pozami z danych gracza.
- Powiązano położenie palca z myszą, chwyt i rzut z PPM, przeciąganie terenu z LPM oraz obrót z wciśniętym kółkiem.
- Dodano kontrolę importu i test zachowania chwytu po puszczeniu PPM.

## 0.2.0 · 2026-12-20 · Fizyka dłoni

- Włączono symulację Chaos dla chwytanych głazów i zabawek, grawitację, kolizje i obrót podczas lotu.
- Dodano sterowanie wysokością, rzut gestem, rzut spacją, podgląd toru i przywracanie przedmiotów po kontakcie z wodą.
- Rozszerzono Tour o próbę upuszczenia, lotu, kontaktu z podłożem, gestu i resetu.

## 0.1.2 · 2026-12-20 · Pierwsza lokacja

- Przywrócono widok nauki przesuwania kamery na podstawie skryptu Drag. Sprawdzono go względem granic strefy początkowej i skorygowano orientację osi dla świata, sterowania i obiektów.
- Przywrócono źródłowe modele i tekstury roślin oraz podłoże z kafli Land1. Widok otwarcia jest pierwszym kadrem testu Win64.

## 0.1.1 · 2026-12-20 · Land1

- Dodano niezależny audyt LND i rozmieszczenia oraz powrót do celu kamery samouczka. Usunięto losowe pozycje scenerii.
- Rozszerzono import o 159 obiektów i pełniejsze transformacje 241 instancji. Dodano kamienne cokoły dla sześciu wariantów domów.
- Zagęszczono teren, dodano opcjonalne wygładzanie, cztery warianty drzew i ruch koron. Zmieniono pianę, kierunek słońca i światło nieba.
- Kamera omija obwiednie. Prototyp dłoni przenosi głazy i zabawki oraz przywraca układ. Test pakietu sprawdza pięć ujęć i zmianę transformacji.

## 0.1.0 · 2026-12-20 · The First Island

- Utworzono prywatny projekt C++ UE 5.9 i narzędzia do lokalnej konwersji wyspy, katalogowania formatów, kompilacji, pakowania oraz testów.
- Odtworzono siatkę Land1, warstwy trawy, ziemi, piasku i skał, ocean z animowanym materiałem, oświetlenie i atmosferę.
- Umieszczono 195 obiektów ze skryptu, odtworzono UV z 22 tekstur i wykorzystano 1395 punktów roślinności. Dodano autorskie modele drzew, krzewów, traw, kwiatów i głazów.
- Dodano płynną kamerę z czterema widokami, ochroną przed zejściem pod grunt i trybem pomiarowym.
- Poprawiono podgląd w edytorze przy wyłączonym odświeżaniu, metadane UV w buildzie Windows i czytelność panoramy.
- Zakres testów i ograniczenia są w [PROJECT_STATE.md](PROJECT_STATE.md).
