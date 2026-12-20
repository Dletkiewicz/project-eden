# Obiekty pierwszej wyspy

Z katalogu projektu uruchom `python Tools/props.py`. Opcja `--game` pozwala wskazać inny katalog główny tej samej wersji Complete Collection. Wymagany jest tylko Python ze standardową biblioteką. Skrypt odczytuje `Data/AllMeshes.g3d`, `Data/AllMeshes.h`, `Scripts/info.dat` oraz `Scripts/Land1.txt`. Nie uruchamia skryptu mapy.

Wynikiem jest lokalny `Content/Local/Props.json`, atlas `Saved/Buildings.tga` i zestawienie poleceń `CREATE_*` w `Saved/PropsReport.json`. Te trzy pliki zostają poza Git. Modele, dane sceny i zawierające je buildy są przeznaczone do użytku lokalnego.

## Zakres sprawdzony na lokalnych danych

| Polecenie | Wynik |
|---|---|
| CREATE_ABODE | 36 budynków |
| CREATE_TOWN_CENTRE | 2 centra osad |
| CREATE_NEW_FEATURE | 18 elementów scenerii, w tym filary skalne i posągi |
| CREATE_MOBILE_STATIC | 139 obiektów statycznych, m.in. głazy i totemy. Pominięto 102 płoty wymagające maski przezroczystości |
| CREATE_NEW_TREE | 1395 punktów dla zastępczej roślinności, w tym krzewy |

Po podziale powierzchni i dodaniu fundamentów 40 siatek zawiera 76 916 trójkątów. W 195 instancjach daje to 121 200 trójkątów przed uwzględnieniem roślinności. Rozmieszczenie można sprawdzić w osadzie nordyckiej przy (1805, 2691) oraz azteckiej przy (2420, 2546).

## Umowa z rendererem

- `meshes` zawiera nazwę z AllMeshes.h, `vertices` w układzie [X, Y, Z, R, G, B, U, V] i płaską tablicę `indices`. Fundamenty mają tylko sześć pierwszych pól. Pozycje są w metrach, Z w górę, składowe koloru w sRGB od 0 do 255. Iloczyn wektorowy krawędzi wskazuje na zewnątrz zgodnie z konwencją źródłową po zamianie osi Y i Z oraz odwróceniu kolejności dwóch indeksów.
- `Buildings.tga` ma 2048 × 2048 pikseli i 24 bity na piksel. Punkt (0, 0) jest w lewym górnym rogu, V rośnie w dół. Importer składa 22 obrazy źródłowe w rzędach po sześć, w kolejności podanej w polu `atlasSlots` raportu. Każdy zajmuje 256 × 256 pikseli oraz po 32 piksele powtarzanego marginesu po każdej stronie. Dzięki temu drobne przekroczenia granic oryginalnego UV mieszczą się w obrębie właściwego kafelka. Gotowe UV są w zakresie 0–1. Bardzo niskie poziomy mip mogą mieszać sąsiednie kafelki.
- `instances` ma wpisy [indeks siatki, X, Y, kąt w stopniach, skala]. Położenie podano w absolutnych współrzędnych mapy. Pivot należy umieścić na wysokości terenu. Nie przesuwać obiektu o minimum Z. Pod dolnymi krawędziami ścian dodano pasy fundamentów do –2,5 m, by ukryć prześwit na stokach. Na stromych zboczach nadal może wystąpić przecinanie bryły z gruntem.
- `trees` zawiera [X, Y, kąt w stopniach, skala dla zamiennika o wysokości 10 m]. Wysokość pochodzi z pionowego zasięgu szczegółowej siatki źródłowej i pierwszego współczynnika skali z mapy. `treeTypes` zachowuje równoległą tablicę typów, m.in. 3, 4 i 12 dla drzew iglastych, 8–11 dla palm, 13–15 dla krzewów, 22 dla spalonych drzew.

## Ustalenia dotyczące formatów

Wykorzystano wiedzę o strukturze archiwum z `BW-Light-Tools/People/Villagers.cs` i atlasach z `People/Wardrobe.cs`. Układ tabel odczytano z lokalnych danych. Numerację obiektów ruchomych zestawiono z [OpenBlack Enums.h](https://github.com/openblack/openblack/blob/master/src/Enums.h) na licencji GPL-3.0. Konwerter jest niezależny, nie zawiera kodu OpenBlack ani nie wymaga jego bibliotek.

- G3D i badany plik DAT są paczkami LiOnHeAd z 32-bajtową nazwą i rozmiarem sekcji uint32 little-endian. W sekcji MESHES katalog MKJC zawiera 626 odnośników do L3D0.
- Import obejmuje statyczne części o flagach `0xe0000800`. Pomija m.in. bryły kolizji, warstwy cieni, dodatkowe warianty i animacje. Wierzchołek zawiera 8 liczb float32, kolejno pozycję, UV i normalną. Indeksy są uint16. Atlas 256 × 256 odpowiada szesnastkowej nazwie sekcji. Dekoder czyta bazowy poziom DXT1 lub DXT3. Do TGA trafiają kanały RGB bez maski przezroczystości. Niezależnie od atlasu w wierzchołkach przechowywane są kolory zastępcze uśredniane z dziewięciu próbek. Dwukrotny podział trójkątów budynków i filarów poprawia rozdzielczość tych kolorów.
- W sekcji Info pliku DAT punktem odniesienia jest pole nazwy. Dla budynków odstęp rekordów wynosi 440 bajtów, identyfikator siatki leży pod +324. Dla obiektów ruchomych odpowiednio 284 i +264, dla drzew 302 i +232. Elementy scenerii wyszukiwane są po nazwie z identyfikatorem pod +264. Są to ustalenia dla badanej wersji. Inne wydania wymagają weryfikacji.
- Kąty budowli i elementów scenerii przeliczane są z miliradianów, ich skale z tysięcznych. Dla drzew i ruchomych obiektów statycznych wartości mapy są już w radianach i skali jednostkowej. Współrzędne poziome są zachowane bez zaokrąglania. Format instancji pomija pionowe przesunięcie oraz dwa pozostałe kąty nachylenia głazów. Dokładność wszystkich orientacji nie została porównana z oryginalnym rendererem.

## Weryfikacja

`python -m unittest discover -s Tools -p test_props.py -v` uruchamia osiem testów. Cztery niezależne od instalacji sprawdzają oba dekodery bloków, uszkodzone paczki i podział krawędzi. Cztery testy integracyjne korzystają z lokalnych danych i sprawdzają liczebność, pierwszą pozycję, zakres indeksów i kolorów, brak zdegenerowanych trójkątów, zbiorczy znak orientacji siatek, mapowanie UV, nagłówek TGA oraz próbki każdego kafelka i jego marginesów. Znak nie stanowi dowodu, że każdy trójkąt jest poprawny ani że siatka jest zamknięta. Testy integracyjne zostaną pominięte bez gry w domyślnym katalogu.
