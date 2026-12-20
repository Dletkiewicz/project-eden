# Zgodność pierwszej wyspy

## Wybór mapy

W dostarczonej instalacji `Scripts/map.txt` wskazuje `Scripts/Land1.txt`. Skrypt ustawia numer 1, ładuje `Data/Landscape/Land1.lnd` i podaje punkt kamery (1441,56 m, 2081,76 m). Pierwsza osada to NORSE w (1865,61 m, 2641,24 m). Plik `LandT.txt` deklaruje numer 6, inną mapę, początkowy punkt (0, 0) i pierwszą osadę JAPANESE. Litera T nie jest wystarczającą przesłanką do zastąpienia pierwszej wyspy przez LandT.

## Pomiar

Po imporcie uruchom `python Tools/fidelity.py`. Opcja `--root` wskazuje katalog instalacji. Program czyta istniejące pliki Eden i oryginał, bez wywoływania konwerterów. Wynik zapisuje w `Saved/Fidelity.json`. Błąd kodu wyjścia oznacza niezgodność podstawowych danych lub błąd odczytu. Pole `land1_baseline_passed` dotyczy poniższych testów.

| Kontrola danych wejściowych sceny | Wynik po rozszerzeniu konwersji |
|---|---|
| Adresowanie przez tablicę LND | 100 bloków, 25 600 próbek z pliku i 21 425 uzupełnień na morzu |
| 47 025 wysokości zapisanych w EDN1 | Maksymalny błąd 0,00000733 m po zapisie float32 |
| Kierunki przekątnych i zalanie węzłów | 0 różnic względem flag LND |
| Pozycje XY w Props.json | 1395 drzew ze zgodnym identyfikatorem typu i 354 inne obiekty na dokładnych współrzędnych skryptu |
| Kąty poziome poza dwoma ogniskami | Maksymalna różnica poniżej 0,000005° |
| Skala obiektów poza drzewami | Maksymalna różnica 0 |
| Przesunięcie góra–dół i pochylenia w 241 wpisach CREATE_MOBILE_STATIC | Maksymalne różnice 0 m i 0 rad |

Każda pozycja może być wykorzystana tylko raz. Przy powtórzeniu współrzędnych w tej samej grupie wybieramy najmniejszą różnicę kąta. Porównanie sprawdza położenie, bez oceny modelu, wariantu, materiału ani końcowej transformacji w UE. Po zmianie współrzędnej domu, wysokości i przekątnej w kopiach w pamięci skrypt wykrył wszystkie trzy rozbieżności.

## Osie, kąty i kamera

Płaszczyzna X,Z źródła staje się X,Y w UE. `FIslandGrid::World` przelicza punkty źródła na 100 × (X − 2000, 2600 − Z, Y) w centymetrach. Rozstaw próbek wynosi 1000 cm. Jeden poziom wysokości odpowiada 67 cm. [Źródła i metoda odczytu LND](Terrain.md) opisują również przyjętą wysokość oceanu.

Obrót wokół pionowej osi Y o ujemny kąt w [OpenBlack](https://github.com/openblack/openblack/blob/744c0feb/src/ECS/Archetypes/AbodeArchetype.cpp) po zamianie osi i odwróceniu kierunku drugiej osi odpowiada ujemnemu yaw UE. Dla budynków skrypt podaje miliradiany i tysięczne części skali. Dla drzew oraz CREATE_MOBILE_STATIC używa radianów i skali jednostkowej. W [obiektach ruchomych](https://github.com/openblack/openblack/blob/744c0feb/src/ECS/Archetypes/MobileStaticArchetype.cpp) występują też inne osie obrotu oraz wysokość. W Land1 123 wpisy mają niezerowe przesunięcie pionowe, a 132 niezerowe pochylenie. Dodatkowe pola wiersza zawierają kolejno wysokość i kąty wokół osi X i Z źródła. Brak pól oznacza trzy zera. Dla ognisk znaczenie dwóch pierwszych liczb po pozycji wymaga sprawdzenia w grze.

[Implementacja poleceń OpenBlack](https://github.com/openblack/openblack/blob/744c0feb/src/LHScriptX/FeatureScriptCommands.cpp) traktuje START_CAMERA_POS jako punkt obserwowany. Przy jej założeniach odległość to 120 m, pitch −12,8571°, yaw UE w wersji 0.1.1 wynosił 112,49°. To odniesienie do rekonstrukcji, nie pomiar z kamery oryginalnego programu. Sterowanie zadań i przerywników może zmieniać widok.

### Początek nauki ruchu w 0.1.2

Wcześniejszy punkt z Land1.txt leży poza wielokątem land1begin.exc. Skrypt FollowUs uruchamia Drag. W tej rewizji LHVM 7 skrypt Drag zapisuje kamerę i cel w markerach, a następnie używa ich w demonstracji. Tools/land1.py odczytuje wektory ze sprawdzonej wersji challenge.chl bez wykonywania kodu. Test porównuje je z 39 wierzchołkami strefy startowej. Eden odtwarza kadr statyczny po ustawieniu widoku. Postaci i ruch kamery podczas przerywnika nie są odtwarzane.

W scenie 0.1.1 patrząc w kierunku rosnącego Z gry, gracz widział rosnące X po lewej. Po korekcie rośnie ono w prawo. Porównanie wykorzystuje [dane próby kamery](https://github.com/openblack/openblack/blob/744c0feb/test/camera/scenarios/DoubleClickFlyTo.json) i [konfigurację projekcji](https://github.com/openblack/openblack/blob/744c0feb/src/EngineConfig.h). Przyjęto kąt 70° poziomo przy proporcjach 4:3. Na szerszym ekranie zachowujemy kąt pionowy. Proporcje odniesienia to założenie projektu. W grze test EDEN_OPENING porównuje pozycję i kierunek z otwarciem oraz znak osi prawej.

## Granice wierności

Raport zlicza osobno polecenia poza testem. Wśród nich występuje 11 strumieni i 187 ich punktów, 55 pozycji mieszkańców, 116 zwierząt i 19 pól. Liczba wywołań nie jest liczbą widocznych obiektów. Ocena pełnej zgodności wymaga niezależnego porównania kadrów w tych samych miejscach i fazach samouczka. Zgodność punktów terenu nie gwarantuje identycznego zarysu odbić, płycizn, ścieżek, roślinności ani przebiegu misji.

Raport obejmuje również numery, odwołania do krajobrazów i punkty kamer Land2–5 oraz LandT. Przed konwersją każdej następnej mapy trzeba potwierdzić jej manifest, klasy kafli, rozmiar siatki, położenie w świecie i listę typów obiektów. Kryteria zgodności pomiarów należy wówczas uruchamiać względem jej własnego skryptu i LND.
