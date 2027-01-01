# Archiwum stanów projektu

[Aktualny stan](PROJECT_STATE.md) · [Mapa projektu](Docs/Index.md)

# Project Eden · 0.18.0 · Samodzielna krowa

## 0.19.0 · 1 stycznia 2027

Po puszczeniu smyczy klawiszem L można obserwować krowę przez Shift + 9. Krowa bada kamienie, zabawki oraz stosy zboża i drewna. Podpis przy PPM wskazuje osobno podniesienie i późniejszą czynność. Podczas zbliżenia gracz może nagrodzić albo skarcić ostatnie zachowanie. Krowa wykorzystuje też pokazy na smyczy nauki. [Instrukcja, warunki i ograniczenia](Docs/CreatureObjects.md) oraz [źródła czasów ruchu](Docs/CreatureGrasp.md).

[Profil krowy](Docs/CreatureMemory.md) zachowuje oceny, próby, pokazy, więź, nawyki i naukę cudów. Szybkie lekcje pozostają włączone. Play.cmd -EdenClassicLearning używa osobnego profilu, a Play.cmd -EdenNoMemory pozwala testować bez wczytywania i zapisywania. Przy wymianie całego buildu zachowaj katalog Builds/Windows/ProjectEden/Saved/SaveGames.

W [próbie czterech procesów](Docs/Build.md#aktualizacja-do-0190) sprawdzono skarcenie rzutu, nagrodę za dostawę 186 jednostek zboża, zmianę decyzji po restarcie, odzyskanie kopii i ochronę obcej wersji. Osobna próba bez przestawiania obiektów sprawdza samodzielny bieg po kamień i powrót z nim do domu.

W edytorze i Win64 sprawdzono ocenę oraz odtwarzanie pamięci przy 30, 60 i 120 FPS. W próbie na niezmienionej wyspie przy 30 FPS krowa podniosła kamień 98,9 m od startu i ukończyła powrót w 58,8 s. Odległość od startu przy odłożeniu wyniosła 3,5 m. Maksymalna różnica między środkiem chwytu i ciałem fizycznym wyniosła 8,5 cm. To wyniki konkretnej próby. Przerwanie niesienia drewna smyczą zachowało 173 jednostki. Przy 41 wolnych miejscach w magazynie reszta ładunku wróciła na ziemię.

Kontrola dokumentacji i 128 testów Pythona przeszły. Win64 przeszedł też próby samodzielności i nauki cudów przy 30, 60 i 120 FPS oraz próby smyczy, podnoszenia i menu. Lokalny film `Saved/ProjectEden-0.19.0.mp4` zawiera 25,45 s z próby Win64 z ustawionym kamieniem i stosem zboża. W pakiecie podmieniono EXE, PDB i PAK. W porównaniu 1965 wpisów UFS zmienił się tylko DefaultGame.ini. Poprzednie pliki są w `Builds/Backup0180`.

Ograniczenia pozostają w [planie](ROADMAP.md). Nie ma zapisu stanu całej wyspy. Dobór zachowania i ruchy stawów są przybliżeniem. Pomiary klipów nie potwierdzają zgodności animacji ani wag uczenia z oryginałem.

## 0.18.0 · 1 stycznia 2027

Krowa wybiera cel biegu i osobno kieruje wzrok. Po odpięciu smyczy klawiszem L można śledzić ją przez Shift + 9. Zwykłe 9 zatrzymuje ją na chwilę. [Zachowania, sterowanie i ograniczenia](Docs/CreatureMind.md) oraz [dane odniesienia](Docs/CreatureMindData.md).

Na potrzeby testów oba cuda wymagają po dwóch udanych pokazach z osobnych rogów na smyczy nauki. Po każdym pokazie tego samego cudu odczekaj co najmniej sekundę. Poprzednie progi przywraca Play.cmd -EdenClassicLearning. [Przebieg lekcji](Docs/CreatureLearning.md).

W 45-sekundowych próbach Win64 przy 30, 60 i 120 FPS krowa rozpoczynała po siedem biegów i pokonywała samodzielnie od 108,1 do 140,4 m. W każdej próbie zjadła 144 z 430 jednostek zboża. Sprawdzono reakcję na odebranie celu, przejęcie przez smycz i powrót do samodzielnego ruchu. W próbie celowo zmieniono głód na starcie i zmęczenie pod koniec. Liczby opisują test. Przebieg normalnej gry zależy od sytuacji. [Jak powtórzyć próby](Docs/Build.md#aktualizacja-do-0180).

Przeszło 126 testów Pythona i kontrola dokumentacji. W edytorze i pakiecie Win64 sprawdzono decyzje oraz lekcje przy 30, 60 i 120 FPS, w tym dostarczenie 704 jednostek zboża własnym cudem. Klasyczne progi potwierdzono w osobnych przebiegach. W pakiecie sprawdzono również smycze, nagradzanie, menu, rzucanie i gesty. W teście skracania smyczy etap 37 zaczyna teraz z otwartego miejsca przy wybranym drzewie. Pozwala to zmierzyć powrót niezależnie od długości podejścia w poprzednim etapie.

Lokalny podgląd `Saved/ProjectEden-0.18.0.mp4` zawiera 20,3 s z próby Win64. W pakiecie zaktualizowano EXE, PDB i PAK. W porównaniu 1965 wpisów UFS zmienił się tylko numer wersji w DefaultGame.ini. Poprzedni pakiet można przywrócić z `Builds/Backup0170`.

Ograniczenia pozostają w [planie](ROADMAP.md). Zasięg, tempo i oceny zachowań to przybliżenia. Nauka i preferencje są przechowywane do końca sesji.

# Project Eden · 0.17.0 · Krowa uczy się cudów

## 0.17.0 · 1 stycznia 2027

Na pierwszej wyspie krowa uczy się jedzenia i leczenia, obserwując udane rzuty. Smycz nauki zwiększa przyrost i pozwala zapamiętać zastosowanie cudu. Chowaniec ma własny zapas mocy. PPM na krowie pokazuje wyniki i pozwala ocenić ostatni rzut. [Opis działania](Docs/CreatureLearning.md) i [źródła progów](Docs/CreatureLearningData.md).

Wszystkie 123 testy Pythona przeszły. Kontrola odnośników, wersji i nazw flag w mapie projektu nie wykazała błędów. Edytor i pakiet Win64 zaliczyły `-EdenLearningTest` przy 30, 60 i 120 FPS. W próbie krowa dostarczyła 704 jednostki do spichlerza bez uszczuplenia mocy gracza. Sprawdzono także inny rodzaj smyczy, kierunek spojrzenia, odległość, odstęp między pokazami, powtórne dozowanie, samodzielne leczenie, rezygnację po wyzdrowieniu celu oraz ocenę. W pakiecie ponownie sprawdzono gesty i rzucanie przy wszystkich trzech częstotliwościach, smycze i menu przy 60 FPS. [Jak powtórzyć próby](Docs/Build.md#aktualizacja-do-0170).

W pakiecie wymieniono program i symbole. Porównano 1965 wpisów UFS, zmieniła się tylko wersja w DefaultGame.ini. Poprzednie pliki są w Builds/Backup0161. Lokalny podgląd Saved/ProjectEden-0.17.0.mp4 zaczyna się po siedmiu pokazach testowych.

Do potwierdzenia pozostają liczba pokazów leczenia w oryginale, odzyskiwanie mocy, zasięg wzroku i wpływ oceny na kolejne decyzje. Postęp jest częścią bieżącej sesji. Lekcje scenariuszowe i zapis profilu pozostają w planie.

# Project Eden · 0.16.1 · Gesty i odwoływanie cudów

Stan z 1 stycznia 2027. Prywatne repozytorium project-eden, main, baza 2d132fe. Punkt odniesienia BW-Light-Tools 0.4.0, HEAD 1554891. Następną sesję zacznij od git status, git log -1 oraz [listy priorytetów](ROADMAP.md).

## 0.16.1 · Gesty i odwoływanie cudów

Rozpoznawanie gestów dłoni toleruje mniejsze i bardziej przekrzywione znaki, przerwy oraz dojazd do pierwszego łuku. Zatrzymanie na 80 ms wystarcza do sprawdzenia śladu także przy nierównym czasie klatek. Po spirali działa S od obu końców, lustrzane S i niedomknięte serce. Samo serce wciąż wybiera smycz współczucia. [Sterowanie](Docs/Miracles.md#gesty-dłoni).

Esc, potrząśnięcie oraz ponowne wybranie tego samego cudu odwołują go z dźwiękiem i wygaszeniem efektu w dłoni. Zwolnienie dłoni i rozliczenie mocy następują od razu. [Dobór efektów](Docs/MiracleData.md#odwołanie-cudu) i [dźwięku](Docs/Audio.md#głosy-i-dźwięki-cudów) wymaga jeszcze porównania z nagraniem z gry.

Przeszło 118 testów Pythona. Edytor i Win64 przy 30, 60 i 120 FPS zaliczyły 19 wzorców i 13 przypadków ruchu, przywołanie obu cudów, zrzut 254 jednostek, odwołanie reszty rogu ze zwrotem mocy, leczenie i potrząśnięcie w trybie wyboru. W Win64 przeszły także próby smyczy oraz rzucania cudów przy wszystkich trzech częstotliwościach i menu przy 60 FPS. Testy korzystają z zadanych ścieżek kursora. Warto zebrać od gracza przykłady nierozpoznanych gestów przy swobodnej grze.

Play.cmd uruchamia zaktualizowany pakiet Win64. Bank ma 241 nagrań w 50 grupach. W UFS zmieniły się DefaultGame.ini i AudioEvents.json. Kopia poprzednich plików znajduje się w Builds/Backup0160. [Testy i nagrywanie](Docs/Build.md#aktualizacja-do-0161). Obejrzano obraz w edytorze oraz obraz i dźwięk z pakietu. W lokalnym podglądzie Saved/ProjectEden-0.16.1.mp4 odwołanie wypada około 8,55 s. Mikser nie zgłosił pominiętych głosów ani przesterowania.

## 0.16.0 · Cuda przywoływane gestami

Okrągła spirala zgodnie z ruchem zegara otwiera wybór cudu. Przez 30 s można narysować S lub serce. Oba znaki działają z dala od świątyni. Gest i kliknięcie prowadzą do tego samego ładowania, rzutu i rozliczenia mocy. Rozpoznanie odtwarza `G_SpellGestureRecognise` z lokalnego archiwum, a drugi znak także polską nazwę cudu. [Sterowanie](Docs/Miracles.md#gesty-dłoni) i [testy](Docs/Build.md#aktualizacja-do-0160).

Przeszło 117 testów Pythona. Edytor i Win64 przy 30, 60 i 120 FPS rozpoznały wszystkie 19 lokalnych śladów z Data.zip, w tym spiralę i S z pokazu nauczyciela. W osobnej próbie sterowania dłoń narysowała cztery znaki i wybrała oba cuda, zrzuciła 254 jednostki i uleczyła mieszkańca. Sprawdzono też błędne kształty, przerwę w S, wygaśnięcie wyboru oraz szerokie potrząśnięcie. W pakiecie przeszły próby smyczy przy 30 i 60 FPS, menu oraz zwykłych rzutów przy 30, 60 i 120 FPS. Pełny róg nadal daje 704 jednostki. Tolerancja gestów i poziom efektów pod głosami wymagają jeszcze oceny podczas swobodnej gry.

Play.cmd uruchamia lokalny pakiet Win64. Sprawdzono 1965 wpisów UFS, w tym odświeżone DefaultGame.ini i AudioEvents.json. Banki pozostały bez zmian. Poprzedni program i pakiet znajdują się w Builds/Backup0151. Saved/GestureSamples.txt zawiera dane testowe i pozostaje poza Git oraz pakietem.

W Saved/ProjectEden-0.16.0.mp4 jest 17 sekund nagrania z pakietu po odcięciu sekundy wczytywania. Potwierdzono odsłuchem pełne polskie zapowiedzi obu cudów. Mikser nie zgłosił przesterowań ani zgubionych głosów.

## 0.15.1 · Ładowanie cudu w dłoni

W czasie modlitwy jeden delikatny czerwony okrąg z maską `Power_Up_Band.L3d` kurczy się wokół widocznej dłoni. Szybkość rośnie wraz z częścią kosztu pokrytą przez zapas mocy. [Opis efektu](Docs/Worship.md#pierścienie-mocy) zawiera wzór dobrany do relacji gracza. Brakuje pomiaru tempa z oryginalnej gry. Koszty cudów, tempo modlitwy i dozowanie pozostają bez zmian.

Przeszło 113 testów importerów. Zbudowano edytor i Win64. W pakiecie uruchamianym przez Play.cmd odświeżono program i konfigurację. Poprzednie pliki z 0.15.0 są w Builds/Backup0150. W edytorze i Win64 potwierdzono tempo przy 30, 60 i 120 Hz oraz widoczność okręgu w ujęciach ze świątynią i poza nią. Dodatkowo sprawdzono tryb bez tekstury przy 1600 × 900. [Procedura weryfikacji](Docs/Build.md#aktualizacja-do-0151) obejmuje również nagranie z gry. Lokalny film `Saved/ProjectEden-0.15.1.mp4` trwa 11 s. `Saved/ProjectEden-Pulse.gif` pokazuje obok siebie powtarzane fragmenty tej próby na początku i pod koniec ładowania.

## 0.15.0 · Cuda w dłoni i zapasy pierwszej wyspy

Wybór jabłka daje po naładowaniu róg obfitości. Trzymanie PPM wysypuje zboże, puszczenie zatrzymuje strumień. Serce działa jednym kliknięciem. [Sterowanie](Docs/Miracles.md) i [źródła liczb](Docs/MiracleData.md) opisują też przybliżenia. Spichlerz korzysta z modeli zawartości i punktów mocowania z Data.zip. Nordowie zaczynają z 20 000 jednostek żywności i 30 000 drewna. [Gospodarka](Docs/Village.md), [wiara](Docs/BeliefWitnesses.md) i [chowaniec](Docs/Creatures.md) mają osobne zestawienia.

Przeszło 113 testów importerów. Zbudowano edytor i Win64. Sprawdzono bajt po bajcie 1965 wpisów UFS. Wersja lokalna działająca przez Play.cmd używa EDCT0004 (22 sekcje, 17 tekstur, 2736 trójkątów) i nowego Village.json. Poprzedni program i pakiet znajdują się w Builds/Backup0140. Materiały i IoStore są niezmienione względem 0.14.0.

W edytorze i pakiecie potwierdzono wybór, ładowanie, chwyt, leczenie i podział jednego rogu na 326 + 378. Głodny wierny zjadł z kopca 94 jednostki. Po przerwie nie ubywa zboża. W Win64 30/60/120 Hz pełny zrzut trwał 120/240/480 klatek, zawsze po 704 jednostki. To przybliżenie na podstawie poradników i liczebności dawek. Testy Supply, Logic, CalfTest i wariant zastępczy w edytorze przeszły. Po 1800 s symulacji przy każdej z trzech częstotliwości raport pokazuje 85 osób, 30 narodzin, zero błędów zadań i zero blokad. To wyniki symulacji Eden.

W [teście nagrania](Docs/Build.md#aktualizacja-do-0150) z Win64 oceniono obraz i dźwięk. Lokalny film `Saved/ProjectEden-0.15.0.mp4` ma 360 klatek, 12 s i obie polskie zapowiedzi. W teście miały miejsce dwa uruchomienia dźwięku sypania, jedno leczenie i dwa sygnały gotowości. Mikser nie zgubił zdarzeń. Nadal brakuje pomiaru wydajności rogu w konkretnej wersji gry, wzoru przyrostu wiary i przelicznika prędkości chowańca.

## 0.14.0 · Pierścienie mocy i polskie głosy

Przy ładowaniu energia płynie z misy do palca. Wcześniejsza próba dokumentowała już naładowany cud. Pomijała białe kwadraty rysowane z tekstury iskier. Nowe ujęcia wymagają trwającej modlitwy, dodatniej mocy i kwoty poniżej kosztu. [Opis warstw i źródeł](Docs/Worship.md), [próbki głosów](Docs/Audio.md) i [procedura nagrania](Docs/Build.md).

Zaliczone 109 testów narzędzi, obie kompilacje, próby MiraclesTest, SupplyTest, Logic, CalfTest i wariant `-EdenPlainTemple`. Win64 z bankami z archiwum ładuje 239 próbek. W 1920 × 1080 przy 30, 60 i 120 FPS test obwódek wykrył 3, 4 i 2 puste czerwone pierścienie w badanych ujęciach odpowiednio na placu, przy agorze i z chramem za kamerą. Przy 1600 × 900 i 60 FPS wykrył 4, 3 i 3. Zapas po 165 s wyniósł 7946,62 przy pięciu osobach w modlitwie. Obejrzano kadry i odsłuchano polski miks. Lokalny film z pakietu Win64 `Saved/ProjectEden-0.14.0.mp4` ma 330 klatek i 11 s. Mikser nie zgubił zdarzeń ani nie przesterował nagrania. Tempo i odstępy obręczy oraz synchronizację próbek dobrano w Eden.

## 0.13.0 · Symbole cudów i światło modlitwy

Z dostarczonego `Data.zip` odczytano serce, jabłko, złotą dłoń, promień wieży oraz tekstury świateł. Model 203 ma gniazdo w dłoni. Używają go zarówno znaki na murze, jak i znaki przy agorze. W `pre_intro.bik` i `tips.bik` są kadry referencyjne ołtarza. Reprodukcja animacji w silniku Eden jest przybliżeniem. Szczegóły importu i przybliżenia opisano w [indeksie efektów](Docs/Worship.md#symbole-i-światło).

Zaliczone 108/108 testów narzędzi. Pierwsza próba ujawniła, że pudełko kolizji agory zasłania wskazywane serce. Po dodaniu sprawdzenia powierzchni budynku test wyboru czarów przy agorze i na murze przechodzi. Zaliczone obie kompilacje, MiraclesTest i SupplyTest w edytorze i Win64. Sprawdzono rzeczywiste obrazy symboli, poświaty placu i wiązki wieży. W próbach z dźwiękiem przy 30, 60 i 120 FPS po 165 s ponownie 8 osób przydzielonych, 5 modlących się, 7946,62 mocy. Bez zgubionych zdarzeń miksera. Zaliczone także Logic, CalfTest, test uwiązania, kontrola zgodności ze starszym EDCT0002 oraz próba z parametrem `-EdenPlainTemple`. Po 1800 s symulacji nadal 83 osoby, 28 urodzeń i zero blokad.

Pakiet UFS i IoStore przygotowany z wyników gotowania na dysk jak w 0.12.0. Zweryfikowano 1965 plików po rozpakowaniu, odtwarzalność pakietu EDCT0003 (4 272 331 bajtów) i sumy siedmiu plików wdrożeniowych. Poprzedni zestaw jest w Builds/Backup0120. Standardowy Play.cmd uruchamia wersję 0.13.0 z Builds/Windows. Dane i obrazy z gry pozostają poza Git.

## 0.12.0 · Świątynia pierwszej wyspy

Z dostarczonego przez użytkownika `Data.zip` importer odczytuje wieżę, zagrodę, bramę, mur modlitw, ołtarz, dwa proporce, materiały i podłoże. Źródła i przypisania opisano w [indeksie modeli](Docs/Worship.md#zgodność-modeli-cytadeli). W grze **T** pokazuje cały zespół. Parametr `-EdenPlainTemple` pozwala porównać wcześniejszą bryłę. Archiwum i dane wynikowe pozostają lokalne.

Pierwsza próba w edytorze wykazała odwrócone trójkąty podłoża i brak obsługi pustej przestrzeni w bramie. Oba błędy poprawiono. Filtracja tekstur podłoża działa w ich źródłowej rozdzielczości. Pierwszą wieżę wybrano z nazwy modelu, a neutralną teksturę muru dopasowano po UV. Dokładny sektor placu podczas misji i zmiany związane z moralnością wymagają porównania. Brama pozwala przydzielać wiernych. Widok wnętrza pozostaje do zrobienia.

Weryfikacja 1 stycznia 2027. Zaliczone 101/101 testów narzędzi, kompilacje ProjectEdenEditor i ProjectEden, MiraclesTest z wymuszonym importem i SupplyTest w edytorze i Win64. Obejrzano widoki wieży i placu w obu wersjach. W pakiecie zaliczono też Logic, CalfTest, wariant awaryjny oraz zestawy audio Miracles i Supply przy 30, 60 i 120 FPS. Przy ustawieniu 18% po 165 s we wszystkich trzech próbach przydzielonych było 8 osób, modliło się 5, a zapas mocy wynosił 7946,62. Zmiana od poprzedniego pomiaru towarzyszy przesunięciu celu marszu. Przy 1800 s wioska miała 83 osoby, 28 urodzeń i zero blokad.

Gotowanie zakończone w trybie dyskowym z `-SkipZenStore`. Etap przygotowania katalogu dystrybucji UAT wymagał niedostępnego zapisu w katalogu silnika. Pakiety UFS i IoStore zbudowano lokalnie narzędziem UnrealPak z wyników gotowania i poprzedniego wykazu UFS uzupełnionego o Citadel.bin. Sprawdzono zgodność 1965 plików po rozpakowaniu UFS oraz sumy siedmiu podmienionych plików w Builds/Windows. Kopia 0.11.0 jest w Builds/Backup0110.

## 0.11.0 · Plac modlitw i totem

[Kontrola zgodności modeli cytadeli](Docs/Worship.md#zgodność-modeli-cytadeli) wykazała, że plan na Land1 wskazuje pozycję budowy, a wpis serca cytadeli odsyła do atrapy. Modele zewnętrzne mają nagłówki L3D w osobnych plikach ZZZ. Bieżący importer obsługuje archiwum G3D. Sprawdzono metadane bez zmiany kodu, zasobów i wersji gry.

Przy agorze działa ruchomy totem. Podniesienie wyznacza procent populacji, stuknięcie wywołuje zmianę warty. Autorska wieża i osobny plac modłów mają wspólną obsługę dłoni, cuda można wybrać na murach lub przy agorze. Wierni tańczą, jedzą z kopców przy ołtarzu i robią przerwy. Zboże na ziemi rośnie wraz z dostawą.

Weryfikacja 1 stycznia 2027. Zaliczone 85/85 testów importerów, kompilacja edytora i Win64 Development oraz próby MiraclesTest i SupplyTest z kontrolą ujęć w obu wersjach. Po obejrzeniu placu skorygowano widoczność kamieni i posadzki oraz jasność rogu. Przy 30, 60 i 120 FPS w pakiecie ustawienie totemu na 18% wyznaczyło 8 osób. Po 165 s modliło się 5 osób, zgromadzono 8033,82 mocy. W osobnej próbie kliknięcie w misę utworzyło kopiec. Wierny zjadł jedną porcję i zapas na placu spadł do zera. Test zmiany grupy i zastępstwa po wyczerpaniu zakończył się pomyślnie.

Zaliczone Logic dla wioski, CalfTest przy 60 FPS oraz Miracles i Supply z dźwiękiem przy 30, 60 i 120 FPS. Brak zgubionych zdarzeń miksera. Po 1800 s bez przydziałów nadal 83 osoby, 28 urodzeń i zero blokad. Porównano 1964 pliki wyodrębnione z pakietu UFS z wejściem oraz sumy wdrożonego programu, symboli i pakietu. Kopia wersji 0.10.0 jest w Builds/Backup0100. [Opis sterowania](Docs/Miracles.md) i [indeks odniesień](Docs/Worship.md) rozdzielają potwierdzone dane od założeń dotyczących m.in. wydajności zrzutu, progów potrzeb i geometrii placu.

## 0.10.0 · Świątynia na pierwszej wyspie

Importer wioski odczytuje położenie planowanej świątyni gracza oraz parametry modlitwy, leczenia i jedzenia z lokalnych danych. Pierwsza wyspa udostępnia oba cuda od początku rozgrywki.

Zintegrowano [świątynię, przydziały i cuda](Docs/Miracles.md). Próba edytora potwierdziła modlitwę po dojściu, rzucenie obu cudów, przepełnienie magazynu i reset. Cztery efekty audio pochodzą z archiwum użytkownika. Nie używać poprzedniego instalatora nagrań po rozszerzeniu manifestu.

Weryfikacja 1 stycznia 2027. Testy importerów 85/85. Kompilacja edytora i Win64 Development zakończona pomyślnie. Obejrzano render obu wersji. Po korekcie zrzut jest widoczny nad częścią żywnościową magazynu. Przy 60 FPS w edytorze oraz 30, 60 i 120 FPS w pakiecie test przydzielił 8 osób. Po 165 s pięć osób modliło się, zapas wynosił 8327,82. Cztery rodzaje efektów odtworzone, 235 próbek wczytanych z zestawu archiwalnego, brak zgubionych zdarzeń miksera. Zaliczone testy Logic dla wioski, Supply dla audio przy trzech częstotliwościach i CalfTest przy 60 FPS. Bilans po 1800 s bez przydziałów nadal daje 83 osoby, 28 urodzeń i zero blokad.

Porównano 1964 pliki UFS z wejściem oraz sumy pakietu, programu i obu manifestów po wdrożeniu. Kopia poprzedniej wersji jest w Builds/Backup090. Dalsza weryfikacja dotyczy przede wszystkim [wydajności jedzenia i podziału mocy](Docs/Miracles.md#przybliżenia-i-braki). Wersja testowa umożliwia użycie czarów przed wdrożeniem misji budowy.

## 0.9.0 · Wiara i agora

Etap 1 · 1 stycznia 2027. W lokalnym `Scripts/InfoScript2.txt` wiersze 2858 i 6938 podają dwie sekundy oczekiwania na odczyt wiary nad agorą. Wiersze 57 oraz 124 skryptu Land1 i obie instancje modeli w Props.json potwierdzają pozycje agor. Oddzielny wpis dla gracza i strony neutralnej musi zachować także brak deklaracji.

Etap 2. Importer zachowuje kolejność wpisów wiary i limitów, strony, zapis dziesiętny i pozycje agor również w nieaktywnych osadach. Odczytuje zasięgi z lokalnego info.dat po sprawdzeniu skrótu pliku. Testy importerów 76/76.

Etap 3. [Odczyt agory i pomiar zasięgu](Docs/BeliefWitnesses.md) działają dla obu aktywnych osad. Karta pokazuje początkowe wartości ze skryptu. F3 podaje stan po ostatniej akcji. Przegląd 255 stanów mieszkańców potwierdził dwa rekordy wrażenia z tą samą nazwą. Brakuje potwierdzonego przeliczenia reakcji na zmianę wiary. Nie włączono naliczania ani przejmowania osad.

Etap 4. Edytor i Win64 Development skompilowane. Po poprawce promień trafia w powierzchnię agory również wewnątrz bryły kolizji. Odczyt po 2 s potwierdzony w edytorze przy 60 FPS i w Win64 przy 30, 60 i 120 FPS. Obejrzano obrazy z obu wersji. Próby podnoszenia i dostaw w Win64 zaliczone. Sprawdzono zgodność 1964 plików pakietu UFS. Kopia poprzedniego exe, pdb i pak jest w Builds/Backup086.

Etap 5. Pełna próba `Tools/TestVillage.ps1 -Suite Logic` w Win64 zaliczona. Przy 30, 60 i 120 FPS po 1800 s uzyskano identyczny bilans, 83 osoby, 28 urodzeń, zero błędów i zablokowanych zadań. Próby gospodarki, populacji, interakcji ręką, agor i menu zakończone poprawnie. Zweryfikowano zgodność pliku wykonywalnego, pakietu i Village.json z wersją testowaną.

## Audyt wiary mieszkańców

Etap 1. Przeanalizowano statycznie rewizję `eb48ae2773c016723778957ff19665a9beb72e52` projektu sp00nznet/bw. Archiwum pozostaje lokalnie w `Saved/BWReference/bw-eb48ae2.zip`. Nie uruchamiano ani nie dołączano jego kodu do gry. Rekonstrukcja zawiera niepełne procedury wiary. Każda liczba w mechanice ma mieć wskazane wydanie, źródło, jednostkę, miejsce użycia i test zgodności. Nieustalone parametry pozostają jawnie nieznane.

Etap 2. [Indeks źródeł dla wiary](Docs/Belief.md) prowadzi do map, danych balansu, kampanii i punktów integracji. [Porównanie z win1.41](Docs/Belief141.md) opisuje różnice dotyczące limitów, odległości, neutralności i wyboru strony. [Mapa pozostałych systemów](Docs/BWSystems.md) zawiera też wskazówki do gestów, smyczy, ekonomii i fizyki.

Etap 3. `python Tools/belief_audit.py` zapisał lokalnie w `Saved/BWReference` indeks 2375 plików, raport JSON i dwie tabele CSV. W 9 mapach odczytano 68 wpisów wiary i 99 limitów. W kampanii znaleziono 27 miejsc wywołań. Testy Python 73/73, w tym kontrola map, wywołań kampanii i odtworzenie bajtów 17 rekordów potrzeb i 41 reakcji po przejściu przez JSON. Brak zmian w kodzie wykonywanym przez grę. Przed włączeniem mechaniki sprawdzić wpływ samouczka Azteków, dobór świadków i wynik poszczególnych tur.

## 0.8.6 · Dźwięki z archiwum

Etap 1. Porównano długości i CRC wszystkich 231 próbek z 40 grup manifestu. W dostarczonym music.zip znaleziono komplet. Tryb lokalnego archiwum wyłącza syntezę i zastępuje odwołania do instalacji oraz pamięci podręcznej ról.

Etap 2. Testy importerów 66/66. Zbudowano edytor i Win64 Development. Zweryfikowano 1964 pliki pakietu UFS i zawartość obu katalogów ArchiveAudio, po 38 plików. Poprzedni pakiet w Builds/Backup085. [Przygotowanie nagrań](Docs/Audio.md#archiwum-086).

Etap 3. W edytorze i Win64 test sceny oraz odrębny test dźwięków krowy i smyczy przeszły przy 60 FPS. Obie wersje potwierdziły 231 próbek, zero brakujących grup i wyłączoną syntezę. Odsłuchano fragmenty nagrań Win64. Próba interakcji 50 s bez przesterowania i konfliktu głosów.

## 0.8.5 · Rozpoznawanie gestów

Etap 1. Importery 66/66. Wcześniej dopiero zakrzywienie toru uruchamiało widoczny ślad. Postój na pierwszym odcinku mógł usunąć początek znaku. Oddzielono próbkowanie dłoni od wyświetlania rozpoznanego gestu.

Etap 2. Zbudowano edytor i Win64 Development, sprawdzono 1964 pliki pakietu UFS. W teście dodano pauzę 0,17 s na pierwszym łuku E. Edytor rozpoznał cały znak bez przycięcia pierwszych próbek. Kopia 0.8.4 w Builds/Backup084.

Etap 3. Edytor i Win64 przy 60 FPS pokazały pusty tor w trakcie rysowania i pełne E po rozpoznaniu. Przeszły próby interakcji z dźwiękiem, Tour i próby Win64 przy 30 oraz 120 FPS. W dodatkowej minucie ruchów nie wywołano smyczy przypadkiem. Testy korzystają z symulowanego wejścia myszy.

## 0.8.4 · Przywoływanie smyczy

Etap 1. Rozpoznane E było odrzucane przy pustej dłoni. Bieg zależał od dwukliku. W dostarczonym archiwum udało się potwierdzić trzy polskie nazwy smyczy w nagraniach samouczka. Importery 66/66. Kopia wersji 0.8.3 w Builds/Backup083.

Etap 2. Zbudowano edytor oraz Win64 Development i zweryfikowano 1964 pliki pakietu UFS. W pierwszej próbie edytora E przywołało smycz z pustą dłonią, a jeden PPM uruchomił bieg do celu odległego o 9,30 m. Obejrzano dym i znacznik celu. Do obu instalacji dodano po trzy lokalne nagrania zapowiedzi.

Etap 3. Testy interakcji przeszły w edytorze przy 60 FPS i w Win64 przy 30, 60 i 120 FPS. Dodatkowa minuta przy 30 i 120 FPS bez przypadkowej zmiany smyczy. Próby 60 FPS wczytały po 25 plików WAV, potwierdzenie rozkazu w obu nagraniach nastąpiło 6 ms po poleceniu. Odsłuchano polskie nazwy i fragment z gry. Brak przesterowania. Testy menu, miksera i Tour w Win64 przeszły. Wejście sprawdzano przez symulację ruchu kursora. Dokładne przypisanie efektów w pierwowzorze pozostaje niepotwierdzone. [Obsługa smyczy](Docs/Creatures.md#sterowanie).

## 0.8.3 · Lokalne nagrania chowańca

Etap 1. W dostarczonym przez użytkownika archiwum rozpoznano banki krowy, chowańca i interakcji. Do przygotowania nagrań wykorzystano wyłącznie efekty z archiwum. Testy importerów 66/66. Rozdzielono jedzenie, odmowę, nagrodę i karcenie. Kopia poprzedniego pakietu jest w Builds/Backup082.

Etap 2. Z archiwum użytkownika przygotowano lokalnie 22 pliki WAV z 23 próbek SFX. Gra i edytor korzystają z dwóch zgodnych katalogów CalfSounds. Do odtworzenia zestawu służy lokalny skrypt Saved/CalfZipQA/prepare.py uruchamiany z katalogu projektu pod Pythonem 3.12. Tarcie i naprężenie liny pozostały syntetyczne. Muzyka i dialogi bez zmian. [Zakres podmiany](Docs/Audio.md#lokalny-zestaw-083).

Etap 3. Zbudowano edytor i Win64 Development. Zweryfikowano 1964 pliki pakietu UFS. Przy 60 FPS w obu wersjach wczytano komplet 22 WAV. Przeszły próby interakcji, izolowana próba miksera Win64 oraz test menu przez Play.cmd. Odsłuchano fragmenty nagrań. Oba posiłki wyzwoliły żucie, odmowa wystąpiła raz. Sześć powrotów kamery wyciszyło zbliżenie, bez przesterowania i konfliktu głosów.

## 0.8.2 · Głaskanie i wygląd krowy

Etap 1. Zachowano poprzednią wersję w Builds/Backup081 i kadry sprzed zmian w Saved/Before082. Importery 66/66. Powtórzono błąd w edytorze w próbach 26 i 33 przy 60 FPS. Krótki pionowy ruch na brzuchu i ruch po głowie z zatrzymaniem nie zmieniały oceny w 0.8.1. Długa idealna trajektoria ze starego testu działała.

Etap 2. Zmieniono wykrywanie ruchu powrotnego, czas tolerowanej pauzy i obsługę utraty zdarzenia puszczenia przycisku. Dodano pasek gestu, potwierdzenie „Nagroda!” i procent oceny. Po obejrzeniu pierwszego renderu skorygowano osadzenie oczu, grzywkę, kopyta oraz kadr dla rogów. Model jest nadal stylizowany. Na krawędziach łat widać miejscami schodki.

Etap 3. Zbudowano edytor i pakiet Win64 Development, sprawdzono 1964 pliki pakietu UFS. Obejrzano kadry podglądu i kontaktu w obu wersjach. EdenCalfTest przeszedł przy 30, 60 i 120 FPS w Win64 oraz przy 60 FPS w edytorze. Próby 26 i 33 dały po +34%, bez ponownego uczenia z posiłku. Sprawdzono programowo współrzędne i stan przycisku, pozostaje ocena wygody fizyczną myszą. EdenMenuTest i testy miksera przeszły. Win64 odtworzył własną próbkę testową WAV, odrzucił błędny plik i po usunięciu próbek wrócił do syntezy. [Własne efekty](Docs/Audio.md#własne-nagrania-krowy-i-smyczy-od-082) są opcjonalne. Nie dołączono nagrań z oryginalnej gry.

## 0.8.1 · Kontakt z chowańcem

Etap 1. Przed zmianami zapisano w Saved/Before081 lokalną próbę 0.8.0 przy 60 FPS. Testy Pythona 66/66. Wspólna ścieżka wejścia rozdziela gesty, kliknięcia i przytrzymanie przy karmieniu. Widok kontaktu ma oddzielną kamerę, trafienia w siatkę ciała oraz jednorazową ocenę. Wydzielono nawigację krowy, rozbudowano ruch, wygląd i syntezę dźwięków. Pierwsza kompilacja po integracji kodu użytkowego w edytorze zakończona.

Etap 2. Próba w edytorze wykazała, że dojście kursora do punktu startu zakłócało spiralę. Po korekcie testy Win64 przy 30 i 120 FPS przeszły cztery gesty i minutę czynności bez niechcianej zmiany smyczy. Sprawdzono bilans dwóch porcji przy dostępnych zapasach, w tym mniejszą drugą porcję. Po zwiększeniu zasięgu nawigacji znaleziono trasy do 54 części zabudowy. W Saved zweryfikowano 1964 pliki odtworzonego pakietu UFS. Wersja sprzed aktualizacji jest w Builds/Backup080.

Etap 3. Zbudowano ProjectEdenEditor i ProjectEden Win64 Development. Zaktualizowano pliki wykonywalne oraz pakiet UFS w istniejącym wydaniu, zachowując kontenery IoStore z niezmienioną zawartością. Uruchomienie przez Play.cmd przeszło EdenMenuTest. Pomoc pobiera numer 0.8.1 z konfiguracji. W edytorze sprawdzono render i 50 s wejścia. W Win64 przeszły próby 110 s przy 30, 60 i 120 FPS. Każda zawiera minutę pracy z zapasami i kamerą bez niezamierzonego znaku. Przy 60 FPS krowa zjadła 12 i 8 jednostek zboża. Preferencja zmieniła się raz na posiłek. Po odmowie 5 jednostek zostało w ręce.

Po oględzinach ujęcia przy drzewie rozszerzono kontrolę widoczności na boki głowy i barków. Sprawdzono ponownie widok przy drzewie, zabudowie i na stoku o nachyleniu 35%. Dla drzewa, domu, spichlerza i żłobka dodatkowe współrzędne wybrano ręcznie na kadrach i odtworzono programowo w grze. Do sprawdzenia fizyczną myszą pozostaje komfort obsługi, szczególnie przy innych czułościach. W ujęciu wioski skraj ucha bywa na krawędzi kadru. [Sterowanie, czasy i wykaz modeli](Docs/Creatures.md) oraz [wyniki pomiarów i odsłuchu](Docs/Audio.md).

Regresje EdenSupplyTest, EdenVillagerHandTest, EdenEconomyTest i EdenMenuTest zakończone powodzeniem. W testach miksera zarejestrowano kopyto, głos, gesty oraz wygaszenie wszystkich sześciu zbliżeń. Nagrania i zrzuty pozostają lokalne. Chowaniec nadal korzysta z pamięci sesji. Parametry dotyku i ruchu są strojeniem Eden, bez pomiarów rozgrywki w pierwowzorze.

## 0.8.0 · Pierwszy chowaniec

Do następnej iteracji przygotowano [prompt zmian sterowania, smyczy, kamery, wyglądu i dźwięku](Docs/Prompt-0.8.1-Chowaniec.md). Opisuje plan pracy. Poniżej pozostaje stan wydania 0.8.0.

Przy spichlerzu pierwszej osady pojawia się młoda krowa. Po wybraniu Graj wciśnij 9, aby ustawić kamerę. Pustą dłonią narysuj spiralę z wciśniętym PPM albo naciśnij L, a następnie narysuj zaokrąglone E, serce lub pionowy zygzak. [Opis sterowania i stan prac](Docs/Creatures.md) oraz [pełna lista skrótów](README.md).

Model, animacje, obroże, smycze i [sześć odgłosów](Docs/Audio.md) powstały w kodzie projektu. Wzory gestów oraz progi czasowe są przybliżone. Krowa reaguje na prowadzenie, przywiązywanie, głaskanie, karcenie i karmienie. Ocena po posiłku zmienia skłonność do przyjęcia zboża w bieżącej sesji. Brakuje nauki z obserwacji, samodzielnego szukania jedzenia, walki i trwałego zapisu. Kolejna próba powinna porównać dwie decyzje o jedzeniu przy tym samym głodzie.

Sprawdzono 66 testów Pythona, kompilację edytora i Win64 oraz rzeczywisty render obu wersji. Próba EdenCalfTest przeszła przy 60 FPS w edytorze oraz 30, 60 i 120 FPS w pakiecie. Sprawdzono m.in. mniej równe gesty, przyjęcie 12 jednostek zboża i zwolnienie smyczy po symulowanym usunięciu drzewa. W Win64 przeszły też EdenCalfAudio, EdenSupplyTest, EdenVillagerHandTest, EdenEconomyTest i EdenMenuTest. W istniejącym pakiecie podmieniono plik wykonywalny i symbole. Etap nie wymagał ponownego gotowania zasobów.

## Przygotowanie chowańców · 30 grudnia 2026

Przed pracą nad chowańcem przeczytaj [analizę, źródła i plan próby](Docs/Creatures.md). Lokalny indeks `Saved/CreatureResearch.json` odtwarza `Tools/creature_research.py`. Pierwszy proponowany test obejmuje podanie zboża, reakcję na gest i kolejny samodzielny wybór przy wyrównanym głodzie. Nadal trzeba zmierzyć gesty w grze referencyjnej i zweryfikować animację z wieloma wpływami kości.

Sprawdzono indeks w lokalnej instalacji oraz 66 testów Pythona. Zmiany dotyczą narzędzi i dokumentacji. W wersji 0.7.1 nie ma jeszcze grywalnego chowańca.

## 0.7.1 · Snopki pszenicy i cięcie drewna

Etap 1. Wydłużono ręczny zbiór do 2,4 s, zwiększono plon dłoni z 9 do 27 i porcję magazynową z 4 do 12. Limit pobierania wynosi 72. Własny model snopka, ścinanie rzędów i większe ładunki. Wydajność mieszkańców bez zmian. Balans i czasy są przybliżone.

Etap 2. Drzewo rezerwuje 2–28 jednostek miejsca. Podczas obróbki widać pień, wióry i sześć desek. Dwa zdarzenia Chop i jedno Gift z bieżącego banku. Bilans po 1,56 s. Nie potwierdzono identyczności próbek ani czasów z pierwowzorem.

Weryfikacja. 63 testy Pythona, kompilacja edytora i Win64, EdenSupplyTest w edytorze przy 60 FPS oraz w pakiecie przy 30, 60 i 120 FPS. Obejrzano kadry z obu wersji. EdenEconomyTest i EdenVillagerHandTest przeszły w Win64. W scenie audio odsunięto rozbijanie kamienia od potwierdzenia dostawy. TestAudio.ps1 Film i audio_timing.py przy 60 FPS potwierdziły oba cięcia w miksie (odchylenia 2,56 i 14,29 ms od zdarzeń). Zaktualizowano program w Builds/Windows bez ponownego gotowania zawartości.

## 0.7.0 · Zbiory i zapasy

Etap 1. Dłoń zbiera zboże, pobiera i przekazuje zapasy. Spichlerz oddziela worki od drewna. Zmiany w bilansie dłoni są odrębne od dostaw pracowników. Ochrona zarezerwowanych posiłków, pojemności i niedojrzałych pól. Wykrywanie wrzuconego drzewa w locie oraz poprawka trafienia na krawędzi trójkątów terenu.

Etap 2. Animacja ziarna i desek z materiałem M_Grove, zamykanie i otwieranie dłoni, ubywanie plonu z pola oraz podpowiedzi przy kursorze. Własne czasy interakcji i efekty z istniejących grup audio opisane w Docs/Village.md i Docs/Audio.md. Nie potwierdzono zgodności czasów ani dźwięków z materiałem porównawczym.

Etap 3. Zaliczone 63 testy Pythona, kompilacje edytora i Win64, TestVillage Logic i TestAudio Supply. W scenariuszu przy 30, 60 i 120 FPS uzyskano takie same transfery, w tym 9 jednostek z pola, pobranie 8 jednostek przy przytrzymaniu i 7 jednostek za wrzucone drzewo. Test edytora przy 60 FPS również przeszedł. Mikser odnotował 7 zdarzeń Food i 4 Wood, bez odrzuceń i ograniczania. Sprawdzono kadry pola, odkładania, wysypywania i desek. Poprzednie EXE i PDB są w Builds/Backup062. Aktualizacja dotyczy kodu, bez ponownego gotowania niezmienionych materiałów. Brak odsłuchu akustycznego.

## 0.6.2 · Sylwetki mieszkańców

Zmieniono proceduralną geometrię twarzy, włosów, szyi, ramion, dłoni, ubioru i butów. Proporcje głowy dziecka zmieniają się z wiekiem. Skorygowano przeciwległy wymach rąk i nóg, ugięcie kolan i stabilizację głowy. Zachowano reguły symulacji i trzy poziomy szczegółowości. Kopia poprzednich binariów w Builds/Backup061.

Weryfikacja 0.6.2 obejmuje 63 testy Pythona, kompilację obu wariantów, chwyt mieszkańca w UnrealEditor i Win64 oraz 1800 s symulacji w Win64. Sprawdzono kadry zbliżenia, podnoszenia i chodu z sekwencji 120 klatek. W pakiecie podmieniono EXE i PDB, bez ponownego gotowania zasobów. Brak osobnego testu ułożenia palców na każdym narzędziu.

## 0.6.1 · Profesje i polskie potwierdzenia

Etap 1. Rozpoznano cztery lokalne kwestie przydziału profesji w polskim banku Guidance. Odczyt MP2 przez dostępny lokalny FFmpeg tworzy prywatny cache PCM w Saved/RoleVoice. Manifest wskazuje oryginalny rekord i sumy kontrolne obu formatów. Zawartość źródła pozostaje niezmieniona.

Etap 2. Wspólna funkcja RoleAt rozpoznaje cel dla odłożenia i podglądu HUD. Promień dłoni pozwala wskazać koronę drzewa lub drugiego dorosłego, a powierzchnie pracy obejmują punkt źródłowy i stanowisko. Gracz może również użyć F w dłoni do specjalizacji rodzinnej. Przypisane zawody mają większą wagę w AI, zaś potrzeby, zasoby, ograniczenia rodzin i miejsca w domu nadal obowiązują. Dzieci nie uzyskują zawodów. Nowy test sprawdza cztery przydziały, głosy i dziecko przypisanej osoby.

Etap 3. Testy Pythona 63/63. Kompilacja edytora i Win64 zakończona. Odtworzono pakiet UFS i zweryfikowano 1964 pliki. Test EdenRoleTest w obu programach przeszedł cztery przydziały przez promień kursora i obsługę upuszczenia PPM. Zarejestrowano po jednym odtworzeniu każdej kwestii oraz narodziny dziecka przypisanej osoby po 30 s przy skróconej ciąży testowej (zwykła symulacja bez zmiany długości ciąży). Analiza miksu stereo 48 kHz potwierdziła korelację 0,782–0,864 i przesunięcie -16,40 do +14,54 ms; bez przesterowania, ograniczania i odrzuconych zdarzeń. TestVillage Logic i TestAudio Film przeszły. Oceniono kadry podglądu i potwierdzenia. Nie przeprowadzono odsłuchu akustycznego ani porównania z pełnym dubbingiem gry. Aktualny pakiet uruchamia Play.cmd.

## 0.6.0 · [Dźwięk pierwszej wyspy](Docs/Audio.md)

[Założenia etapu](Docs/Prompt-0.6.0-Audio.md) obejmują wyłącznie istniejące sytuacje na pierwszej wyspie. Dźwięki są odczytywane z lokalnej instalacji Complete Collection.

Etap 1. Zweryfikowano nagłówki 112 lokalnych banków SAD. Osobne banki gry zawierają reakcje na podniesienie postaci, kroki, narzędzia i zderzenia. Bank dialogowy zawiera kwestie scenariuszowe.

Etap 2. Przeskanowano 19 910 rekordów, w tym 212 pustych. Sprawdzono 29 powiązań w metadanych. Wybrano 227 wskazań na 221 różnych fragmentów nagrań w 36 grupach. Manifest lokalny zawiera jedynie wskazania do banków, a pełny indeks diagnostyczny pozostaje w Saved.

Etap 3. Zintegrowano odczyt wybranych fragmentów PCM i MS ADPCM bez zapisu banków, perspektywę, chwyt, kontakty fizyki, fazy animacji, dostawy i menu. Ukończono kompilację edytora. Zweryfikowano 1964 pliki po rozpakowaniu UFS. Poprzedni program i pakiet zachowano w Builds/Backup050.

Etap 4. Testy Pythona 60/60. Kompilacja obu programów i odsłuch miksera UE w edytorze oraz Win64. Rozróżniono wielkość liter przy odczycie RockS i Rocks. Sterowanie zegarem miksera w próbie offline skorygowało dwukrotny czas nagrania przy 60 FPS. Ograniczono nakładanie kroków przy grupie mieszkańców. Trasa 30, 60 i 120 FPS przeszła, także odrzucenie drzewa przez pełny magazyn. Bilans po 1800 s symulacji identyczny z dźwiękiem i bez.

Etap 5. Play.cmd w trybie czasu rzeczywistego, wyjście WASAPI stereo 48 kHz. Odsłuchano 30,93 s wyjścia miksera. Do siedmiu źródeł jednocześnie, bez przesterowania i odrzuconych efektów. Przeszły menu oraz uruchomienie przy braku banków. Przy wyłączonym dźwięku test odsłuchu zgodnie z oczekiwaniem sygnalizuje brak urządzenia. Przybliżenia i znane luki opisuje [dokumentacja](Docs/Audio.md).

Etap 6. Powtórzono dziesięć prób wydajności z takim samym krokiem symulacji. Dla 500 mieszkańców widać 252 osoby w obu przebiegach. P99 z dźwiękiem 10,196 ms, bez dźwięku 14,257 ms. Pojedyncze przebiegi nie wyznaczają przyspieszenia. Koszt obserwacji sceny i mieszania to odpowiednio 8,32 i 0,82 µs na klatkę.

Etap 7. Zakończono weryfikację wersji 0.6.0. Przeszły wcześniejsze próby Win64 Tour, Living, Rock, Depth, Pickup i TestVillage Logic. Sprawdzono obrazy z gry oraz logi. Manifest i oryginalne nagrania nie są śledzone przez Git. Uruchomienie przez Play.cmd korzysta z lokalnej instalacji. Muzyka i kwestie misji pozostają bez przypisania.

## 0.5.0 · Wyniki integracji

Etap 1. Sprawdzono gałąź main na 2d132fe z lokalnymi zmianami do 0.4.0. Testy przed zmianą 34/34. Osady 0 i 4 mają osobne magazyny i domy. Pozostałe cztery deklaracje są niezamieszkiwalne. Modele scenerii zachowują identyfikator wariantu dla nawigacji. Import funkcji budynków jest osobny od importu siatek.

Etap 2. Narzędzia importu 39/39. Zintegrowano dane, nawigację, czas, AI, rodziny, rezerwacje, widok mieszkańców oraz dłoń. Kompilacja ProjectEdenEditor zakończona. Odtworzono pakiet UFS i porównano 1963 wypakowane pliki z wejściem. Kopia 0.4.0 w Builds/Backup040.

Etap 3. Sprawdzono rzeczywisty render w UnrealEditor i Win64, a także 120 klatek nagrania ruchu. Przy 30, 60 i 120 Hz przebiegi dały taki sam bilans po 1800 s. Naprawiono przejmowanie poprzedniej drogi przez algorytm A*, odtwarzanie przeszkód przed inicjalizacją nawigacji, zbyt wczesne zrzuty podczas kompilacji materiałów i pominięcie scenerii na starcie. Po zawieszeniach przy wyjściu z prób D3D12 ustawiono `r.PSOPrecaching=0`. Ponownie sprawdzono 1963 pliki UFS.

Etap 4. Win64 Development, D3D12, 1920 × 1080 z RenderOffscreen, Core i5-14500, RTX 4070 SUPER i 32 GB RAM. Widok pierwszego spichlerza. Na wariant przypadło 180 klatek rozgrzewki i 2400 pomiarów. Każdy wariant przeszedł kontrolę spójności.

| Osoby | Widoczne na końcu | Średnia ms | p95 ms | p99 ms | Decyzje µs | Nawigacja µs | Animacja µs | RAM MiB |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 44 | 27 | 4,423 | 6,835 | 8,930 | 0,032 | 3,656 | 43,138 | 1206,8 |
| 55 | 27 | 4,366 | 6,836 | 8,133 | 0,078 | 3,731 | 40,921 | 1046,8 |
| 100 | 55 | 4,279 | 6,701 | 8,467 | 0,212 | 10,779 | 99,910 | 1050,4 |
| 250 | 126 | 3,592 | 5,265 | 6,675 | 0,499 | 21,579 | 158,059 | 1013,6 |
| 500 | 249 | 4,022 | 7,546 | 14,256 | 1,136 | 50,476 | 353,076 | 1054,1 |

44 to pierwsza osada, 55 to obie osady przy zwykłym starcie. Czasy CPU na klatkę są uśrednione razem z klatkami bez decyzji. Obejmują Choose bez wywołań trasy, obliczanie tras z odświeżaniem przeszkód oraz przygotowanie siatek postaci. Omijanie sąsiadów i aktualizacja potrzeb wchodzą w czas całej klatki. RAM to końcowy zbiór roboczy procesu. Wynik zależy od widoku, rozgrzania sterownika i aktualnego obciążenia. Po zimnym starcie D3D12 zgłaszał przycięcia przy tworzeniu PSO. Nie uwzględnia ich okno pomiarowe.

Po korekcie chwytu na ramieniu i wyboru kadru transportu powtórzono pomiar obu rzeczywistych populacji. Dla 44 osób uzyskano 3,540 / 5,144 / 5,877 ms, dla 55 osób 3,337 / 4,612 / 5,748 ms (średnia, p95, p99). Ponownie przeszły przebiegi Logic, Play.cmd z testem menu i 1800 s w UnrealEditor.

### Etap 5. Kontrole funkcjonalne i obraz

- 39/39 testów Pythona, w tym 5 dla osad. UBT zbudował ProjectEdenEditor i ProjectEden Win64 Development. Zaktualizowano EXE, PDB i pakiet UFS. Użyto poprzednich, niezmienionych zasobów IoStore. Nie wykonywano pełnego BuildCookRun. Kompilator MSVC był nowszy niż preferowany przez UE. Próba NullRHI zatrzymała się na asercji siatki, testy końcowe używają rzeczywistego D3D12.
- W UnrealEditor sprawdzono statyczny widok FirstIsland poza grą przez editor_check.py oraz działającą wioskę z `-game`. Przy odciętym Zen wybrano `-DDC=(InstalledEnginePak,Local)` i `-LocalDataCachePath=<projekt>/Saved/VillageDDC`. Po kompilacji materiałów sprawdzono ujęcia magazynu, pola, dziecka i transportu. Na zbliżeniu dłoni przesunięto punkt chwytu na ramię. Porównano fazy chodu na czterosekundowym nagraniu 30 Hz z pakietu Win64. Film pozostał lokalnie w Saved/VillageMotion.mp4.
- `-EdenVillageTest` przy 30, 60 i 120 Hz w Win64 oraz przy 60 Hz w edytorze dał taki sam bilans po 1800 s. W obu osadach łącznie 55 → 83 mieszkańców, 28 narodzin, 39 wejść w dorosłość, bez zgonów. W pierwszej osadzie 20 + 558 z pól + 50 z połowu − 461 zużytych porcji = 167 żywności. Drewno 30 + 108 = 138. Pauza zatrzymała zegar. Reset przywrócił stan początkowy. Dodatkowy przebieg 7200 s przy `-EdenRate=240` dał 72 narodziny, 97 wejść w dorosłość, 77 zgonów i 50 żyjących. W obu długościach prób nie odnotowano nieudanych tras ani zablokowanych prac. Są to przyspieszone przebiegi bez ingerencji w gospodarkę.
- Economy sprawdził pełny i pusty magazyn, niedostępną trasę, zniknięcie drzewa i wznowienie dostawy sześciu jednostek po przeniesieniu tragarza. Population potwierdził brak wolnych miejsc, oczekiwanie, narodziny, dziedziczenie, wejście noworodka w dorosłość oraz zwolnienie miejsca i rezerwacji po śmierci. VillagerHand sprawdził chwyt pracownika, przydział uprawy i rodziny oraz dostawę drzewa z 30 do 35 sztuk drewna z odrzuceniem ponownej dostawy.
- Play.cmd z testem menu otworzył wersję 0.5.0. Test potwierdził pauzę i wznowienie. Tour przeszedł porównanie kamery, sterowania, kolizji, dłoni i nawigacji. Living przeszedł przy 30, 60 i 120 Hz. Rock, Pickup i Depth przeszły. Test Depth rozróżnił drzewa oddalone o 28,92 m i 37,34 m od kamery.

Granice kontroli. Testy sterowania korzystają z automatycznych wejść i wskazanych pozycji docelowych. Nie rozegrano ręcznie półgodzinnej sesji ani nie sprawdzono zapisu preferencji ekranu po restarcie. Walidator porównuje dostępność i stan instancji drzew, bilanse i rezerwacje. Worki, stosy, postacie i ruch sprawdzano na wybranych kadrach. Przy tłoku możliwe jest nakładanie się postaci. Rozkład rodzin startowych i pojemności to przybliżenia. Stan świata wygasa po zamknięciu. Następny etap proponuje [plan rozwoju](ROADMAP.md).

## Archiwum 0.4.0 · Menu i pauza

Play.cmd otwiera panoramę wyspy z menu. Graj przywraca kamerę startową. Esc w grze wstrzymuje symulację, ponowne Esc ją wznawia. Ustawienia i opis sterowania są dostępne także podczas pauzy. Wyjście na pulpit wymaga potwierdzenia. Gra zapamiętuje preferencje w GameUserSettings.ini (Eden.Menu). Stan wyspy pozostaje tylko w pamięci.

Zaktualizowano EXE i symbole w lokalnym pakiecie Win64 bez ponownego gotowania zasobów. Poprzednie binaria w Builds/Backup033. Testy Pythona 34/34, EDEN_MENU PASS w edytorze i Win64, EDEN_DEPTH PASS w Win64. W ostatnim przebiegu edytora z pustym cache na pierwszych zrzutach widać materiały zastępcze do czasu zakończenia kompilacji shaderów. W Win64 tło było gotowe na wszystkich pięciu ekranach. Test menu omija zapis preferencji i zmianę trybu okna. Pozostaje ręczne sprawdzenie myszy, pełnego ekranu i odczytu ustawień po restarcie.

## Archiwum 0.3.3 · Wybór drzewa

Obwiednia służy wyłącznie do odrzucania drzew poza promieniem. Potem sprawdzamy najbliższy widoczny trójkąt na aktualnej transformacji instancji, maskę alfa z importu i przybliżony ruch wiatru według Tools/trees_wind.hlsl. Złoty pierścień przy podstawie oznacza rosnące drzewo pod kursorem. Przy dużym oddaleniu cienkie gałązki mogą odbiegać od obrazu, bo CPU używa pełnej rozdzielczości atlasu, a GPU dobiera poziom mipmapy.

Testy Pythona 34/34. Depth przeszedł w UnrealEditor -game i Win64 przy 60 Hz. Oba wskazania prowadziły do właściwego chwytu (28,92 m i 37,34 m). Obejrzano oba ujęcia w obu środowiskach. Pickup i Rock przeszły w Win64. W Builds/Windows zaktualizowano EXE, PDB i główny pakiet PAK o maskę, porównano bajtowo 1961 dotychczasowych plików. Kopia poprzednich plików w Builds/Backup032.

## Archiwum 0.3.2 · Szybki chwyt drzewa

Widok 7, jeden PPM. Dłoń zamyka się przez 0,14 s. Drzewo wychodzi pionowo i po 0,34 s podąża bezpośrednio za dłonią. Zamiast ruchu nadgarstka i kołysania pnia moment oderwania zaznaczają teksturowane korzenie, ślad na gruncie i 12 grudek ziemi. Czasy dobrano w Eden. Drugi chwyt luźnego drzewa nadal pomija wyrwanie. Podczas zamachu działa opóźnienie wspólne dla przedmiotów.

Weryfikacja 27 grudnia. Testy Pythona 33/33. Kompilacja obu celów Development. W istniejącym pakiecie Win64 zaktualizowano EXE i PDB, poprzednie są w Builds/Backup031. Pickup w edytorze i Win64 oraz Rock w Win64 przeszły przy 60 Hz. Obejrzano ujęcia chwytu. W teście kontrolnym po 0,10 s pień nadal stał, a po 0,35 s był uniesiony o 300,8 cm. Kierunek modeli postaci zapisano w ROADMAP.md.

## Archiwum 0.3.1 · Wyrywanie drzew

Widok 7 kadruje dostępne drzewo. Jeden PPM inicjuje chwyt i naprężenie pnia wokół nasady. Drugi PPM przed oderwaniem anuluje chwyt. Po 0,40 s odsłaniają się korzenie, pojawia się ślad na gruncie, spadają liście i grudki. Do 0,92 s drzewo przechodzi do swobodnego przenoszenia z tłumionym kołysaniem. Ponowny chwyt luźnego drzewa omija wyrwanie. Reset usuwa efekty i przywraca instancję. Po kontakcie z wodą nadal działa mechanizm powrotu.

Odniesienia lokalne obejmują givewood.hnd, efekt MiscUpRoot i identyfikatory MSH_T_ROOTS oraz MSH_T_ROOTS_PILE. Czasy i krzywe są autorskie. Proceduralne korzenie i ślad używają tekstury z istniejącego atlasu M_Grove, bez zmiany tekstury korony i bez modyfikacji wygenerowanych materiałów. Bryła korzeniowa jest wizualna, kolizję obsługuje kapsuła pnia. Brak dźwięku i osobnej interakcji sadzenia.

Weryfikacja 27 grudnia. Testy Pythona 33/33. Kompilacja obu celów Development, podmiana EXE i PDB w dotychczasowym pakiecie Win64, kopia poprzednich binariów w Builds/Backup030. Pickup przeszedł w UnrealEditor -game przy 60 Hz i w Win64 przy 30 oraz 120 Hz. Rock przeszedł przy 60 Hz. Obejrzano ujęcia z obu środowisk. Logi Saved/TreesPickup*.log i Saved/TreesRockGame60.log. Warto dalej ocenić ruch na żywo z kamery gracza w gęstym lesie.

## Archiwum 0.3.0 · Chwyt scenerii

Na pierwszej wyspie można podnieść 1395 drzew, 38 niskich i 64 wysokie segmenty płotu, 46 głazów oraz 11 z 16 dodatkowych skał wapiennych. Pięć największych formacji i 70 znaczników SPELLROCK pozostaje nieruchomych. Limit 10 m dla najdłuższego lokalnego wymiaru dodatkowej skały to decyzja projektowa Eden. Brak pomiaru zachowania płotów w pierwowzorze.

PPM chwyta drzewo lub segment. Kolejny PPM puszcza, zamach rzuca. Kapsuła drzewa powstaje przy pierwszym chwycie, płot ma obrócony prostopadłościan. LPM przeciąga podłoże za przedmiotem. Przy dużym oddaleniu pomijamy drobne sylwetki drzew i płotów. Backspace odtwarza układ. Brak ponownego sadzenia, zamiany na drewno i zapisu. Nietknięte drzewa nie blokują lotu.

Weryfikacja 27 grudnia. Testy Pythona 33/33. Kompilacja Development obu celów. UnrealEditor -game z -DDC-ForceMemoryCache przeszedł Pickup (Saved/PickupFinalEd.log). W Builds/Windows zaktualizowano EXE i PDB przy zachowaniu przygotowanych wcześniej zasobów. Win64 przeszedł Pickup, Rock i Tour. RMS pozycji kamery przy przeciąganiu wyniósł 0,842 m dla 375 próbek. Odstęp palca w panoramie 14 cm. Na zimnym starcie równoległych prób pierwsze zrzuty czasami powstawały przed pojawieniem się scenerii. Po powtórzeniu z wyłączonym oczekiwaniem na PSO potwierdzono wizualnie wszystkie trzy chwyty.

## Start na tym komputerze

- Katalog C:\GameDev\Projects\ProjectEden, uruchom Play.cmd. Gotowy pakiet Development to Builds/Windows/ProjectEden.exe. Zachowaj cały folder Windows.
- Edytor UE 5.9.0 otwiera ProjectEden.uproject, mapa /Game/Generated/FirstIsland. Po Play użyj 1–4, WASD, Q/E, R/F i kółka. [Sterowanie](README.md) i [odtwarzanie po sklonowaniu](Docs/Build.md).
- Dane z gry pozostają na dysku lokalnym. Oryginał, Light i zapisy nie są celami zapisu. BW-Light-Tools pozostał czysty. Kod jest niezależny od OpenBlack. Zależności i wersje podano w Docs/Formats.md oraz Docs/Build.md.

## Archiwum 0.2.6 · Widoczność dłoni

Dłoń ma widoczną siatkę rzutowaną blisko kamery oraz siatkę świata do cienia. Jednorodne przeskalowanie względem oka zachowuje położenie i rozmiar w kadrze. Oświetlenie widocznej dłoni może się różnić przez zmianę miejsca próbkowania światła.

Pakiet Win64 poprawnie pokazał dłoń przed testową bryłą. Na ujęciu kontrolnym bryła zasłoniła ją całkowicie. Normalne ujęcie startowe potwierdziło cień na piasku. Zrzuty i logi są w Saved/Milestone-0.2.6. Przeszły 33 testy Pythona, kompilacja edytora, próba Living w edytorze oraz Tour i Living przy 30, 60 i 120 Hz w Win64.

## Archiwum 0.2.5 · Dłoń i kamienie

W 1080p docelowy rozmiar oddalonej dłoni wynosi około 22–25 px. Na dwóch referencjach użytkownika pomarańczowa część zajmowała w przybliżeniu 18 × 20 px przy wysokości 879 px i 18 × 19 px przy 913 px. Porównujemy obwiednię geometrii z orientacyjną obwiednią barwy przy podobnym oddaleniu. Brak identycznych parametrów kamer.

Na ruchomym głazie stuknij PPM, aby go rozłupać, lub przytrzymaj PPM przez 0,20 s, żeby go podnieść. Zwykłe przenoszenie reaguje od razu. Opór włącza drugie przytrzymanie. Backspace przywraca scenę. Wskazówki z lokalnego InfoScript2 i przebieg throwrock.hnd pomogły rozróżnić gesty. Progi i stałe są kalibracją Eden. Testy Pythona 33/33. Kompilacja modułu edytora i próba Rock w UnrealEditor -game przeszły.

W pakiecie 1080p zmierzono dłuższy bok obwiedni 53,6 px na starcie, 22,5 px nad wioską i 23,2 px w panoramie. W 0.2.4 było to odpowiednio 174,0, 98,2 i 49,9 px. Tour potwierdził dotychczasowe wartości RMS dla 1100 próbek kamery oraz poprawne przeciąganie i zoom. Jednorazowy pomiar 1080p poza ekranem dał medianę 3,92 ms i p95 6,79 ms.

Rock w Win64 przy 60 Hz. Maksymalne odchylenie położenia kotwicy chwytu od wskaźnika na badanym odcinku wyniosło 0,005 px. Podczas szybkiego zamachu różnica osiągnęła 90,27 px. Ta próba mierzy geometrię w grze, bez opóźnień sprzętowych. Łagodne odłożenie zachowało kamień. Rzut z prędkością 24,5 m/s zakończył się podziałem po 46,29 m. Ponowny chwyt, trzy poziomy podziału, blokada czwartego poziomu i reset przeszły. Na stromiźnie, przy niskiej kamerze i przeszkodach promień może nie trafić w osiągalne położenie dla trzymanej bryły. Odłamki wykorzystują mniejsze obrócone siatki źródłowe. Nieruchome urwiska i zabawki nie podlegają podziałowi.

Sprawdzono edytor, UnrealEditor -game, pakiet Win64 i zadania Rock, Tour oraz Living (30, 60, 120 Hz). W oknie 960 × 540 stuknięcie PPM na lewym głazie samouczka utworzyło dwa toczące się odłamki, Backspace przywrócił pierwotny głaz. Przytrzymanie PPM i rzut przeszły próby automatyczne. Narzędzie do obsługi okna nie potrafi przeciągać PPM. Pliki w Saved/Milestone-0.2.5 zawierają logi, porównanie HandScale.png (góra 0.2.4, dół 0.2.5) i Split.png. Kolejną kalibrację wykonać na podstawie oceny gracza, zwłaszcza dla zamachu, przeszkód i kątów bliskich horyzontowi.

## Archiwum 0.2.4 · The Living Hand

Importer odczytuje 18 ścieżek z 60 klatkami dla 22 kości. Przeszły 33 testy Pythona. Po aktualizacji z 0.2.3 uruchom `python Tools/hand.py`, Build i Package. Zmienił się wymagany schemat lokalnego Hand.json. Materiał oraz tekstura pozostają zgodne. Algorytm ruchu kamery i krzywa skali dłoni pozostały bez zmian.

Testy edytora. Załadowano mapę FirstIsland i sprawdzono render w UnrealEditor -game. Pierwszy test wskazania przechodził mimo zbyt dużego przechyłu dłoni w spoczynku. Po obejrzeniu klatek zmieniono zgięcie palca i dodano limit 25° korekty na piasku w teście. Przebieg 60 Hz dał 7,63°, błąd RMS 0,235 px i maksymalny 2,006 px. Krzywa skali jest zgodna z wersją 0.2.3, obwiednia w pikselach zmienia się także z pozą.

Pakiet Win64 Development z 22 grudnia 2026 przeszedł Tour i Living. Dłuższy bok obwiedni dłoni przy ramieniu 26,2 / 83 / 501 / 2630 m wyniósł odpowiednio 174,0 / 98,2 / 62,8 / 49,9 px. W pięciu ujęciach palec znajdował się 6–14 cm nad podłożem. W teście lotu zmierzono zasięg 27,90 m i lądowanie. Przeciąganie zakończyło się błędem 0,044°. Obrót, pochylenie i przeciąganie według 1100 próbek HND zachowały błędy z 0.2.3. W jednym przebiegu Tour 1080p bez widocznego okna mediana wyniosła 3,36 ms, p95 6,06 ms. Nie jest to pomiar długiej rozgrywki.

| Krok symulacji | Klatki | Odchylenie palca RMS / maks. w px | Średni czas DrawHand CPU |
|---|---|---|---|
| 30 Hz | 180 | 0,082 / 0,515 | 36,15 µs |
| 60 Hz | 360 | 0,235 / 2,006 | 39,14 µs |
| 120 Hz | 720 | 0,265 / 2,560 | 40,84 µs |

Wszystkie trzy przebiegi dały 6 cm nad piaskiem, 1,5 cm przy przeciąganiu i wygaszenie przechyłu ruchowego do 0,001° po pół sekundy. Różne kroki próbkują tor w innych chwilach. Rozgrzewka trwa 30 klatek, więc zmienia też fazę ruchu palców. Pomiar projekcji pomija chwyt i powrót z kotwicy przedmiotu. Nie obejmuje opóźnienia systemowego myszy i monitora.

W oknie pakietu 960 × 540 sprawdzono przywrócenie widoku 6, PPM na kamieniu, przeniesienie przy zoomie, odłożenie, przeciągnięcie LPM o 172,4 px i obrót od prawej krawędzi. Widok 1 posłużył do sprawdzenia położenia dłoni nad zatoką i powyżej horyzontu. Narzędzie do obsługi okna nie udostępnia przeciągania z PPM, więc zamach i rzut przeszły wyłącznie próbę automatyczną. Podczas testu okna widoczny był dodatkowy wskaźnik z niebieską poświatą. W klatkach zapisanych przez silnik występuje sama dłoń.

Materiały lokalne są w Saved/Milestone-0.2.4. Before i After zawierają zrzuty, Editor zawiera obrazy z UE. Comparison.png pokazuje kolejne wersje w widoku otwarcia. Poses.png zawiera spoczynek, najazd, chwyt i przeciąganie. The-Living-Hand.mp4 to 180 klatek testu z pakietu Win64 połączonych lokalnie przez FFmpeg z imageio-ffmpeg w Saved/FilmTools. Nie jest to zapis ręcznej rozgrywki. Skrót Project Eden na pulpicie wskazuje na aktualny pakiet.

Pozostają różnice na ostrych grzbietach i przy prawej krawędzi, gdzie fragment dłoni może wychodzić z kadru. Zakresy zgięcia, czasy przejść i ruch spoczynkowy są autorską kalibracją. Do dalszej oceny potrzebne jest nagranie tych samych gestów w oryginale. Nie uruchamiano oryginalnego programu. Zachować izolację profili i zapisów.

## Archiwum 0.2.3 · Kontakt dłoni z terenem i kamera

Dłoń jest ustawiana przy trafieniu promienia. Dawny limit odległości od oka 8,5 m został usunięty. Wysokość palca w spoczynku nad terenem to 9–24 cm, podczas przeciągania zmierza do 2 cm. Wysokość trzymanego przedmiotu ustala osobna sprężyna. Ustawienia myszy są włączane, gdy istnieje kontroler gracza. Użyj Prepare po aktualizacji z poprzedniej wersji, aby zbudować materiał nadgarstka.

W katalogu Data/HandDemo oryginalnej instalacji znajdują się przebiegi ruchu z czasami, kierunkiem i położeniem kamery. Test w CameraDemo.cpp używa ich bez zapisu do katalogu gry. Mierzy odpowiedź algorytmu w UE przy zapisanych odstępach czasu i aspekcie 16:9. Zestaw służył do dopasowania, nie jest niezależnym zbiorem testowym. W zoom.hnd współrzędne wskaźnika są stałe podczas ruchu obu przycisków. Nie da się z nich odtworzyć surowych przesunięć myszy. Stały punkt odniesienia zoomu potwierdzono w nagraniu. Nie zweryfikowano czułości kółka w oryginalnej grze. Nie uruchamiano runblack.exe ze względu na brak izolacji profili i rejestru.

Testy 0.2.3 z 21 grudnia 2026. 31/31 Pythona, Assets, edytor, UnrealEditor -game i Win64 Tour przeszły. Test interaktywny przez zdarzenia okna Windows 960 × 540 potwierdził ruch palca, szybki gest LPM 172,4 px, klawisz 6, PPM na kamieniu, przenoszenie, zoom i puszczenie. Przed poprawką ten sam gest raportował 0 px. AEdenController zapisuje pozycję już przy naciśnięciu. Przy połączeniu wielu zdarzeń w klatce duży skok może użyć poprzedniej pozycji palca jako przybliżenia. Rzut sprawdzono automatycznie.

Porównanie 1100 próbek w Win64. Błąd RMS kąta wyniósł 0,797° dla obrotu oraz 0,555° dla pochylenia. Przy przeciąganiu błąd RMS położenia oka wyniósł 0,842 m. W pięciu kadrach na ziemi punkt palca był 24 cm nad gruntem. Pojedynczy przebieg 1080p miał medianę 8,46 ms i p95 10,99 ms. Wcześniejszy test dwóch jednoczesnych kopii przy niskiej liczbie klatek przekroczył czas przewidziany na lądowanie. Nie zakładać niezależności fizyki od liczby klatek przy takim obciążeniu. Logi i zrzuty pozostają w Saved/Milestone-0.2.3. Dalej sprawdzić inne stoki, krawędzie ekranu, niskie FPS i reakcję dłoni z nagraniem tej samej sekwencji w uruchomionym oryginale w izolacji.

## Archiwum 0.2.2 · Kamera i skala dłoni

Przy przeciąganiu i zoomie HandInput.cpp zapamiętuje miejsce trafienia i koryguje położenie kamery na jego płaszczyźnie. Zmiany odległości są interpolowane logarytmicznie. HandVisual.cpp korzysta z odległości do celu, głębokości względem kamery i czasu klatki. Punkt odniesienia to lokalne ilustracje porad Data/tips.bik (klatki 7, 12 i 14, licząc od zera). Różne pozy i brak danych kamery nie pozwalają wyznaczyć krzywej oryginału. Do porównania w następnej sesji pozostają czas reakcji na identyczny ruch, położenie palców przy trzymaniu obiektów różnych wielkości oraz krawędzie ekranu.

Wyniki 0.2.2 z 21 grudnia 2026. Testy Pythona 31/31. Edytor EDEN_EDITOR_READY. UnrealEditor -game i Win64 Development 1920 × 1080 przeszły Tour. Po wcześniejszym błędzie przy długiej klatce zapisu obrazu test liczy odstęp od wysłania zwolnienia PPM. W obu próbach carry=1 i released=1. Pakiet przeszedł próbę rzutu, lądowania i resetu. Po ruchu kamery o 14,898 m błąd kierunku wyniósł 0,000° w precyzji logu, po zoomie 0,008°. Wysokości rzutu dłoni w pięciu kadrach przy długościach ramienia 19,6 / 83 / 241 / 501 / 2630 m wyniosły 209 / 125 / 95 / 71 / 60 px. Przy równoczesnej pracy drugiej instancji mediana wyniosła 15,41 ms, p95 24,90 ms. Nie jest to pomiar wydajności w izolacji. Podczas ręcznego sprawdzania okna utracono fokus. Nie potwierdzono pełnej sekwencji fizycznego wejścia. Logi i obrazy zapisano w Saved/Milestone-0.2.2.

## Archiwum 0.2.1 · Model i sterowanie dłonią

Dłoń jest widoczna od startu. Po 5 kliknij głaz PPM, puść i przesuń mysz. Ponowny PPM odkłada, przytrzymanie z zamachem rzuca. LPM przeciąga teren. Tools/hand.py i Tools/hand_anim.py pobierają model neutralny, skórę i pozy. Po aktualizacji starszej kopii wykonaj Prepare, Package i Tour. Na ekranie dłoń powstaje w czasie gry.

Testy 0.2.1: 31/31, EDEN_EDITOR_READY, UnrealEditor -game i Win64 Tour z EDEN_POINTER PASS, EDEN_HAND_COLLISION PASS i EDEN_CONTROLS PASS. Do 50 obiektów dodano 3 małe skały wapienne, w tym kamień po lewej na starcie. Zrzuty i logi w Saved/Milestone-0.2.1. Test położenia kursora korzysta z kontrolera UE. Brakuje porównania czasowego z oryginałem.

## Archiwum 0.2.0 · Fizyka dłoni

- EdenHand.cpp steruje chwytem, rzutem i synchronizacją z Chaos. Scenery.cpp dodaje obwiednie wybranych przeszkód. EdenIsland.cpp włącza kolizję powierzchni lądu podczas gry. Powrót do stanu początkowego przez Backspace, bez zapisów na dysku.
- Próba ręczna w [README](README.md). HandCheck.cpp wykonuje test rozłożony na kolejne klatki w ramach Tour. Na czas kompilacji i testów używaj jednego procesu UE naraz przy małej ilości wolnej pamięci.

Testy 0.2.0 zakończone. 27/27 testów Pythona, kompilacja edytora, podgląd mapy, UnrealEditor -game oraz pakiet Win64 Development 1920 × 1080. W Tour wykryto 50 ciał i 246 obwiedni przeszkód. W próbie rzutu do przodu głaz wzniósł się o 2,21 m, wylądował i po 3 s przemieścił się o 27,25 m w poziomie. Testy obejmują kontakt z terenem, gest, reset po umieszczeniu w wodzie oraz przywrócenie transformacji. W oknie gry sprawdzono 5, przeciąganie LPM i Backspace. Brak osobnego testu uderzenia w budynek. Zrzuty HandGrip.png i HandThrow.png oraz logi są w Saved/Milestone-0.2.0.

## Archiwum 0.1.2 · Pierwsza lokacja

- Zakres obejmuje wyłącznie korektę Land1. Widok początkowy i klawisz 6 odtwarzają demonstrację Drag ze skryptu samouczka. Narzędzie Tools/land1.py wyodrębnia pozycję i cel kamery do Content/Local/Opening.json. Oba punkty znajdują się wewnątrz początkowej strefy. Usunięto lustrzane odbicie świata.
- Oryginalne 14 kafli podłoża, 16 typów drzew i 9 tekstur koron zastąpiły proceduralne odpowiedniki. Obiekty pochodzą z tego samego Land1. Po aktualizacji starszej kopii wykonaj Prepare i Package. Patrz [weryfikacja](Docs/Fidelity.md) i [drzewa](Docs/Trees.md).
- 27 testów Pythona i audyt zgodności przeszły. Pozycja, kierunek i orientacja są testowane przez EDEN_OPENING. Odtwarzamy statyczne otoczenie. Brak rodziny, rekinów i przebiegu sceny. Brak porównania z oryginalnym kadrem z tego samego momentu. Woda, światło, cienie i zakres widzenia w 16:9 są przybliżone.

Edytor i pakiet Win64 Development przeszły kontrolę. W 1920 × 1080 test startu zwrócił błąd położenia 0,0000 cm względem wektora skryptu, yaw −60,1634° i pitch −21,5518°. Ruch i kolizje przeszły test regresji. W Saved/Milestone-0.1.2 jest kadr Eden4.png i wcześniejsza próba BeforeFov.png. Oba obrazy pochodzą z Eden.

## Archiwum 0.1.1 · Wierność samouczka

- Uruchom Play.cmd, klawisz 6 wraca do celu kamery Land1. Klawisz 5 włącza próbę chwytu. Przytrzymaj LPM i przesuń punkt WASD. Backspace odtwarza układ.
- Import i testy opisuje [raport zgodności](Docs/Fidelity.md). 50 modeli obiektów, 26 kafli atlasu, 354 instancje i 1395 roślin. Usunięto losowe zagęszczanie. Domyślna geometria zachowuje przekątne. Opcja -EdenSmooth zmienia wysokości pośrednie maksymalnie o 35 cm.
- Priorytetem są dalsze elementy skryptu, porównanie perspektywy i obrotów z grą, potem fizyka chwytu. Obecny stan nie obejmuje ludzi, zwierząt, strumieni ani logiki samouczka.

### Weryfikacja 0.1.1

- 21 testów Pythona zakończonych powodzeniem. Raport Saved/Fidelity.json potwierdza zgodność 47 025 węzłów z uzupełnieniem morza, przekątnych, zalania oraz pozycji i typów drzew. Porównanie sprawdza dane wejściowe renderera.
- Edytor potwierdził liczbę instancji i dwa komponenty powierzchni. W trybie -game z -EdenSmooth zaliczono test obwiedni, chwytu i powrotu do pierwotnej transformacji. 372 736 trójkątów terenu. Na ujęciu plaży wciąż widać kanciaste krawędzie. Kamera startuje nad plażą z celem samouczka, orientacja jest przybliżona.
- Test mechaniki wywołuje funkcje C++ bez fizycznego kliknięcia LPM. Nie potwierdza całej obsługi myszy. Zastosowano animację materiału dla koron. Ocena ruchu wiatru w czasie i ręczne porównanie z klasyczną grą pozostają otwarte.

Pakiet Win64 Development zbudowano i uruchomiono w 1920 × 1080 bez prezentacji na monitorze. Pięć zrzutów, kontrole kamery, odłożenia i resetu przeszły. Na trasie 10 s zebrano 2627 próbek, mediana 2,60 ms, p95 5,63 ms, minimalny prześwit nad podłożem 2,60 m. Wynik nie gwarantuje wydajności podczas gry. Kopie logów i klatek zapisano w Saved/Milestone-0.1.1.

## Archiwum 0.1.0 · Zrealizowane etapy

1. Audyt UE, Visual Studio, SDK, Blendera, narzędzi i integracji. Przegląd Light, porównanie rewizji z GitHub. LFS zainstalowany lokalnie. Sprawdzono reguły ignorowania wyjść i zasobów.
2. Inwentaryzacja 1009 plików bez błędu odczytu metadanych. Import EDN1 z 100 bloków, 225 × 209 węzłów z uzupełnieniem morza. Krok 10 m, szczyt 166,16 m. Odczyt 40 modeli i 195 instancji, w tym 36 budynków i 2 centra osad. Atlas 22 tekstur. Zachowane 1395 punktów drzew i krzewów. Raporty Saved/Inventory.json, Terrain.json i PropsReport.json.
3. Scena składa się z dwóch komponentów powierzchni oraz 50 grup z 22 709 instancjami, licząc także proceduralnie dodaną roślinność i skały. Cztery warstwy podłoża, animowany materiał wody, niebo, chmury, słońce i mgła. Kod oraz przepływ danych w [architekturze](Docs/Architecture.md).
4. Usunięto błędy wejścia Enhanced Input, podglądu bez odświeżania i UVChannelData przy streamingu. Po ocenie zrzutów poprawiono ekspozycję, model koron, atlas budynków, rozmieszczenie głazów, widoczność przy dużej wysokości oraz granice płycizn.
5. Odtworzono import z osobnej kopii plików z indeksu Git. SHA-256 siatki, obu JSON i TGA zgodne. Po skopiowaniu skompilowanego modułu edytora ponowne wygenerowanie trzech materiałów, trzech tekstur i mapy w tej kopii przeszło poprawnie.

## Wyniki weryfikacji 0.1.0

- 14/14 testów Pythona, bez pominięć. Sprawdzono pliki źródłowe, błędne wejścia, przekątne i wysokości, dekodery, UV oraz geometrię. Dodatkowo Blender CLI sprawdził dziesięć modeli scenerii.
- Kompilacje ProjectEdenEditor i ProjectEden Win64 Development zakończone powodzeniem. UAT BuildCookRun zakończył archiwizację. Edytor otworzył FirstIsland, test Python potwierdził liczbę komponentów i zapisał kadr 1600 × 900. Sprawdzono również UnrealEditor -game. W zwykłym oknie z Play.cmd potwierdzono widok zatoki, przejście klawiszem 2 do wioski i zbliżenie kółkiem.
- Trzy uruchomienia pakietu Win64 z -RenderOffscreen -EdenTour, 1920 × 1080, D3D12, RTX 4070 SUPER. Każde zarejestrowało cztery kadry i zaliczyło test przekazania W, E, R i Page Up do kontrolera. Minimalny prześwit na trasie 2,60 m.

| Próba | Próbki | Mediana | 95. percentyl |
|---|---:|---:|---:|
| 1 | 2425 | 3,92 ms | 6,23 ms |
| 2 | 2591 | 3,54 ms | 5,73 ms |
| 3 | 2706 | 3,49 ms | 5,09 ms |

Mierzono odstęp klatek z Tick podczas dziesięciu sekund ruchu po rozgrzaniu, po wykonaniu zrzutów. Budżet 60 FPS to 16,67 ms. Pomiar nie obejmuje prezentacji na monitorze, pierwszego ładowania, długiej sesji ani symulacji mieszkańców. To nie jest profil GPU ani gwarancja stałych 60 FPS.

Dowody lokalne w Saved/Milestone-0.1.0. Eden0–3.png pochodzą z EXE, EditorView.png z edytora. Są też Final-Run1–3.log i Tests.log. W Saved/Before znajdują się wcześniejsze kadry robocze. Po kolejnym pakowaniu oceniać aktualne logi i daty obrazów.

## Otwarte zagadnienia z wersji 0.1.0

- Wizualny prototyp wyspy. Oryginalna rzadka siatka daje kanciaste brzegi i stoki. Oryginalne modele budynków zachowują niską szczegółowość. Typy drzew są uproszczone. Nie potwierdzono każdej orientacji i fundamentu względem oryginału.
- Poziom wody 1,15 m i część rozkładu materiałów to decyzje artystyczne. Brak rzek, fizyki fal, przezroczystych płotów, wiatru i kolizji z roślinnością oraz budynkami. Nie przeprowadzono osobnego testu przeciągania obu przycisków myszy.
- RAW, ANM, CBN, SAD i pozostałe formaty opisano według rozpoznanych metadanych. Nie wdrożono ich pełnego odtwarzania. Brak grywalnej kampanii, dłoni, mieszkańców i AI. Następne prace to porównanie referencji, LOD i kolizje kamery, następnie pierwsza interakcja.
