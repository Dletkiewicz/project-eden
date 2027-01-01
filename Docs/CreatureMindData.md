# Decyzje i uwaga krowy w Black & White

Krowa może rozglądać się, badać obiekt albo wyruszyć na wycieczkę. Każde z tych zachowań ma osobną potrzebę i zestaw akcji. Poniżej są dane odniesienia do strojenia AI. Zachowanie w Eden opisują [decyzje bez smyczy](CreatureMind.md) i [nauka cudów](CreatureLearning.md).

## Podstawka Complete Collection PL

Odczyt z `Scripts/info.dat` dla krowy (gatunek 1). Pokazano pierwsze źródło każdej potrzeby. **Start** oznacza początkową siłę bodźca. **Cykl** wyznacza tempo narastania potrzeby pod wpływem bodźców. Nie wyznacza odstępu między czynnościami. Zapisany umysł może mieć inne wartości.

| Potrzeba | ID / źródło | Start | Próg | Cykl (s) | Maksimum potrzeby | Przykładowe akcje i ID |
|---|---|---:|---:|---:|---:|---|
| Rozglądanie się | 38 / 59 | 1 | 0,34 | 5 | 0,5 | Świątynia 190, góry 191, morze 192, słońce 193, księżyc 194 |
| Ciekawość | 6 / 20 | 1 | 0,5 | 5 | 0,3 | Obserwacja 20, podążanie 79, podniesienie 10 |
| Wędrówka | 10 / 28 | 1 | 0,5 | 60 | 0,3 | Wieś 77, wybrzeże 76, wzgórze 25 lub 27 |
| Kontakt z graczem | 9 / 27 | 0 | 0,5 | 1 | 0,99 | Spojrzenie na dłoń 8, dojście do niej 89, pomachanie 90 |
| Pobyt w domu | 35 / 56 | 0 | 0,5 | 5 | 0,4 | Kręcenie się po okolicy 165, spojrzenie na świątynię 190 |
| Głód z niedoboru energii | 4 / 14 | 0 | 0,4 | 20 | 2 | Zjedzenie ze stosu 158 lub ze spichlerza 65 |
| Senność z wyczerpania | 8 / 22 | 0 | 0,4 | 2 | 2 | Sen w domu 17 lub na miejscu 313 |
| Odpoczynek | 23 / 44 | 1 | 0,5 | 40 | 0,5 | Siadanie 81, bezczynność 161, plaża 218 |

### Jak sprawdzić liczby

Uruchom z katalogu projektu `python -m unittest discover -s Tools -p test_creature_mind.py -v`. [Test odczytu](../Tools/test_creature_mind.py) sprawdza osiem wierszy powyżej, współczynnik odległości dla ciekawości, parametry ruchu i fazy naśladowania. Przy braku lokalnego `Scripts/info.dat` albo innej sumie SHA-256 otrzymasz `skipped`. Test nie wymaga archiwum kodu.

Sprawdź sumę [wydania PL](BeliefInfo.md) i układ przez [`belief_audit.layout`](../Tools/belief_audit.py). Adresy liczymy w bajtach od początku pliku. Dla potrzeby `d` początek wiersza to `412580 + 432 × d`. Pierwszych osiem u32 to źródła (61 oznacza puste miejsce). Maksimum jest pod +60, współczynnik odległości pod +88. Cykl krowy odczytasz pod `65740 + 68 × d + 4`. Start i próg źródła `s` są pod `438888 + 68 × s + 4` i `443036 + 68 × s + 4`. Parametry to f32 little-endian. Listy akcji zaczynają się pod `394540 + 120 × d`. Rekord akcji `a` znajdziesz pod `310572 + 256 × a`. Rekonstrukcja 1.00 używa wierszy 252 B.

W sekcji `mimic` [audytu krowy](../Tools/creature_research.py) wiersze 1 i 3 dotyczą jedzenia, a 42 leczenia. Trzy pola u32 pod +164, +168 i +172 wskazują potrzebę, limit akcji w fazie i obecność fazy po naśladowaniu. Wszystkie trzy wpisy łączą zauważenie pokazu (akcja 242) ze współczuciem (potrzeba 1) i mają ostatnią fazę. Limit wynosi 1 dla jedzenia i 2 dla leczenia. Liczba akcji w fazie jest osobnym parametrem od liczby pokazów potrzebnych do opanowania cudu.

## Interpretacja zachowań

[Analiza wersji Windows 1.00](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/docs/creature-chooser.md) znajduje się też w `Saved/BWReference/bw-eb48ae2.zip`, w `docs/creature-chooser.md`. Numery wierszy dotyczą tej rewizji.

| Gdzie szukać | Co wynika z rekonstrukcji |
|---|---|
| 55–70, 125–127, 157–183 | W turze odświeżane są dwa plany. Po przeglądzie kolejki nowy kompletny plan musi przebić dwukrotność oceny bieżącego. Dla ciekawości aktywność uznana za interesującą daje mnożnik 5, a odległość w metrach mnożnik `1 − 0,4 × min(odległość / 200, 1)`. Smycz wyklucza większość celów poza zasięgiem. |
| 259–316 | Przy 10 turach/s wpływ źródeł zależy od ich progów i cyklu potrzeby. Głód reaguje na brakującą energię, senność m.in. na wysiłek. |
| 426–453 | Przy zwrocie ku punktowi tolerancja wynosi 22,5°. Wskazanie dłoni lub kamery trwa 1 s. Po spojrzeniu na słońce w połowie przypadków następuje wskazanie przez 3 s. Przy domu jest pauza 2–5 s. |
| 534–566, 582 | Poszukiwanie celu preferuje nieodwiedzone obszary. Siatka ma 64 × 64 regiony po 8 × 8 komórek. Na plaży chowaniec patrzy na wodę i odpoczywa 10–25 s. Na wzgórzu może obejść wierzchołek w ośmiu krokach po okręgu o promieniu 15 m. |
| 899–987 | Po zauważeniu pokazu chowaniec może przerwać plan, podejść, zwrócić się do celu i naśladować gracza. [Dane nauki](CreatureLearningData.md) pozwalają odróżnić uwagę od opanowania cudu. |

## Granice porównania

W nagłówkach `openblack/bw1-decomp` dla Windows 1.41, zachowanych w `vendor/bw1-decomp/black/` tej samej rewizji, `CreatureMental.h` rozdziela plan, widzenie, eksplorację i spojrzenie. `CreatureLook.h` zawiera punkt i turę, a `CreatureExplorationMap.h` potwierdza wymiary siatki. Nagłówki i rekonstrukcja są powiązane. `openblack/openblack` pomaga znaleźć [formaty i pliki danych](Formats.md).

Współczynniki chodu i biegu krowy 0,6 i 0,8 nie określają samodzielnie prędkości w m/s. W rekonstrukcji `eb48ae2` użyto zastępczych 10 m/s, natychmiastowych zwrotów i pominięto pamięć odwiedzonych regionów. Odległość 200 m w ocenie celu nie przesądza o zasięgu wzroku młodej krowy. Tempo biegu, płynność spojrzenia i odstępy między decyzjami w Eden wymagają osobnego sprawdzenia w grze.
