# Wiara w danych balansu

Stan z 31 grudnia 2026. **Z lokalnego `Scripts/info.dat` można odczytać parametry potrzeb, reakcji i typów obiektów. Nadal nie wiadomo, jak gra przelicza je na końcową zmianę wiary.** Odtworzenie wyniku wymaga też ustalenia kolejności działań, jednostek czasu, zasad wyboru świadków i ograniczeń scenariusza.

Podstawą porównania jest [sp00nznet/bw, rewizja eb48ae2](https://github.com/sp00nznet/bw/tree/eb48ae2773c016723778957ff19665a9beb72e52). Odczytano dokumentację i nagłówki z archiwum jako tekst. Rozmieszczenie danych sprawdzono niezależnie w pliku podstawowej kampanii Complete Collection. Nie uruchamiano programu z repozytorium.

## Wybór właściwego pliku

| Źródło | Bajty całego pliku | Bajty sekcji Info | Znaczenie |
|---|---:|---:|---|
| [Układ v1.0 opisany w repozytorium](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/docs/info-dat.md#L7-L36) | 580 754 | 580 710 | Suma 102 sekcji z wygenerowanego nagłówka |
| Complete Collection, `Scripts/info.dat` | 582 066 | 582 022 | Plik użyty w pomiarach. Długość odpowiada plikowi po aktualizacji v1.2 opisanej w repozytorium. Sama długość nie identyfikuje wersji silnika ani zawartości tabel. |
| Dodatek, `CreatureIsle/Scripts/info.dat` | 627 250 | 627 206 | Inny układ, wykluczony z pomiarów kampanii |

SHA-256 badanego pliku podstawowej gry wynosi `e618f3127b6c53af1d2e845c4d9d66c28ead5c83bc4628075affa0e655115830`. Przy innym skrócie należy ponownie sprawdzić granice i zawartość rekordów.

[Czytnik w repozytorium](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/core/InfoDat.cpp#L29-L57) sprawdza długość pliku i odrzuci obie lokalne edycje. [Schemat](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/include/black/InfoDatLayout.gen.h#L119-L186) rozdziela rozmiar danych rekordu na dysku, liczbę rekordów i odstęp struktur w pamięci. Przy imporcie na dysku obowiązuje pierwszy rozmiar. Przed każdym rekordem w pamięci odtworzonego silnika dochodzi 16 bajtów nagłówka. Nie należy dodawać ich do danych na dysku.

## Sprawdzone granice tabel

Wszystkie przesunięcia są dziesiętne, w bajtach, liczone od zera. Pierwsza kolumna liczb uwzględnia 44 bajty nagłówka. Funkcja `sections` używana w [props.py](../Tools/props.py) zwraca zawartość sekcji `Info` już bez tego nagłówka.

| Sekcja | Początek w pliku | Początek w Info | Liczba × bajty rekordu |
|---|---:|---:|---:|
| VILLAGER_INFO | 141 244 | 141 200 | 84 × 916 |
| TREE_INFO | 221 836 | 221 792 | 23 × 302 |
| TOWN_DESIRE_INFO | 292 536 | 292 492 | 17 × 128 |
| BELIEF_INFO | 303 856 | 303 812 | 1 × 24 |
| INFLUENCE_INFO | 306 872 | 306 828 | 1 × 12 |
| REACTION | 307 292 | 307 248 | 41 × 80 |
| CREATURE_ACTION | 310 572 | 310 528 | 328 × 256 w badanym pliku |

Przed potrzebami są cztery rekordy wskaźników po 260 bajtów od 291 496. Za potrzebami zaczyna się ulepszenie miejsca kultu od 294 712. Dalej sprawdzono nazwę łowiska w rekordzie od 303 152 i początek danych pomocy po bloku wiary. Koniec reakcji wypada dokładnie na początku akcji chowańca.

Różnicę rozmiaru pliku wyjaśnia tabela **po reakcjach**. W pozycji +20 każdego rekordu akcji chowańca da się odczytać niepustą nazwę ASCII w 328 z 328 przypadków przy odstępie 256. Przy 252 bajtach z układu v1.0 kryterium spełnia 38 rekordów. Zmiana o 4 bajty razy 328 daje 1312 bajtów. Przy tym przesunięciu zgadzają się też dalsze nazwy w tabelach piłek, posągów, mebli, nagród i wyboru smyczy oraz koniec pliku. Dodanie 1312 do adresów wiary lub reakcji przesunęłoby odczyt poza właściwe rekordy.

## Co da się nazwać

Poniższe przesunięcia są względne wobec początku rekordu **na dysku**. Zapis `f32` oznacza liczbę IEEE 754 pojedynczej precyzji, z najmniej znaczącym bajtem na początku. Przykłady dziesiętne sprawdzono po konwersji do tego formatu. Nie należy zaokrąglać małych współczynników do procentów w trakcie importu.

| Nagłówek | Sprawdzone pola i obserwacje |
|---|---|
| [GTownDesireInfo.h](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/include/black/GTownDesireInfo.h#L19-L43) | +40 `desireToBeliefScale`, +44 `desireAffectsBeliefAfter`, +52 `desireValueGreaterCausesDecayInBelief`, +56 `desireToBeliefThresholdDecay`. To pola f32. Skala wynosi zero w 7 z 17 wierszy. Ostatnie z wymienionych pól wynosi f32(0,000021) we wszystkich 17 wierszach. Dziewięć mnożników plemiennych zaczyna się od +72. |
| [ReactionInfo.h](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/include/black/ReactionInfo.h#L9-L33) | +20 `whetherItImpresses` jest włączone w 23 z 41 wierszy. +28 i +32 dotyczą odległości, +56 mnożnika wrażenia, +60 modyfikacji znudzenia. +64 i +68 odsyłają do potrzeb, z kodem braku powiązania 0xFFFFFFFF. Na +76 są wyłącznie liczby 0, 1 i 2. |
| [ObjectInfo.h](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/include/black/ObjectInfo.h#L62-L101) | +124 i +152 to pola modyfikacji wiary w grupie obrony. +216 `impressiveValue` i +224 `villagerImpressiveValue` dają odpowiednio f32(0,0021) oraz 0 dla wszystkich 84 typów mieszkańca. Dla 23 typów drzewa to f32(0,0011) i f32(0,01). |
| [GVillagerInfo.h](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/include/black/GVillagerInfo.h#L122) | +912 `missionaryImpressiveValue` ma wartość f32(0,0005) we wszystkich 84 rekordach typów. 84 to liczba typów w tabeli, a nie liczba osób na wyspie. |

### Dwie pułapki przy reakcjach

1. W odtworzonym nagłówku `stealthRandomChance` pod +44 ma typ float. [Nagłówek dostawcy z odniesieniami do win1.41](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/vendor/bw1-decomp/black/ReactionInfo.h#L16-L45) podaje uint32. W badanym pliku odczyt całkowity daje 0 w 3 wierszach, 5 w 2, 20 w 19 i 50 w 17. Interpretacja float dawałaby dla niezerowych słów liczby subnormalne. Zachować uint32. Jednostka i sposób losowania pozostają do potwierdzenia.
2. Rozmiar struktury w pamięci wynosi 100 bajtów. Poza nagłówkiem i 80 bajtami danych zostają 4 bajty. Odczyt pola pamięciowego +0x60 wprost z dysku pobrałby pierwszy parametr następnej reakcji.

## Interpretacja pól zależy od wydania

[GBeliefInfo.h](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/include/black/GBeliefInfo.h) i [BeliefInfo.h dostawcy](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/vendor/bw1-decomp/black/BeliefInfo.h) opisują tylko 16 bajtów klasy bazowej. Schemat v1.0 przewiduje 24 bajty danych i 40 bajtów odstępu w pamięci. Przy roboczej interpretacji jako sześć f32 wartości w kolejności pliku to **1, 1,5, 0,9, 0,25, −0,02 oraz 0,05**. W archiwum brakuje potwierdzonych nazw tych pól. Analogicznie w INFLUENCE_INFO interpretacja jako trzy f32 daje **0,4, 0,2 oraz 0,2**. Nie przypisano im funkcji progów, limitów ani tempa zaniku.

Dalsze [porównanie z win1.41](Belief141.md) wskazuje miejsca użycia pięciu z sześciu pól BELIEF_INFO mimo braku nazw. Przeniesienie wniosków na Complete Collection wymaga potwierdzenia zgodności układu i zachowania obu wydań.

Pola opisane w nagłówkach pozwalają przygotować testy odczytu. Do testów wyniku potrzebne są jeszcze reguły gry. Przykładowo zgodne wartości drzewa nie rozstrzygają, czy liczy się wyrwanie, lot, przekazanie drewna, obecność obserwatora lub kilka z tych zdarzeń. Lokalnych poleceń `SET_TOWN_BELIEF` i `SET_TOWN_BELIEF_CAP` szukać w skryptach poszczególnych wysp. Pliki `InfoScript*2.txt` zawierają teksty pomocy. Wpisy o przekonaniach chowańca dotyczą innego systemu.
