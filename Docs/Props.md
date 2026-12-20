# Obiekty pierwszej wyspy

Z katalogu projektu uruchom `python Tools/props.py`. Opcja `--game` pozwala wskazać inny katalog główny tej samej wersji Complete Collection. Wymagany jest tylko Python ze standardową biblioteką. Skrypt odczytuje `Data/AllMeshes.g3d`, `Data/AllMeshes.h`, `Scripts/info.dat` oraz `Scripts/Land1.txt`. Nie uruchamia skryptu mapy.

Wynikiem jest lokalny `Content/Local/Props.json`, atlas `Saved/Buildings.tga` i zestawienie poleceń `CREATE_*` w `Saved/PropsReport.json`. Te trzy pliki zostają poza Git. Modele, dane sceny i zawierające je buildy są przeznaczone do użytku lokalnego.

## Zakres sprawdzony na lokalnych danych

| Polecenie | Wynik |
|---|---|
| CREATE_ABODE | 36 budynków |
| CREATE_TOWN_CENTRE | 2 centra osad |
| CREATE_NEW_FEATURE | 18 elementów scenerii, w tym filary skalne i posągi |
| CREATE_MOBILE_STATIC | 241 obiektów, w tym 102 płoty z przybliżonym wycięciem sylwetki według maski alfa |
| CREATE_MOBILEOBJECT | 51 przedmiotów, w tym 4 beczki i 47 grzybów |
| CREATE_ANIMATED_STATIC | 4 obiekty w pozie bazowej, w tym brama nordycka, postument i dwa wejścia |
| CREATE_BONFIRE | 2 paleniska bez symulacji ognia |
| CREATE_NEW_TREE | 1395 punktów dla zastępczej roślinności, w tym krzewy |

Po podziale powierzchni i dodaniu fundamentów 50 siatek zawiera 97 049 trójkątów. W 354 instancjach daje to 344 465 trójkątów przed uwzględnieniem roślinności. Rozmieszczenie można sprawdzić w osadzie nordyckiej przy (1805, 2691) oraz azteckiej przy (2420, 2546).

## Umowa z rendererem

- `meshes` zawiera nazwę z AllMeshes.h, `vertices` w układzie [X, Y, Z, R, G, B, U, V] i płaską tablicę `indices`. Fundamenty mają tylko sześć pierwszych pól. Pozycje są w metrach, Z w górę, składowe koloru w sRGB od 0 do 255. Iloczyn wektorowy krawędzi wskazuje na zewnątrz zgodnie z konwencją źródłową po zamianie osi Y i Z oraz odwróceniu kolejności dwóch indeksów.
- `Buildings.tga` ma 2048 × 2048 pikseli i 24 bity na piksel. Punkt (0, 0) jest w lewym górnym rogu, V rośnie w dół. Importer składa 26 obrazów źródłowych w rzędach po sześć, w kolejności podanej w polu `atlasSlots` raportu. Każdy zajmuje 256 × 256 pikseli oraz po 32 piksele powtarzanego marginesu po każdej stronie. Dzięki temu drobne przekroczenia granic oryginalnego UV mieszczą się w obrębie właściwego kafelka. Gotowe UV są w zakresie 0–1. Bardzo niskie poziomy mip mogą mieszać sąsiednie kafelki.
- `instances` ma wpisy [indeks siatki, X, Y, kąt w stopniach, skala]. Położenie podano w absolutnych współrzędnych mapy. Pivot należy umieścić na wysokości terenu. Nie przesuwać obiektu o minimum Z. Pod dolnymi krawędziami ścian dodano pasy fundamentów do –2,5 m, by ukryć prześwit na stokach. Na stromych zboczach nadal może wystąpić przecinanie bryły z gruntem.
- `trees` zawiera [X, Y, kąt w stopniach, skala dla zamiennika o wysokości 10 m]. Wysokość pochodzi z pionowego zasięgu szczegółowej siatki źródłowej i pierwszego współczynnika skali z mapy. `treeTypes` zachowuje równoległą tablicę typów, m.in. 3, 4 i 12 dla drzew iglastych, 8–11 dla palm, 13–15 dla krzewów, 22 dla spalonych drzew.

## Ustalenia dotyczące formatów

Wykorzystano wiedzę o strukturze archiwum z `BW-Light-Tools/People/Villagers.cs` i atlasach z `People/Wardrobe.cs`. Układ tabel odczytano z lokalnych danych. Numerację obiektów ruchomych zestawiono z [OpenBlack Enums.h](https://github.com/openblack/openblack/blob/master/src/Enums.h) na licencji GPL-3.0. Konwerter jest niezależny, nie zawiera kodu OpenBlack ani nie wymaga jego bibliotek.

- G3D i badany plik DAT są paczkami LiOnHeAd z 32-bajtową nazwą i rozmiarem sekcji uint32 little-endian. W sekcji MESHES katalog MKJC zawiera 626 odnośników do L3D0.
- Import obejmuje statyczne części o flagach `0xe0000800`. Pomija m.in. bryły kolizji, warstwy cieni, dodatkowe warianty i animacje. Wierzchołek zawiera 8 liczb float32, kolejno pozycję, UV i normalną. Indeksy są uint16. Atlas 256 × 256 odpowiada szesnastkowej nazwie sekcji. Dekoder czyta bazowy poziom DXT1 lub DXT3. Do TGA trafiają kanały RGB bez maski przezroczystości. Niezależnie od atlasu w wierzchołkach przechowywane są kolory zastępcze uśredniane z dziewięciu próbek. Dwukrotny podział trójkątów budynków i filarów poprawia rozdzielczość tych kolorów.
- W sekcji Info pliku DAT punktem odniesienia jest pole nazwy. Dla budynków odstęp rekordów wynosi 440 bajtów, identyfikator siatki leży pod +324. Dla CREATE_MOBILE_STATIC odpowiednio 284 i +264, dla CREATE_MOBILEOBJECT 260 i +240, dla drzew 302 i +232. Elementy scenerii wyszukiwane są po nazwie z identyfikatorem pod +264. Są to ustalenia dla badanej wersji. Inne wydania wymagają weryfikacji.
- Kąty budowli i elementów scenerii przeliczane są z miliradianów, ich skale z tysięcznych. Dla drzew i ruchomych obiektów statycznych wartości mapy są już w radianach i skali jednostkowej. Współrzędne poziome są zachowane bez zaokrąglania. Dla 241 poleceń CREATE_MOBILE_STATIC wpis instancji ma po pierwszych pięciu polach jeszcze trzy wartości [przesunięcie pionowe w metrach, obrót wokół źródłowej osi X w radianach, obrót wokół źródłowej osi Z w radianach]. Pozostałe 113 wpisów ma po pięć pól. Dokładność wszystkich orientacji nie została porównana z oryginalnym rendererem.

## Uzupełnienia w 0.1.1

- W sześciu wariantach domów nordyckich (14 instancji) wzdłuż dolnych krawędzi bocznych ścian dodano modelowany kamienny cokół z fazowaną górą. To współczesny detal projektu o wysokości 22 cm nad podstawą. Zachowano pierwotne wierzchołki, UV i wysokość bryły. Nowe kamienie są barwione wierzchołkowo. Nie zmieniono atlasu.

- Współrzędne XY wszystkich 354 zaimportowanych instancji i 1395 punktów roślinności są zgodne z poleceniami Land1. Dotyczy to danych po konwersji. Widoczność, wysokość i ewentualne filtrowanie instancji zależą od renderera. Wciąż pomijamy m.in. latarnie (wpisy 7 i 59 w info.dat wskazują pustą siatkę 409), martwe drzewa i garnki.
- Trzy modele o flagach `0xe0000801` mają sztywne grupy wierzchołków. Dla każdej grupy importer nakłada transformację kości i jej rodziców aż do korzenia. Daje to statyczną pozę z L3D bez odtwarzania klipów ANM. Nie obsługujemy wag mieszanych.
- Oryginalne dwustronne płoty podzielono czterokrotnie, po czym odrzucono trójkąty z alfą poniżej 128 w środku ciężkości. To przybliżenie kształtu desek nadal może zostawiać poszarpane krawędzie. TGA pozostaje 24-bitowy.

## Weryfikacja

`python -m unittest discover -s Tools -p test_props.py -v` uruchamia dwanaście testów. Cztery niezależne od instalacji sprawdzają oba dekodery bloków, uszkodzone paczki i podział krawędzi. Osiem testów integracyjnych korzysta z lokalnych danych i sprawdza nachylenie oraz położenie głazu, liczebność, zgodność współrzędnych XY z mapą, wymiary bramy w pozie bazowej, rozmieszczenie cokołów, zakres indeksów i kolorów, brak zdegenerowanych trójkątów, zbiorczy znak orientacji siatek, mapowanie UV, nagłówek TGA oraz próbki każdego kafelka i jego marginesów. Znak nie stanowi dowodu, że każdy trójkąt jest poprawny ani że siatka jest zamknięta. Testy integracyjne zostaną pominięte bez gry w domyślnym katalogu.
