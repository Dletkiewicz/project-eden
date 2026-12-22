# Dane gry i zakres obsługi

Uruchom `python Tools/inventory.py` z katalogu projektu. Opcja `--root` wskazuje inną instalację. Narzędzie korzysta z Pythona 3.12 lub nowszego, odczytuje nagłówki i zapisuje lokalny raport `Saved/Inventory.json`. Nie uruchamia skryptów gry. Liczy pliki w Data, Audio i Scripts oraz pary MAP i THM w Online Maps. Omija profile, CreatureMind, zapisy, odsyłacze i rozszerzenie Creature Isle.

W badanej instalacji raport objął 1009 plików. Pole `support` wskazuje zastosowanie pliku w konwerterach. Rozpoznanie nagłówka pozostawia status `unsupported`, jeśli gra nie korzysta jeszcze z zawartości. Brak błędów inwentaryzacji oznacza pomyślny odczyt wybranych metadanych. Wynik konwersji należy sprawdzić osobno w `Saved/Terrain.json` i `Saved/PropsReport.json`.

## Pierwsza wyspa

| Zasób | Ustalenie i zakres |
|---|---|
| 9 LND | Konwersja jednej zweryfikowanej rewizji Land1. [Geometria, warstwy i EDN1](Terrain.md). |
| 1 G3D, 228 osobnych L3D | AllMeshes.g3d ma 222 sekcje, w tym INFO i MESHES. Wszystkie osobne L3D mają sygnaturę L3D0. Importer obiektów używa wybranych siatek osadzonych w archiwum oraz nazw z AllMeshes.h. Dłoń gracza korzysta z osobnego modelu i szkieletu. |
| 2 DAT | W Scripts/info.dat sekcja Info ma 582 022 bajty. Konwerter wiąże rekordy obiektów ze skryptu z siatkami. BW-Light-Tools/Learning/build.ps1 rozpoznaje w tej rewizji również tabele nauki. Eden ich nie zmienia. Plik w Scripts/Dance ma inny układ. |
| 9 skryptów map TXT | Sześć skryptów Land i trzy Playgrounds zawierają odwołania do LND. W Land1 zliczono 2342 wiersze przypominające wywołania. Konwerter pozycji odczytuje wybrane budynki, obiekty statyczne, elementy otoczenia i drzewa. Nie symuluje tych poleceń. |

## Dłoń gracza

Tools/hand.py odczytuje Data/CreatureMesh/Hand_Boned_Base2.l3d (141 wierzchołków, 169 trójkątów, 22 kości) i Data/hand.raw (64 × 64 RGB). Tools/hand_anim.py odczytuje 18 ścieżek z Data/CTR/hh.HBN z wykorzystaniem hndspec5.txt. Procedura dotyczy rozpoznanej wersji danych. Własna interpretacja obrotów i interpolacja wybranych póz nie gwarantują zgodności czasowej z animacją gry. Wyniki lokalne to Content/Local/Hand.json i Saved/Hand.tga.

W 0.2.4 pole `rig` zawiera rodziców kości, lokalne wierzchołki z jednym indeksem kości oraz 60 klatek w `clips`. Każdy klucz to [qx, qy, qz, qw, tx, ty, tz]. Zmiana znaku lokalnej osi X kompensuje odbicie bazy korzenia. Kolejne kwaterniony leżą na tej samej półkuli. Test porównuje wynik z bezpośrednim zastosowaniem macierzy dla wszystkich 8460 pozycji wierzchołków. To sprawdzenie konwersji przy przyjętej interpretacji danych.

Nagłówek klipu zawiera długość, którą interpretujemy jako milisekundy. Przyjmujemy równe odstępy między próbkami. `sourceRoot` zachowuje oryginalną ścieżkę nadgarstka do analizy. Korzeń używany w grze ma stałą bazę. Puste odnośniki kierunkowe pomijamy. Do migracji lokalnego pliku z 0.2.3 użyj `python Tools/hand.py` przed pakowaniem.

## Pokazy samouczka HND

CameraDemo.cpp czyta lokalne Data/HandDemo wyłącznie w trybie testowym. W rozpoznanej wersji rekord ma 124 bajty. Odczytujemy typ zdarzenia na pozycji 0, dwie współrzędne względne od bajtu 52, położenie oka i celu od 60 i 72 oraz znacznik czasu od 96. Dane są little-endian. Zdarzenie 1 rozpoczyna przeciąganie, 2 je kończy. W rekordzie naciśnięcia współrzędne mogą nadal pochodzić z poprzedniego kliknięcia. Przyjmujemy pozycję z następnej próbki. Kierunek i położenie po pierwszej klatce każdego gestu służą wyłącznie do pomiaru różnic. Pozostałe pola nie są potrzebne do tego porównania.

## Metadane do kolejnych etapów

Wariant kontenera `LiOnHeAd` spotykany w G3D, SAD, CBN, info.dat i AllAnims.anm ma ośmiobajtową sygnaturę, po której następują sekcje. Każdy nagłówek sekcji mieści 32 bajty nazwy i czterobajtowy rozmiar danych little-endian. Czytnik kontroluje granice i przechodzi do następnego nagłówka bez wczytywania całego banku audio. Sama sygnatura nie wystarcza do rozpoznania układu, np. THM ma inny nagłówek.

| Zasób | Ustalenie lokalne | Następna weryfikacja |
|---|---|---|
| 177 RAW | 71 plików po 196 608 bajtów i 70 po 65 536 pasuje do RGB i masek 256 × 256. S_IceEnvMapGrey.raw nie pasuje do kwadratu o 1 ani 3 kanałach. | Sprawdzić pary po nazwach i rozmiarach, kierunek osi i interpretację kanałów. Rozmiar daje tylko hipotezę. |
| 13 ANM | 12 oddzielnych nagłówków po 84 bajty wskazuje łącznie 604 klatki. AllAnims.anm ma 441 sekcji Julien i sekcję Body. | Potwierdzić przypisanie do kości, jednostkę czasu i układ macierzy. Pole +64 w 12 próbkach jest równe liczbie bajtów pliku. |
| 17 CBN | Każdy zawiera sekcję Creature. Wersja specyfikacji 27 i wersja binarna 6. Dla każdej nazwy bazowej znaleziono L3D w Data/CreatureMesh i plik ctrspec27.txt. | Sprawdzić zgodność topologii wariantów i kolejność klatek. Samo znalezienie pliku nie potwierdza zgodności szkieletu. |
| 112 SAD | 98 banków ma trzy sekcje, 14 ma sześć. Występują tabele próbek i dane fal. | Ustalić kodeki i sprawdzić zakresy próbek przed próbą odsłuchu. |
| 3 MAP | Dwie długości uint32 określają kolejno tekst skryptu i krajobraz. Dla każdej mapy porównanie bajtów części krajobrazowej z odpowiednim plikiem Multi_Player wypadło identycznie. | Przetestować powiązania z obiektami. |
| 1 CHL | Scripts/Quests/challenge.chl ma sygnaturę LHVM i wersję 7. | Rozpoznać odwołania do zdarzeń i celów zadań. |
| 11 FOT, 9 EXC, 2 LHW | EXC zawierają sekcje cameraexc. Pliki country.lhw i weatherinfo.lhw różnią się układem, pierwszy jest tekstowy. | Sprawdzić drogi, ograniczenia kamery i dane pogodowe niezależnie od rozszerzeń. |

## Źródła i granice integracji

Wykorzystano pomiary z lokalnej instalacji oraz opis pól w BW-Light-Tools 0.4.0. Dodatkowe punkty odniesienia to [opis rozdzielnych kanałów RAW na BaW Site](https://www.bawsite.com/ourfiles.html) i publiczne definicje OpenBlack z rewizji `744c0feb` dla [archiwów](https://github.com/openblack/openblack/blob/744c0feb/components/pack/include/PackFile.h), [L3D](https://github.com/openblack/openblack/blob/744c0feb/components/l3d/include/L3DFile.h), [ANM](https://github.com/openblack/openblack/blob/744c0feb/components/anm/include/ANMFile.h), [CBN](https://github.com/openblack/openblack/blob/744c0feb/components/morph/include/MorphFile.h), [parametrów](https://github.com/openblack/openblack/blob/744c0feb/src/InfoConstants.h), [FOT](https://github.com/openblack/openblack/blob/744c0feb/src/Serializer/FotFile.cpp) i [skryptów](https://github.com/openblack/openblack/tree/744c0feb/components/ScriptLibrary).

[OpenBlack](https://github.com/openblack/openblack#license) udostępnia kod na GPLv3. [Licencja Unreal Engine, sekcja 6](https://www.unrealengine.com/eula/unrealengine) zabrania połączeń narzucających technologii Epic inne warunki licencji. Dlatego nie integrujemy implementacji GPLv3 z modułem UE. W Eden OpenBlack służy wyłącznie jako źródło informacji o formatach. Projekt nie zawiera jego kodu ani bibliotek. Uprawnienia do danych oryginalnej gry stanowią odrębną kwestię. Dane wejściowe, wyniki konwersji i buildy zawierające dane gry pozostają lokalne.

## Gesty dłoni w 0.2.5

Lokalne Scripts/InfoScript2.txt rozróżnia stuknięcie, krótkie przytrzymanie do chwytu i ponowne przytrzymanie do rzutu. Jako wskazówki służą m.in. HELP_TEXT_TOTD_08 oraz HELP_TEXT_JUST_IN_CASE_32. Nagranie Data/HandDemo/throwrock.hnd wykorzystano orientacyjnie do oceny czasu rozpoczęcia chwytu. Nie dostarcza surowego ruchu myszy do kalibracji oporu zamachu. Żaden z tych plików nie jest potrzebny w pakiecie gry.
