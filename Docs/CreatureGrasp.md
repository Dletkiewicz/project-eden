# Chwyt i oglądanie przedmiotu

[Mapa projektu](Index.md) · [Zachowania krowy](CreatureMind.md) · [Dane odniesienia](CreatureMindData.md)

Po odpięciu krowy włącz **Shift + 9**. Kiedy wybierze przedmiot, zwróć uwagę na obrót w jego stronę, przysiad, położenie dłoni pod obciążeniem i zachowanie po puszczeniu. W czasie oglądania krowa podnosi znalezisko, przechyla je w obie strony i śledzi wzrokiem. Przy biegu trzyma je niżej, blisko tułowia.

## Sprawdzone czasy

Źródłem jest lokalny `Data.zip` użytkownika. W `Data/CTR/Bcow.CBN` pierwsza sekcja `Creature` zaczyna się na pozycji 44. Wykorzystano specyfikację 27 i wersję binarną 6. Wariant podstawowy wskazuje `C_Cow_Boned.l3d`. Indeksy liczone od zera wynikają z kolejności w `Data/ctrspec27.txt`, po pominięciu numeru wersji, nagłówków grup i znacznika końca.

| Zdarzenie | Indeks | Czas klipu | Pozy w pliku |
|---|---:|---:|---:|
| Podniesienie z ziemi z czterech kierunków | 81–84 | 1527 ms | 9 |
| Odbiór z dłoni | 86 | 1333 ms | 12 |
| Rzut płaski | 91 | 3000 ms | 25 |
| Rzut wysoki | 92 | 2866 ms | 23 |
| Odrzucenie | 95 | 1633 ms | 10 |
| Jedzenie | 96 | 3666 ms | 30 |
| Odłożenie | 97 | 2000 ms | 17 |
| Oglądanie | 103 | 2766 ms | 22 |

W katalogu projektu uruchom `python -m unittest discover -s Tools -p test_creature_clips.py -v`. [Dwa testy](../Tools/test_creature_clips.py) czytają dwa wskazane pliki bez wypakowywania. Sprawdzają ich rozmiary i SHA-256. Przy braku archiwum lub innej rewizji pomijają porównanie.

Tablica od +236 w sekcji zawiera 232 pozycje i wskaźnik kolejnej tablicy. Zerowe przesunięcie pomija brakujący klip. W bazowym zestawie znaleziono 178 rekordów. Wszystkie wskazują po 48 kości. Na początku rekordu odczytano czas, pod +28 liczbę póz, pod +32 liczbę kości, pod +36 i +40 liczby kanałów obrotu oraz przesunięcia. We wszystkich rekordach odległość do następnego bloku odpowiada `44 + (4 + 12 × liczba_póz) × suma_kanałów` bajtów.

## Ruch w Eden

[FCalfGrasp](../Source/ProjectEden/CalfGrasp.h) łączy fazę ruchu ze środkiem przedmiotu. [LoadPose i Posture](../Source/ProjectEden/CalfMotion.cpp) obliczają jego położenie, skręt i przysiad. [GraspArm](../Source/ProjectEden/CalfVisual.cpp) wyznacza nadgarstki i łokcie dla obu ramion. Punkt odniesienia dla końca rzutu znajduje się 246 cm przed krową i 338 cm powyżej jej stóp. To wartości dobrane do modelu Eden.

[Sterownik czynności](../Source/ProjectEden/CalfExperiment.cpp) używa 800 ms na sięgnięcie i 727 ms na uniesienie przedmiotu. Po oglądaniu przez 2766 ms odłożenie trwa 1160 ms, po czym ramiona wracają do spoczynku przez 840 ms. Przy rzucie zamach i wypuszczenie zajmują 1720 ms, a zakończenie ruchu 1280 ms. Zmiana fazy może nastąpić dopiero w kolejnej klatce gry.

Z archiwum potwierdzono długości klipów. Czas rzeczywistej czynności w Black & White może zależeć od tempa odtwarzania i przejść między animacjami. W Eden podział klipu na sięgnięcie i podniesienie lub wypuszczenie i powrót ramion jest przybliżony. Ruchy stawów, unoszenie przedmiotu i mimika powstają proceduralnie. Odczyt nagłówków nie weryfikuje powiązań kości ze skórą ani klatek animacji oryginalnego modelu. Tabela obejmuje też klipy porównawcze spoza bieżącego zestawu akcji krowy.

## Stan odczytu modelu

W dostarczonym `Data/CreatureMesh/C_Cow_Boned.l3d` znaleziono szkielet z 48 kośćmi, 3 części siatki, 1085 wierzchołków, 964 trójkąty oraz 351 rekordów przypisań mieszanych. Identyfikatory trzech osadzonych tekstur pasują do materiałów tych części. Dalsza weryfikacja wymaga sprawdzenia pozycji kopyt, nadgarstków i tułowia w pozie stojącej przed przystąpieniem do odtwarzania ruchu. Bezpośrednie użycie kolejności obrotów z [animacji dłoni](../Tools/hand_anim.py) w próbie stojącej krowy dało asymetrycznie uniesione nadgarstki i kopyta ponad podłożem. Zgodność liczby kości nie rozstrzyga kwestii transformacji.
