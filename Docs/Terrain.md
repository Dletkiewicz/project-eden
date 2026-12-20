# Import terenu pierwszej wyspy

Z katalogu projektu uruchom w PowerShell

```powershell
python Tools/terrain.py --root "C:\Games\Black and White Complete Collection"
python -m unittest discover -s Tools -p test_terrain.py -v
```

Ścieżka w przykładzie jest domyślna. Importer korzysta wyłącznie z biblioteki standardowej Pythona. Odczytuje `Data/Landscape/Land1.lnd`, wskazany przez `LOAD_LANDSCAPE` w `Scripts/Land1.txt`. Weryfikuje pełną sumę SHA-256 zgodną z pierwszą kolumną manifestu `Terrain/maps.sha256` w BW-Light-Tools. Inna rewizja wymaga sprawdzenia kolejności tekstur. Błąd weryfikacji pozostawia poprzedni plik wynikowy na miejscu.

## Odczyt LND

Wszystkie liczby wielobajtowe mają porządek little-endian. Nagłówek o długości 1052 bajtów zawiera licznik obejmujący pusty blok, tablicę 32 × 32 indeksów od 1 oraz liczniki i rozmiary sekcji. Zero w tablicy oznacza brak bloku. Po siedmiu miniaturach pierwszy blok Land1 zaczyna się na pozycji 460812. Wielkość miniatury w polu +16 obejmuje samo pole długości.

Każdy z 100 bloków po 2520 bajtów zaczyna się od siatki 17 × 17 rekordów po 8 bajtów. Współrzędne bloku potwierdzają wpis w tablicy i pozycję w metrach. Adres komórki względem początku bloku to `8 * (17 * x + y)`. Wysokość jest w bajcie +4. Bajt +6 zawiera indeks regionu w dolnych czterech bitach, flagi wody i brzegu oraz kierunek przekątnej w najwyższym bicie. Korzystamy z pierwszych 16 × 16 komórek. Na granicy bloków rozstrzygają dane sąsiada. W pustym obszarze i na końcowych krawędziach wysokość wynosi zero.

Krok poziomy wynosi 10 m, pionowy 0,67 m. Poziom oceanu 1,15 m dobraliśmy do obserwacji w Land1. Wszystkie 5041 próbek oznaczonych jako woda leży na poziomie 0 lub 0,67 m. Wszystkie 1470 próbek brzegu leży na 1,34 m. Pozostałe 19 089 próbek źródłowych leży wyżej. To przybliżenie płaszczyzną, bez rekonstrukcji przezroczystości oryginału.

## Kolor terenu od 0.1.2

Tools/land1.py eksportuje wszystkie 14 kafli RGB555 oraz mapę par materiałów, współczynników i przekątnych. Odczyt w shaderze wykorzystuje źródłowe Z,X na blok 160 m i interpolację barycentryczną. Suma poziomu i szumu jest liczona modulo 256. Udział drugiego kafla wynosi współczynnik podzielony przez 255. Odniesienie stanowi [shader OpenBlack](https://github.com/openblack/openblack/blob/744c0feb/assets/shaders/terrain.slang). Oświetlenie i woda pozostają w implementacji Eden.

## Materiały pomocnicze EDN1

Po blokach znajduje się 10 tablic regionów po 3076 bajtów, 14 kafli po 131074 bajty i dwie mapy jednokanałowe po 65 536 bajtów. Pozostałe 1620 bajtów pozostaje bez interpretacji. Z pierwszej mapy pobieramy szum po współrzędnych bezwzględnych modulo 256. Suma wysokości w jednostkach LND i szumu, ograniczona do 255, wybiera z tablicy regionu parę kafli i udział pierwszego. Ograniczenie eliminuje zawijanie do niskich wysokości na szczytach. Kierunek mieszania wynika z ciągłości przedziałów w tabelach Land1 i wymaga jeszcze porównania wizualnego z grą.

Klasy kafli odpowiadają sygnaturom z `BW-Light-Tools/Terrain/materials.txt`. Dla pozycji 0 i 10 brakowało wpisów. Przypisaliśmy je do trawy na podstawie barw i typu powierzchni. Wysokość i nachylenie dodatkowo zwiększają udział piasku przy brzegu i skały na urwiskach. Nie eksportujemy dawnych tekstur ani wypalonego światła.

## Układ lokalnego pliku EDN1

Plik `Content/Local/Island.bin` zajmuje 423 253 bajty. Układ jest ścisły, bez wyrównania pól. Należy zachować kolejność kanałów i interpretować je liniowo.

| Początek w bajtach | Typ | Znaczenie |
|---|---|---|
| 0 | 4 znaki ASCII | EDN1 |
| 4 | 2 × uint32 | W i H w wierzchołkach, 225 × 209 |
| 12 | 4 × float32 | Początek X, Y, krok, poziom wody w metrach |
| 28 | W × H rekordów po 8 bajtów | float32 wysokości, następnie 4 × uint8 dla trawy, ziemi, piasku i skały, suma 255 |
| 28 + 8WH | W × H bajtów | Dla pola zaczynającego się w (x,y) zero łączy (x,y) z (x+1,y+1), jeden łączy (x+1,y) z (x,y+1). Ostatni rząd i kolumna są niewykorzystywane. |

Indeks w obu tablicach to `y * W + x`. Wierzchołek (0,0) leży w (1120,1600) m. Punkt (224,208) leży w (3360,3680) m. Osiom poziomym X i Z źródła odpowiadają X i Y pliku. Pozycje obiektów ze skryptów korzystają z tych samych współrzędnych bezwzględnych. Do przejścia z metrów na centymetry UE stosujemy współczynnik 100. Jeżeli scena ma lokalny początek, ten sam wektor przesunięcia trzeba zastosować na terenie i obiektach.

## Sprawdzenie i źródła

Raport `Saved/Terrain.json` zawiera obie sumy kontrolne, liczności warstw i maksimum 166,16 m w (2390,2470). Cztery testy syntetyczne sprawdzają błędy wejścia, współrzędne, dobór kafli i sumy wag. Dwa testy integracyjne wymagają domyślnej instalacji. Odczytują siatkę ponownie przez tablicę indeksów i porównują wszystkie 47 025 wysokości, przekątnych i klasyfikacji zalania. Nie sprawdzają renderingu.

Pomiar lokalny i kod `BW-Light-Tools/Terrain/Landscape.cs` zestawiono z dokumentacją w kodzie OpenBlack, w tym [strukturami LND](https://github.com/openblack/openblack/blob/744c0febf53b128bebc82ba3782dac7be08ee3e6/components/lnd/include/LNDFile.h), [skalą i adresowaniem](https://github.com/openblack/openblack/blob/744c0febf53b128bebc82ba3782dac7be08ee3e6/src/3D/Implementations/LandIsland.cpp) i [podziałem pól](https://github.com/openblack/openblack/blob/744c0febf53b128bebc82ba3782dac7be08ee3e6/src/3D/LandBlock.cpp). Implementacja Pythona jest samodzielna. Zasady zależności opisano w [przeglądzie formatów](Formats.md).
