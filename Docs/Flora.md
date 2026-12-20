# Roślinność i skały

Z katalogu projektu uruchom `python Tools/flora.py`. Generator korzysta z biblioteki standardowej Pythona i zapisuje lokalny plik `Content/Local/Flora.json`. Każdy model ma osobne ziarno losowe zależne od nazwy. Zmiana kolejności modeli nie zmienia ich wyglądu.

Geometria powstaje proceduralnie w Project Eden. Modele nie zawierają danych z instalacji gry ani zewnętrznych bibliotek. Kolor wierzchołków symuluje zacienienie wnętrza koron i nasady pni. Rozpiętość korony, barwę ulistnienia i wysokość można zmieniać w wywołaniach `tree` w funkcji `main`.

| Model | Trójkąty | Wysokość nad podłożem |
|---|---:|---:|
| tree | 4480 | 9,63 m |
| tree2 | 4480 | 12,84 m |
| tree3 | 4480 | 8,66 m |
| palm | 560 | 10,41 m |
| shrub | 240 | 1,41 m |
| grass | 36 | 0,52 m |
| flowers | 71 | 0,76 m |
| rock | 64 | 2,08 m |
| rock2 | 64 | 0,84 m |
| rock3 | 64 | 2,88 m |
| conifer | 3977 | 10,00 m |
| conifer2 | 4337 | 10,00 m |
| pine | 3485 | 10,00 m |
| burnt | 724 | 10,00 m |

## Gatunki z Land1

Nazwy typów zweryfikowano w tabeli Info pliku `Scripts/info.dat`. W wersji 0.1.1 generator dodaje cztery modele przeznaczone dla 438 istniejących punktów skryptu. Nie losuje nowych pozycji. Dwa iglaki różnią się barwą, gęstością i wysokością najniższych gałęzi. Sosna ma wyżej osadzoną koronę i odsłonięte gałęzie. Spalone drzewo ma ciemny pień i połamane konary.

| Typ | Nazwa w danych | Model | Liczba na wyspie |
|---|---|---|---:|
| 3 | Conifer Tree | conifer | 116 |
| 4 | Conifer A Tree | conifer2 | 206 |
| 12 | Pine Tree | pine | 113 |
| 22 | Burnt Tree | burnt | 3 |

Pole skali w `Props.json` odnosi się do modelu o wysokości 10 m. Dla nowych gatunków stosuje się je wprost. Dla pozostałych siatek skala instancji wynosi `skala * 10 / maxZ`, gdzie `maxZ` jest wysokością danej siatki w metrach. Proporcje koron są interpretacją artystyczną.

## Wczytywanie

Pole `meshes` zawiera obiekty o polach `name`, `vertices` i `indices`. Wierzchołek ma postać `[x,y,z,r,g,b]`. Pozycję w metrach należy przeliczyć na centymetry UE. Oś Z biegnie do góry. Punkt 0,0,0 należy umieścić na wysokości terenu. Dolna część bryły zagłębia się w ziemi. Kolory sRGB w zakresie 0–255 wymagają konwersji do przestrzeni liniowej przy obliczaniu oświetlenia.

Każda trójka indeksów od zera wyznacza jeden trójkąt. Dla zamkniętych brył iloczyn wektorowy (B − A) × (C − A) wskazuje na zewnątrz. Liście, trawy i płatki są cienkimi powierzchniami i wymagają materiału dwustronnego. Plik opisuje tylko modele. Położenie grup roślin, skala i rotacja zależą od kodu sceny.

## Weryfikacja i ograniczenia

Przy generowaniu program sprawdza poprawność indeksów, wykorzystanie wszystkich wierzchołków, skończoność współrzędnych, zakres kolorów i pole trójkątów po zaokrągleniu. Dwa uruchomienia w Pythonie 3.13.14 dały identyczny SHA-256. Blender 5.2.5 zaimportował 10 siatek z JSON do pustej sceny testowej. Kontrola `Mesh.validate()` nie wymagała poprawek. Po obejrzeniu renderu w Cycles poszerzono kępki liści i poprawiono ciągłość łuków palmy, po czym powtórzono kontrolę i render.

Pierwszy zrzut z UE pokazał ostre trójkątne cienie na koronach. Każde drzewo liściaste składa się teraz z 10 konarów i 150 zachodzących na siebie grup liści. Parametry ich nachylenia, zasięgu, barwy i grubości określa funkcja `broadleaf`. Po zmianie powtórzono kontrolę i render w Blenderze. Porównanie SHA-256 pozostałych siedmiu modeli potwierdziło, że ich dane się nie zmieniły.

Po dodaniu czterech modeli powtórzono kontrolę geometrii i test SHA-256. W Blenderze 5.2.5 zaimportowano i wyrenderowano cztery nowe modele. Każdy z nich ma maksymalne Z równe 10 m. Nie ma poziomów szczegółowości, UV ani indywidualnych siatek kolizji. Przy niskiej kamerze zauważalne są płaskie liście palm i uproszczona kora. Koszt renderowania zależy od liczby wystąpień i sposobu grupowania w silniku.
