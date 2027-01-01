# Wiara mieszkańców w Project Eden

**Aktualizacja 0.9.0.** [VillageBelief.cpp](../Source/ProjectEden/VillageBelief.cpp) wiąże deklaracje stron z osadami i mierzy zasięgi. [Opis sprawdzonych zachowań](BeliefWitnesses.md) oddziela odczyt startowy od brakującego jeszcze naliczania. Poniższe uwagi dokumentują stan wyjściowy w 0.8.6.

## Identyfikatory i stan początkowy

[Importer](../Tools/village.py) w `convert` zachowuje osady ze spichlerzem po odjęciu wyłączonych. Z deklaracji osady pobiera ID i plemię. Do listy `towns` w schemacie 1 trafia rekord spichlerza. Jego współrzędne opisują magazyn. Trzeba osobno zachować deklarację osady, położenie centrum, dane graczy i kolejność poleceń dotyczących wiary, również dla osad pominiętych w symulacji ludzi. Przed zmianą schematu uwzględnić kontrolę wersji w [Init](../Source/ProjectEden/VillageSimulation.cpp).

| Klucz | Znaczenie w Eden | Ryzyko |
|---|---|---|
| `Towns[P.Town].MapId` | ID osady na mapie. W lokalnym Land1 indeks 0 prowadzi do ID 0 z 44 osobami, indeks 1 do ID 4 z 11 osobami. | Pobranie `Towns[4]` wyjdzie poza tablicę. Odwrócenie kolejności magazynów zmieni indeksy. |
| `P.Id` | Stały indeks osoby w sesji. [Families](../Source/ProjectEden/VillageFamily.cpp) oznacza zmarłych przez `bAlive` i dopisuje dzieci na końcu. | Kolejka z referencjami do osób może utracić ważność przy narodzinach. Zachować ID i sprawdzić stan przy obsłudze. |
| Gracz | Osobno wskazać sprawcę, adresata wiary oraz właściciela osady. Powiązać sterowanie lokalne z graczem scenariusza. | `FVillageTown::Owners` rezerwuje miejsca przy magazynie. `FVillageSite::Owner` dotyczy stanowiska. Żadne z tych pól nie określa bóstwa. Nie utożsamiać braku wpisu z graczem 0 ani zerową wiarą. |

## Gdzie obserwować zdarzenia

Poniższe punkty potwierdzają wynik działania w Eden. O tym, czy sygnał ma znaczenie dla wiary, musi zdecydować osobno zweryfikowana reguła. W pierwszej próbie warto zapisać numer kroku, ID akcji i sprawcy, źródło, cel, miejsce w świecie oraz rzeczywiście przyjętą ilość.

| Zdarzenie | Miejsce i warunek |
|---|---|
| Przekazanie zapasów | [TickSupply](../Source/ProjectEden/HandSupply.cpp) po `PutStock` i przed wyczyszczeniem celu. Liczyć `Accepted`, zachować źródło porcji, sprawdzić wyjęcie i zwrot do tego samego magazynu. Karmienie i odłożenie na ziemię to osobne gałęzie. |
| Drzewo | [StoreTree](../Source/ProjectEden/VillageInteraction.cpp) obsługuje podanie i rzut. [OfferTree](../Source/ProjectEden/VillageEconomy.cpp) rezerwuje miejsce. [TickTimber](../Source/ProjectEden/TimberCut.cpp) dopiero po ułożeniu dodaje drewno do zapasu i zwiększa `Gifted`. Połączyć oba momenty jednym ID. |
| Dostawa pracownika | [Finish](../Source/ProjectEden/VillageEconomy.cpp), gałąź `Deliver`, zmienia `LastDelivery` tak samo jak ręka. Sam czas dostawy nie pozwala ustalić sprawcy. |
| Przeniesienie człowieka | [Pickup i Drop](../Source/ProjectEden/VillageInteraction.cpp). Odrzucone odłożenie pozostawia osobę w dłoni. Udane nie musi zmieniać profesji ani osady. |

## Czas i jednostki

[TickVillage](../Source/ProjectEden/VillageRuntime.cpp) pomija czas menu. [Advance](../Source/ProjectEden/VillageSimulation.cpp) wykonuje zero lub więcej kroków na klatkę. Przy zwykłej grze [Tick](../Source/ProjectEden/EdenCamera.cpp) wywołuje go przed obsługą dłoni. Zdarzenia z dłoni należy zachować do kroku symulacji i przetworzyć raz. `Nearby` powstaje przed ruchem, obejmuje żywych poza dłonią i służy unikaniu kolizji. Jeżeli reguła wymaga świadków, trzeba ustalić chwilę pomiaru, odległość, widoczność oraz kwalifikację świadków. Widoczność w kamerze gracza nie rozstrzyga tych kwestii.

Wartości poniżej opisują założenia Eden. Nie mają potwierdzenia jako parametry wiary pierwowzoru.

- [VillageSimulation.h](../Source/ProjectEden/VillageSimulation.h) i `Advance` stosują krok 0,1 s, potrzeby co 0,3 s na osobę, demografię co 1 s i rok trwający 75 s. Osobno ustalić długość tury źródłowej i kolejność aktualizacji.
- Import dzieli zapasy całkowitoliczbowo przez 1000. Magazyn mieści 200 porcji jedzenia i 140 drewna. `OfferTree` zaokrągla wysokość `PickExtent.Z` podzieloną przez 42,5 i ogranicza wynik do 2–28. Do porównań zachować oryginalną ilość przed przeliczeniem.
- Pozycje UE są w centymetrach. Komórka `Nearby` ma 180 cm, a `StorageAt` sprawdza promień 1580 cm. To rozmiary techniczne. Zakres oddziaływania wiary wymaga własnego źródła.

## Próby przed włączeniem mechaniki

1. W [test_village.py](../Tools/test_village.py) odwrócić kolejność osad, wprowadzić dwóch graczy i osadę bez magazynu. Sprawdzić rozróżnienie wartości zerowej, braku wpisu i kilku kolejnych poleceń na tej samej parze osada–gracz.
2. W [CheckScenarios](../Source/ProjectEden/VillageChecks.cpp) porównać dostawę pełną, częściową, odrzuconą, zwrot własnego zapasu, dostawę pracownika oraz drzewo w trakcie cięcia. Zweryfikować sprawcę i liczbę zdarzeń przed oceną wyniku.
3. W [Validate](../Source/ProjectEden/VillageValidation.cpp) sprawdzić poprawność powiązań po narodzinach, śmierci, pauzie i [Restore](../Source/ProjectEden/EdenHand.cpp). Reset odbudowuje symulację przez `InitVillage` i powinien usuwać oczekujące zdarzenia.
4. Rozszerzyć [TestVillage.ps1](../Tools/TestVillage.ps1) o oddzielny raport wiary przy 30, 60 i 120 FPS. Porównać te same kroki z aktywnym i nieaktywnym dźwiękiem. Zachować istniejący bilans 1800 s i kolejność losowań wioski. Taka zgodność sprawdza powtarzalność. Zgodność z pierwowzorem wymaga dodatkowo pomiaru tego samego scenariusza w grze źródłowej.
