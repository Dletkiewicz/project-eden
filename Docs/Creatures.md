# Chowańce · kontakt z krową

Od 0.19.0 krowa sama [wybiera przedmioty](CreatureObjects.md), [podnosi je i ogląda](CreatureGrasp.md). [Pamięć krowy](CreatureMemory.md) zachowuje wiedzę i więź z graczem między uruchomieniami gry.

Od 0.18.0 **Shift + 9** włącza [obserwację samodzielnych zachowań](CreatureMind.md). **9** wciąż ustawia zbliżenie. Krowa po odpięciu może oddalić się od punktu startu.

Od wersji 0.17.0 krowa [uczy się dwóch cudów przez obserwację](CreatureLearning.md). [Audyt danych krowy](CreatureLearningData.md) podaje progi, ograniczenia i pochodzenie liczb.

Krowę znajdziesz obok spichlerza w pierwszej wiosce. **9** ustawia podgląd krowy, **8** wraca do wioski. Dla szybkiej próby kliknij krowę prawym przyciskiem, puść go i zaczekaj na zatrzymanie kamery. Powoli przesuń dłoń po brzuchu tam i z powrotem.

## Głód i zmęczenie krowy

Krowa rozpoczyna grę najedzona. Po kilku minutach bez posiłków rośnie jej gotowość do jedzenia. Pełna porcja dłoni ma 1500 jednostek. Zwierzę przyjmuje najwyżej jedną porcję na karmienie. Może zjeść więcej, niż wystarczyłoby do odzyskania pełnej energii. W interfejsie głód odpowiada brakującej energii. Odróżniamy tę wielkość od wyuczonej preferencji zboża.

`python Tools/creature_research.py` odczytuje z głównego `Scripts/info.dat` rekord `CREATURE_INFO` nr 1 (`Cow creature`, bajt 49776) i pola źródeł potrzeb tego gatunku. Wymaga zgodności SHA-256 z [wydaniem podstawowym](BeliefInfo.md). Odczyty wraz z położeniami można sprawdzić w sekcji `cowBody` w lokalnym `Saved/CreatureResearch.json`. [Test czytnika](../Tools/test_creature_research.py) porównuje bity parametrów. [Kod chowańca](../Source/ProjectEden/EdenCalf.h) ma bazowe stałe dla tej wersji, bez dostępu do plików instalacji w trakcie gry.

| Parametr | Bajt w pliku | Wartość |
|---|---|---:|
| Początkowa wielkość fizjologiczna i energia | 50268, 50276 | 0,22 i 1 |
| Sekundy na jednostkę wieku, okres wzrostu w minutach | 50288, 50292 | 3600 i 200 |
| Próg niskiej energii, bazowy przyrost wyczerpania w ruchu | 50300, 50304 | 0,2 i 0,00004 |
| Bazowy ubytek energii na turę | 50320 | 0,0001162 |
| Parametr regeneracji wyczerpania w trakcie odpoczynku | 50336 | 0,0025 |
| Współczynniki chodu i biegu, tylko w audycie | 50356, 50360 | 0,6 i 0,8 |
| Współczynnik trawienia | 50648 | 1200 |
| Progi bodźców głodu z energii i senności z wyczerpania | 443992, 444536 | oba 0,4 |

W tabeli [GameStar 7/2001, s. 162](https://download.gamestar.de/public/31800/31870/07_2001_tipps_blackandwhite.pdf#page=2) krowa ma oceny chodu 6 i biegu 8. Odczyty dla tego gatunku w [części 0266](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/vendor/bw1-decomp/src/asm/unprocessed/runblack.reassemble.0266.004cb410-004d0a20.asm#L5155-L5171) trafiają do [funkcji ograniczającej i skalującej współczynnik](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/vendor/bw1-decomp/src/asm/unprocessed/runblack.reassemble.0186.0047ef30-00480530.asm#L1097-L1117). Brak potwierdzenia, że 8 w poradniku oznacza 8 m/s. Prędkość 7,2 m/s w Eden pozostaje przybliżeniem.

Nazwy i przeznaczenie pól porównano z [opisem ciała chowańca](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/docs/creature-chooser.md) oraz śladami win1.41 w tej samej rewizji. W pamięci do pozycji pola dochodzi 16 bajtów nagłówka. Inicjalizację wielkości i energii oraz ubytek w turze pokazuje [część 0311](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/vendor/bw1-decomp/src/asm/unprocessed/runblack.reassemble.0311.004ed180-004f4b10.asm#L2956-L3286), przeliczanie jedzenia [część 0321](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/vendor/bw1-decomp/src/asm/unprocessed/runblack.reassemble.0321.004f75b0-00501950.asm#L9448-L9502), a pobranie ilości z pojemnika [część 0788](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/vendor/bw1-decomp/src/asm/unprocessed/runblack.reassemble.0788.0066cce0-00671690.asm#L4433-L4441).

W kroku 0,1 s wielkość zwierzęcia ogranicza koszt energii. W ruchu zmęczenie zależy od wieku, a przy energii poniżej 0,2 przyrasta o 30% szybciej. Jedzenie podnosi energię o liczbę jednostek podzieloną przez iloczyn 1200 i wielkości ograniczonej do 0,8. Przy wielkości początkowej do odzyskania połowy energii wystarczą około 132 jednostki. Test `EDEN_CALF_BODY` sprawdza pierwszą sekundę ruchu, taki mały posiłek i nasycenie po pełnej porcji.

**Granice odwzorowania.** W `Scripts/Quests/Challenge.chl` lekcja jedzenia ustawia energię na 0 przy instrukcjach 6847 i 7131, a następnie na 1 przy 7251. Są to ustawienia konkretnej sceny. Obecny tryb ze smyczą przyjmuje etap rozwoju co najmniej 3, z własną decyzją o odpoczynku po zatrzymaniu zmęczonej krowy. Parametr wielkości wpływa na zużycie energii i sytość. Geometria modelu nadal ma stałą skalę 1,22. Szczegóły decyzji o przyjęciu pokarmu, kosztów poszczególnych akcji, wyuczonych potrzeb, snu i magazynowania nadwyżek energii pozostają niepełne.

## Sterowanie

| Cel | Czynność |
|---|---|
| Weź smycz | Bez klikania narysuj pustą dłonią **E** jednym ruchem, od prawej górnej końcówki do prawej dolnej lub odwrotnie. Zatrzymaj na chwilę dłoń. Nadal działa kwadratowa spirala od zewnątrz do środka. |
| Zmień rodzaj | Narysuj zaokrąglone lub kanciaste E dla nauki, serce dla współczucia lub pionowy zygzak dla agresji. Działają z pustą dłonią, w trakcie prowadzenia i po przywiązaniu. Punkt mocowania i długość zostają zachowane. |
| Wyślij biegiem | Ze smyczą w ręce kliknij raz PPM na ziemi. Krótki dźwięk i złoty krąg wskazują przyjęcie polecenia. Krąg oznacza dostępny punkt po sprawdzeniu trasy. |
| Przywiąż lub odbierz koniec | Kliknij dwa razy PPM widoczną część budynku albo drzewo. Powtórz na tym samym obiekcie, aby przejąć koniec. Spichlerz służy wtedy jako punkt mocowania. Po puszczeniu smyczy znów możesz pobrać zapasy. |
| Ustaw zasięg | Kliknij PPM w wybranym miejscu liny, żeby ją skrócić. Przeciągnij z PPM, aby wydać lub wybrać linę. |
| Obsłuż smycz skrótem | **L** przejmuje uwiązany koniec, puszcza trzymaną smycz lub przywołuje ostatnio używany rodzaj. Szybkie potrząśnięcie na boki również zwalnia trzymaną smycz. |
| Wejdź w kontakt | PPM na krowie z pustą dłonią lub smyczą. Zbliżenie pozostaje po puszczeniu przycisku. PPM lub Esc przywraca poprzedni widok. Pierwsze Esc zamyka tylko zbliżenie. |
| Oceń | Po ustabilizowaniu kamery przesuń dłoń po głowie lub brzuchu i wróć. Obserwuj pasek po prawej. „Nagroda!” oznacza rozpoznanie ruchu. Szybki, zdecydowany ruch w bok po ciele karci raz. Ruch poza obrysem, pojedynczy skok kursora i natychmiastowy powrót dłoni po zamachu są pomijane. |
| Pokaż użycie przedmiotu | Na smyczy nauki odłóż albo rzuć widoczny dla krowy kamień lub zabawkę. Możesz też pokazać odłożenie zapasów albo dostawę do spichlerza. Gdy krowa zauważy pokaz, pojawi się komunikat. Puść smycz, żeby mogła sama spróbować. |
| Nakarm | Przytrzymaj PPM ze zbożem nad krową przez co najmniej 0,24 s. Przyjmuje do 1500 jednostek, a reszta zostaje w ręce. Przy odmowie zachowujesz całą porcję. |

Wejdź w zbliżenie w ciągu **3 s po posiłku**. Wtedy możesz spokojnie poczekać na dojazd kamery. Dopiero pierwsza rozpoznana pochwała lub nagana zmieni preferencję zboża. Wyjście zamyka okazję. Powrót do zbliżenia nie odtwarza poprzedniego posiłku.

Aby ocenić **podniesienie**, wejdź w zbliżenie w ciągu 5 s od chwytu, zanim krowa skończy kolejną czynność. Kontakt przerywa przenoszenie i krowa wypuszcza przedmiot. Jeśli chcesz pochwalić **dostawę**, zaczekaj na jej zakończenie. Po dostawie, rzucie, przyniesieniu lub odłożeniu masz do 10 s na wejście w zbliżenie. Sprawdź nazwę czynności przy pasku. Po pierwszej ocenie przedmiotu pojawi się „Zapamiętano”.

Pasek oceny pokazuje ostatnią reakcję w zbliżeniu. Pole „Oceny” zlicza pochwały i skarcenia za działania z przedmiotami. Więź, preferencje i doświadczenia zapisują się w [profilu](CreatureMemory.md). Zmęczenie rośnie z wysiłkiem i spada przy odpoczynku. Skarcenie nie powoduje obrażeń. W tej wersji nie ma jeszcze źródła obrażeń, więc prawidłowy odczyt to 0%.

## Gesty i ruch

Gra zbiera ruch pustej dłoni także nad obiektami. Jeśli znak jest niepełny, można zatrzymać się na mniej niż 0,55 s i kontynuować. Dopiero po rozpoznaniu gestu pojawia się czerwony dym. Rozpoznany kształt utrzymuje się jeszcze przez około sekundę i unosi się, zanim zniknie. Na końcu wystarcza 80 ms postoju. Sygnałowi towarzyszy [lokalna zapowiedź](Audio.md#zapowiedzi-smyczy-w-084). Skrót L działa bez zapowiedzi. Kształt efektów, kolory oraz czasy dobrano dla Eden na podstawie opisu użytkownika.

Polecenia nie mają już wolnego tempa. Przy neutralnym nastroju na prostej krowa rusza w pierwszym kroku symulacji i osiąga 7,2 m/s po 0,10 s. Przy celu zwalnia, a przy starcie tyłem obraca się przed biegiem. Dwuklik jest nadal potrzebny do mocowania i odbierania uwięzi.

## Poprawki w 0.8.2

W poprzedniej wersji test sprawdzał długi, poziomy ruch po idealnej krzywej. Przy 1080p próg sumaryczny wynosił ok. 143 piksele. Zatrzymanie na ponad 0,15 s przerywało próbę. Rozszerzony test w edytorze odtworzył dwa pomijane gesty, krótki pionowy ruch na brzuchu i zaokrąglony ruch po głowie z przerwą przy zmianie kierunku.

Teraz kierunek wynika z przemieszczenia do najdalszego punktu. Wystarcza 2,6% wysokości okna w jedną stronę i 2,1% z powrotem, przez co najmniej 0,20 s i pięć próbek. Przy zawracaniu można się zatrzymać na 0,38 s. Potwierdzenie trwa 1,6 s. W trakcie głaskania można uzyskać kolejne nagrody, ale tylko pierwsza ocenia zarezerwowany posiłek. Ruch w jedną stronę sprawdzono oddzielnie. Klawisz 9 nadal otwiera podgląd, do głaskania potrzebne jest zbliżenie PPM.

Nowa głowa ma wydłużony pysk, wyraźną żuchwę, ruchome powieki i szerzej wygięte rogi. Zmieniono przekroje klatki piersiowej i kończyn, podział kopyt, ułożenie uszu i rozmieszczenie łat. Model jest autorską siatką proceduralną Eden. W zbliżeniu na krawędziach łat widać miejscami interpolację kolorów wierzchołków.

## Ruch i zasięg

Skala modelu wynosi 1,22. Powiększono barki i kark, zmieniono oparcie kopyt, pracę tułowia, pysk, łaty, rogi i obroże. Model i animację wykonano w kodzie projektu. W wydaniu 0.8.3 głos i kroki pochodzą z [lokalnego zestawu efektów](Audio.md#lokalny-zestaw-083). W porównaniu tego samego ujęcia wioski skraj ucha bywa przy prawej krawędzi. W podglądzie **9** widać całą sylwetkę. Kamera kontaktu sprawdza widoczność pyska, oczu, uszu, obroży i tułowia z kilku odległości i kierunków. Przy zmianie ustawienia krowa obraca się w miejscu.

[Próba ruchu](../Source/ProjectEden/CalfMotion.cpp) w wersji 0.8.1 porównywała dawny wzór z ówczesnym sterownikiem na prostej 20 m przy neutralnym nastroju, ze startu spoczynkowego. Czas wynika ze stałego kroku symulacji. Nie obejmuje wyszukiwania trasy, przeszkód ani renderowania. Dla 60 kroków na sekundę uzyskano następujące wyniki.

| Polecenie i kierunek startowy | 0.8.0 | 0.8.1 | Krócej o |
|---|---:|---:|---:|
| Chód na wprost | 8,100 s | 5,467 s | 32,5% |
| Chód po obrocie o 180° | 8,617 s | 5,783 s | 32,9% |
| Bieg na wprost | 3,850 s | 2,850 s | 26,0% |
| Bieg po obrocie o 180° | 4,367 s | 3,150 s | 27,9% |

W 0.8.1 prędkości bazowe wynosiły 370 i 720 cm/s. Wszystkie 12 zestawień przy 30, 60 i 120 Hz przekroczyło próg 25%. W oddzielnej próbie na wyspie podwójny PPM uruchomił bieg na odcinku 9,30 m.

### Zabudowa pierwszej wyspy

[Wybór kotwic](../Source/ProjectEden/CalfAnchor.cpp) obejmuje także obiekty spoza aktywnej osady i części bez zwykłej kolizji. Punkt trafienia znajduje się na widocznej powierzchni. Mocowanie i osiągalne miejsce dojścia wyznaczane są po dostępnej stronie. Osobna mapa przejść uwzględnia rozmiar krowy. Rysowanie i wskazywanie korzystają ze wspólnej krzywej. Zerwanie połączenia z usuniętym obiektem czyści stan regulacji.

| Grupa | Warianty objęte próbą |
|---|---|
| Nordycka | 1, 2, 2_A, 3, 4, 5, żłobek, brama, cmentarz, spichlerz, centrum wioski |
| Aztecka | 1, 2, 3, 4, żłobek, cmentarz, posąg, spichlerz, centrum wioski |
| Celtycka i japońska | CELT_1, CELT_5, JAPN_1 |
| Pozostałe | Wejście do kopalni oraz części totemu bramy APE, BLANK, PLINTHE i TIGER |

Test odnalazł dojścia do 54 części z 28 typów modeli. Obejmują 41 budynków, 9 posągów i 4 części totemu. Z zewnątrz trafiono bezpośrednio 53 części. Totem APE wewnątrz domu nordyckiego obsługiwany jest przez widoczną ścianę domu. Osiem części miało powiązanie z obiektem nadrzędnym.

Przy 60 FPS kliknięcie skróciło 9,60 m liny do 4,64 m, a przeciągnięcie wydłużyło ją do 11,42 m. W osobnej próbie z ustalonymi długościami odległość od mocowania zmalała z 6,47 do 2,27 m. Po wydłużeniu wzrosła do 9,37 m. Sprawdzono także zmianę rodzaju, przejęcie końca, utratę drzewa i brak ubytku zapasów po dwukliku w spichlerz.

## Jak odtworzyć próbę

Uruchom [CalfCheck](../Source/ProjectEden/CalfCheck.cpp) z flagami `-EdenCalfTest -EdenCalfMinute -UseFixedTimeStep -FPS=60 -ResX=1920 -ResY=1080 -ForceRes`. Powtórz przy 30 i 120 FPS. Opcje nagrania z miksera opisano w [Audio.md](Audio.md). Przy 60 FPS w lokalnym katalogu zrzutów powstają kadry Calf0–49. Przydatne ujęcia to 0 i 1 dla skali, 7 dla profilu, 16 i 23 dla reakcji oraz 33, 39 i 46 dla kamery przy zabudowie, drzewie i na zboczu.

Próba podaje do wspólnej funkcji `HandFrame` współrzędne i stan przycisków, w tym klatki bez naciskania PPM. Cztery niedokładne znaki o różnej wielkości i czasie trwania zostały rozpoznane po jednym razie. Dodatkowa minuta obejmuje sześć pobrań i zwrotów drewna, wskazywanie oraz obrót kamery. W trakcie obu posiłków sprawdzono opóźnioną reakcję, jednorazową zmianę preferencji i powrót widoku. W próbie odmowy wszystkie 750 jednostek ma pozostać w ręce.

Na podstawie kadrów 28–31 ręcznie wybrano dodatkowe miejsca na drzewie, domu, spichlerzu i żłobku. Dla rozdzielczości 1920 × 1080 powtórzenie używa parametrów `-EdenCalfX0=758 -EdenCalfY0=540 -EdenCalfX1=1175 -EdenCalfY1=567 -EdenCalfX2=1340 -EdenCalfY2=623 -EdenCalfX3=465 -EdenCalfY3=363`. Wszystkie cztery pary trafiają we właściwe obiekty. Ruch myszy i kliknięcia odtwarza program. Oględziny kadrów oraz odsłuch wybranych fragmentów miksu wykonano osobno. Pozostaje ocena wygody sterowania fizyczną myszą, zwłaszcza dla innych rozdzielczości i czułości.

## Materiały badawcze i pierwotny plan

Poniższe sekcje dokumentują analizę pierwszej części Black & White z 2001 r. z poprawkami 1.10 i wcześniejszy plan prac w Eden. Tabela brakujących pomiarów dotyczy pierwowzoru. Samodzielna nauka z obserwacji, wzrost i trwały zapis pozostają poza zakresem 0.8.1.

## Podstawa ustaleń

| Oznaczenie | Źródło i co można z niego ustalić |
|---|---|
| A | Richard Evans, [The Future of AI in Games: A Personal View](https://media.gdcvault.com/GD_Mag_Archives/GDM_August_2001.pdf#page=24), *Game Developer*, sierpień 2001, drukowane s. 46–48. Autor AI wyjaśnia planowanie, percepcję, uczenie i relację z graczem. Część „Future Directions” opisuje również niezrealizowane pomysły. |
| B | [Postmortem Lionhead Studios](https://www.gamedeveloper.com/design/postmortem-lionhead-studios-i-black-white-i-), 13 czerwca 2001. Cele projektu, samodzielność i rola ćwiczenia. |
| PL | Lokalna polska pomoc i samouczki, `Scripts/InfoScript2.txt`. W tabelach pomijam wspólny prefiks `HELP_TEXT_`. Klucz wskazuje komunikat. Część tekstów jest techniczna lub niewykorzystana. To dowód na opisaną intencję interakcji, nie na jej częstotliwość w działającej grze. |
| P | Lokalny `readme-patch-v110.txt` i [lista zmian 1.10](https://bwgame.net/downloads/v1-1-patch.129/), zwłaszcza poprawki 1, 5, 19–21, 28. Ważne przy różnicach między wersjami. |
| G | [Poradnik wychowania](https://www.supercheats.com/pc/walkthroughs/blackandwhite-walkthrough01.txt) oraz [poradnik rozgrywki](https://cdn.nivoli.com/the-spoiler/STRATEGY/Lionhead.studios/black..white.1.html). Obserwacje graczy o wyborze, smyczach i momencie oceny. Traktuj szacunki liczbowe i porady o skuteczności jako hipotezy. |
| E | Odczyt lokalnych metadanych i przegląd kodu Eden. Sekcje o implementacji i testach poniżej to propozycje dla tego projektu. |

## Co właściwie zapamiętuje chowaniec

Według Evansa [A, s. 46–48] chowaniec korzysta z tego, co mógł zaobserwować. Wiadomości o pojedynczym obiekcie przechowuje jako jego cechy. Do przewidywania przydatności obiektów na podstawie doświadczenia służą drzewa decyzji oparte na ID3. Na nasilenie potrzeb wpływa kilka bodźców łączonych przez perceptrony. Mając cel, agent dobiera sposób działania ze znanych planów, a potem wykonuje kolejne czynności. Ma też uproszczony obraz gracza, potrafi szukać jego uwagi, chcieć się bawić lub pomagać.

Przykład z ziarnem łączy opis architektury z polską pomocą. To cztery różne pytania, na które gra potrafi udzielić różnych odpowiedzi.

| Pytanie | Przykład | Jak znaleźć ślad w PL |
|---|---|---|
| Co widział? | W tym miejscu był stos. Od ostatniego spojrzenia ktoś mógł go zabrać. | `CREATURE_FAILURE_EXPLANATION_09`, A |
| Dlaczego chce jeść? | Znaczenie mają energia, widok jedzących mieszkańców lub smutek. | `CREATURE_CURRENT_SOURCE_15…17` i odpowiadające im `CREATURE_LESSON_INCREASE_SOURCE_*` oraz `DECREASE_SOURCE_*` |
| Co wybierze do jedzenia? | Może lubić konkretny rodzaj pokarmu. Zmiana tej preferencji i częstsze odczuwanie głodu są odrębnymi lekcjami. | `CREATURE_CURRENT_DESIRE_05`, `CREATURE_LESSON_INCREASE_OPINION_05` i `CREATURE_LESSON_INCREASE_DESIRE_05` |
| Czy umie je zdobyć? | Może rozpoznać pokarm, a dopiero później nauczyć się korzystania z pola lub spichlerza. | `CREATURE_LESSON_LEARN_NORMAL_ACTION_02` i `_04` |

**Cztery drogi uczenia się** [A, s. 47] to reakcja opiekuna, wydane polecenie, obserwacja gracza lub innych postaci i ocena skutku własnego działania. W analizie kolejnej decyzji sprawdzaj je oddzielnie. Spadek głodu po posiłku może chwilowo osłabić chęć jedzenia mimo silniejszej preferencji zboża. Porównuj zachowanie przy wyrównanych potrzebach.

## Interakcje w pierwszej części

W kolumnie źródłowej skrót **R** oznacza początek klucza `NEW_DEVELOPMENT_STAGE_`. Przyciski opisano według ich roli. PPM w Eden odpowiada przyciskowi działania.

| Sytuacja | Zachowanie opisane w materiałach | Źródło |
|---|---|---|
| Wybór | Wśród pierwszych opcji są krowa, tygrys i małpa. Opis różnic sugeruje siłę krowy, gwałtowność tygrysa i łatwość uczenia się małpy. Brak zweryfikowanych mnożników. | PL `NEWEST_GET_CREATURE_12…16`, G |
| Pierwszy kontakt | Młody chowaniec może bać się nowego otoczenia. Zatrzymanie dłoni nad nim pozwala poznać jego myśli. Przytrzymanie przycisku działania wprowadza zbliżenie, a łagodny ruch uspokaja. | PL R `INITIAL_01…10`, `CREATURE_TUTORIAL_03` |
| Karmienie | Gracz oferuje pokarm przed chowańcem, przytrzymując przycisk działania. W grę wchodzą m.in. plon z pola i ziarno ze spichlerza. Chowaniec może mieć zastrzeżenia do pokarmu. | PL R `LEARN_TO_EAT_01…13` |
| Przed zjedzeniem | Głaskanie brzucha, gdy chowaniec trzyma pokarm, zachęca do zjedzenia nawet bez głodu. Samo podanie przedmiotu i połknięcie to różne momenty. | PL `DYK_111`, `CREATURE_TUTORIAL_09` |
| Po zachowaniu | Delikatny ruch lub szybkie skarcenie wpływa na dalsze zachowanie. Poradniki zalecają sprawdzić, co właśnie ocenia gra. Szczegóły okna czasowego wymagają pomiaru. | A, PL R `P_N_R_05…09`, `ANGRY_05…11`, G |
| Prowadzenie | Z aktywną smyczą wskaż teren, by poprowadzić chowańca, lub przedmiot, by go podniósł. Polecenie przy stopach pozwala go upuścić. Podwójne wskazanie obiektu wiąże smycz, a szybkie potrząśnięcie dłonią zwalnia chwyt. | PL R `LEASH_PULL_*`, `LEASH_PICKUP_*`, `CREATURE_TUTORIAL_01…08`, `DYK_20` |
| Trzy smycze | Smycz nauki sprzyja naśladowaniu, smycz agresji wzmaga gniew, a smycz współczucia skłania do łagodnych zachowań. Zmiana nastawienia pod wpływem smyczy nie dowodzi trwałej lekcji. Można regulować długość uwiązanej smyczy. | PL `DYK_41`, `DYK_109`, R `LEASH_GOOD_AND_EVIL_*` |
| Codzienność | Zmęczenie, sen, pragnienie, potrzeby fizjologiczne, ciekawość, nuda, obawa i kontakt z graczem mogą konkurować. Wspólne rzucanie i łapanie przedmiotów służy budowaniu więzi. | PL `CREATURE_CURRENT_DESIRE_*`, R `LEARN_TO_PLAY_*`, `THIRSTY_*`, `LEARN_TO_POO_*`, G |
| Wioska | Opisano naukę budowy, znajdowania pokarmu na polu, korzystania z totemu i spichlerza, łowienia oraz tańca. Przywiązanie do spichlerza w jednej lekcji ma pomóc zaimponować osadzie. Nie zakładaj automatycznej dostawy po każdym przywiązaniu. | PL `CREATURE_LESSON_LEARN_NORMAL_ACTION_01…06`, `DYK_75`, R `GUIDE_IMPRESSES_TOWN_08…09` |
| Rozwój | Grota przedstawia m.in. wiek, wzrost, stan umysłu, poznane zachowania, cuda i sprawność bojową. Użycie podanego nasionka cudu należy odróżnić od opanowania umiejętności. Walka ma osobne sterowanie atakiem, unikiem i blokiem. | PL `NEW_TEMPLE_WELCOME_30…42`, R `GUIDE_TEACHES_SPELLS_*`, `GUIDE_TEACHES_FIGHT_03…05` |

**Różnice wersji.** Łatka 1.10 poprawiała m.in. utratę wiedzy między krainami, zachowanie smyczy po wczytaniu i skutki karcenia za jedzenie [P]. Dlatego nie należy każdej kary przeliczać wprost na wzrost zła. Przy późniejszych porównaniach zapisz wersję gry i etap samouczka.

## Indeks lokalny

Stan sprawdzony w lokalnej instalacji Complete Collection. W repozytorium pozostają opis i [narzędzie indeksujące](../Tools/creature_research.py). Wygenerowany raport jest prywatny, poza Git. Nie zawiera kwestii dialogowych, binariów, nagrań ani ścieżki instalacji. Gra go nie wczytuje.

| Zasób | Wynik audytu | Granica wniosku |
|---|---|---|
| Modele i ruch | 17 kontenerów CBN w `Data/CTR`. Wersja binarna 6, specyfikacja 27. Każdy wskazuje bazową siatkę. W `Data/CreatureMesh` rozpoznano 17 baz oraz 102 możliwe warianty sylwetki i wyglądu. | Nazwa pliku nie potwierdza dostępności gatunku w kampanii. Trzeba jeszcze zweryfikować kolejność wierzchołków, ruch, przypisanie kości i sposób łączenia wariantów. |
| Smycz | Model w `Data/Misc`, dwie kandydatury na tekstury w `Data/Textures`. | Do sprawdzenia przypisanie kanałów i reakcja liny na ruch. |
| Dźwięki | 11 banków w `Audio/SFX/Creature`, 1449 zaindeksowanych rekordów. | Rekord nie jest równoznaczny z unikalnym odgłosem ani z rozpoznanym zdarzeniem. Obecny manifest Eden nie wiąże ich z chowańcem. Polskie kwestie narratora wymagają osobnego sprawdzenia w bankach dialogowych. |
| Kontekst | 1118 wybranych kluczy pomocy. Wśród nich 755 z rodziny `CREATURE_*`, w tym 145 dotyczących bieżącego stanu i 435 dotyczących lekcji. Osobno 282 klucze z rodziny `NEW_DEVELOPMENT_STAGE_*`. | Liczba komunikatów nie oznacza liczby umiejętności. Warianty osoby gramatycznej i różne etapy tej samej lekcji mają osobne klucze. |

### Co blokuje odtwarzanie animacji z plików gry

Odczyt liczników w nagłówkach trzech bazowych modeli daje poniższe wartości. Wszystkie trzy zawierają wierzchołki z wpływem kilku kości.

| Model referencyjny | Kości | Prymitywy siatki | Wierzchołki | Trójkąty |
|---|---:|---:|---:|---:|
| Małpa | 76 | 2 | 954 | 1052 |
| Krowa | 48 | 3 | 1085 | 964 |
| Tygrys | 51 | 2 | 1382 | 1236 |

[Importer dłoni](../Tools/hand.py) sprawdza jedną konkretną siatkę o 22 kościach. [Obsługa rekwizytów](../Tools/props.py) w `bind_pose` dopuszcza do czterech kości bez mieszanych wpływów. W Eden [ruch ciała przy chwycie](CreatureGrasp.md) powstaje proceduralnie. Czasy sprawdzono w nagłówkach klipów krowy z dostarczonego `Data.zip`. Nadal wymaga weryfikacji sposób przeliczenia obrotów kości oryginalnego modelu. Przy testach własnego modelu sprawdź najpierw bark, łokieć, nadgarstek i pysk w kontakcie z pokarmem. Z daleka ma być widać zwrot głowy i zmianę postawy, z bliska punkt chwytu i moment przełknięcia.

### Odtwarzanie indeksu

Z katalogu projektu przy gotowych raportach `Saved/Inventory.json` oraz `Saved/AudioAudit.json` wystarczy ostatnie polecenie. Pierwsze dwa odświeżają raporty po zmianie instalacji. Wszystkie trzy polecenia obsługują parametr `--game`. Używaj tego samego katalogu bazowego dla każdego, bez dodatku.

```powershell
python Tools/inventory.py
python Tools/eden_audio.py
python Tools/creature_research.py
```

W `Saved/CreatureResearch.json` pole `models` wskazuje kandydatów według nazw. Wartość `null` sygnalizuje brak dopasowania. Pole `indexedRowsByBank` wskazuje banki względem katalogu Audio. W `helpLines` szukaj identyfikatora bez prefiksu `HELP_TEXT_`. Przykładowo `NEW_DEVELOPMENT_STAGE_LEARN_TO_EAT_04` prowadzi do instrukcji podania pokarmu. Numery wierszy liczymy od 1 w pliku UTF-16 wskazanym przez `helpSource`. Nie przenoś ich między wydaniami. Nie otwieraj profili, zapisów ani CreatureMind. Dane gry pozostają w instalacji użytkownika.

## Pierwsza próba w Eden

Poniższy plan pochodzi z wersji 0.8.0. Dziś głodna krowa potrafi sama [zjeść porcję ze stosu](CreatureMind.md), a najedzona może [przenieść zapasy](CreatureObjects.md). Dalsze punkty opisują propozycje porównań z grą źródłową.

**Plan kolejnych prób.** W 0.8.0 do testów wybrano krowę. Położenie przy wiosce jest robocze. Nadal brakuje potwierdzonych warunków pojawienia się chowańca i punktu startowego w kampanii.

1. **Sprawdź samą decyzję.** W stanie początkowym zapisz energię, nastrój, potrzebę uwagi, wiedzę o widzianych obiektach i ocenę zboża. Daj do wyboru podejście do widocznej porcji lub pozostanie przy graczu. Ukryty stos, którego chowaniec nigdy nie widział, nie może zmienić decyzji.
2. **Sprawdź kontakt.** Chowaniec zwraca wzrok ku podanej porcji, sięga po nią albo odmawia. Przyjęty pokarm może trzymać. Dopiero połknięcie zmienia sytość. Przerwanie przed chwytem pozostawia pokarm w dłoni. Po chwycie ma go chowaniec. Niezjedzona reszta musi mieć właściciela.
3. **Sprawdź wychowanie.** Rozdziel uspokajanie, zachętę do zjedzenia trzymanej porcji i późniejszą ocenę posiłku. Zapisz, którego zdarzenia dotyczył gest. Po wygaśnięciu okazji do oceny głaskanie może wpływać na relację bez zmiany preferencji pokarmu. To propozycja rozstrzygnięcia do porównania w grze.
4. **Sprawdź drugi wybór.** Uruchom trzy kopie tej samej sytuacji. Po posiłku zastosuj pochwałę, brak reakcji lub skarcenie. Przywróć identyczne warunki fizyczne, zachowując wyniesioną lekcję. W teście blisko granicy wyboru pokaż zmianę oceny zboża i wynikającą z niej zmianę zachowania. Nie wymuszaj innego wyboru przy skrajnym głodzie.
5. **Następna lekcja** obejmuje obserwację mieszkańca korzystającego ze spichlerza. Porównaj sytuację z widoczną dostawą i taką samą dostawę poza percepcją chowańca. Zmiana licznika magazynu sama w sobie nie jest pokazem.

### Integracja z istniejącym kodem

| Miejsce | Ryzyko i sposób sprawdzenia |
|---|---|
| [HandInput.cpp](../Source/ProjectEden/HandInput.cpp) i [HandSupply.cpp](../Source/ProjectEden/HandSupply.cpp) | Przy zajętej dłoni `TracePointer` i `RockInput` kierują wejście do obsługi zapasów. Rozpoznaj cel karmienia również w tej ścieżce, zanim `SupplyInput` wybierze grunt lub magazyn. Jeden gest ma jednego odbiorcę. Sprawdź zasłanianie przez drzewo, mieszkańca i budynek oraz brak kolizji z kamerą. |
| [VillageEconomy.cpp](../Source/ProjectEden/VillageEconomy.cpp) i [VillageValidation.cpp](../Source/ProjectEden/VillageValidation.cpp) | `TakeStock` odpisuje wydaną żywność i uwzględnia posiłki mieszkańców. Nie odejmuj jej po raz drugi. Przy zatrzymanej produkcji suma porcji w magazynie, dłoni, transferze, na ziemi, u chowańca i już zjedzonych ma pozostać stała. |
| [VillageSimulation.h](../Source/ProjectEden/VillageSimulation.h) | [FindPile](../Source/ProjectEden/CalfObjects.cpp) wyszukuje stos według rodzaju i położenia. `RemoveAtSwap` może podstawić inny stos pod ten sam indeks. Zabierz cel tuż przed chwytem i sprawdź, czy podmieniony stos pozostał nietknięty. |
| [VillageSimulation.cpp](../Source/ProjectEden/VillageSimulation.cpp) i [VillageRuntime.cpp](../Source/ProjectEden/VillageRuntime.cpp) | Wykorzystaj stały krok 0,1 s z `Advance`. W danej klatce może być kilka kroków. Własny stan i ewentualny generator losowy chowańca nie powinny zmieniać losowań wioski. Pauza zatrzymuje potrzeby i czas na ocenę. Rysowanie tylko interpoluje wynik. |
| [VillageNavigation.cpp](../Source/ProjectEden/VillageNavigation.cpp) | Siatka wokół osad ma ograniczony zasięg. Sprawdź `Project`, `Route`, prześwit dla dużego ciała, wodę i zablokowane dojście. Brak drogi nie świadczy o niechęci do zboża. |
| [Calf.cpp](../Source/ProjectEden/Calf.cpp) i [CalfMemory.cpp](../Source/ProjectEden/CalfMemory.cpp) | Po ponownym uruchomieniu tego samego wariantu sprawdź stan wiedzy. Pozycja, niesiony przedmiot i otwarta ocena należą tylko do poprzedniej sesji. [Profil](CreatureMemory.md) dotyczy pierwszej wyspy. |

W diagnostyce zapisuj czas symulacji, identyfikator zdarzenia i celu, obserwację, potrzebę, dostępne plany, powód odrzucenia, wybór, wynik, reakcję gracza i zmienioną preferencję. Gracz ma widzieć spojrzenie, wahanie i reakcję ciała. Zapis diagnostyczny w `Saved` służy wyjaśnieniu wyniku, bez nowego stałego panelu.

**Odbiór próby.** Ta sama sekwencja przy 30, 60 i 120 FPS ma dać te same decyzje, ilości i przypisanie pochwały. Sprawdź też odmowę, przerwany gest, pauzę, reset, usunięty stos oraz pochwałę po innej akcji. Powtórz `EdenSupplyTest`, `EdenEconomyTest` i `EdenVillagerHandTest`. Zobacz w edytorze i Win64 moment spojrzenia, kontaktu dłoni z pokarmem i przełknięcia. Trwałość wiedzy sprawdź w dwóch procesach gry. [Lekcje cudów](CreatureLearning.md) mają osobną próbę. Wzrost i walka pozostają do sprawdzenia w kolejnych etapach.

## Pomiary do uzupełnienia

W tej sesji zbadano dokumenty, metadane i kod. Nie zmierzono oryginalnej rozgrywki. Przy każdej próbie dopisz wersję, gatunek, wiek, etap nauki, stan potrzeb, aktywną smycz, liczbę powtórzeń i lokalny identyfikator nagrania z liczbą klatek na sekundę. W repozytorium pozostaw tylko wnioski.

| Co trzeba ustalić | Jak odróżnić możliwe wyjaśnienia | Stan |
|---|---|---|
| Moment przejęcia pokarmu | Porównaj krótki i długi nacisk przy pełnej dłoni. Oznacz klatki zwrotu głowy, kontaktu, utraty ładunku i przełknięcia. | Brak pomiaru |
| Znaczenie dotyku | Porównaj identyczny ruch przed podaniem, z pokarmem w łapie, po połknięciu i po nowej akcji. Zanotuj, czego dotyczyła lekcja. | Brak pomiaru |
| Granica między głaskaniem a karceniem | Zmieniaj prędkość ruchu przy tej samej długości, części ciała i odległości kamery. | Brak pomiaru |
| Uczenie z obserwacji | Porównaj powtarzane pokazy widoczne i niewidoczne, ze smyczą nauki i bez niej. Rozdziel pierwsze naśladowanie i samodzielne powtórzenie. | Brak pomiaru |
| Wzrost i dźwięk | Porównaj sylwetkę względem tej samej postaci i wysokości drzwi. Zaznacz początek gestu i odgłosu oraz rozdziel głos chowańca od narratora. | Brak pomiaru |
