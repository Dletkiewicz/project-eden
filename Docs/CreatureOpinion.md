# Jak ocena gracza zmienia decyzje krowy

[Mapa projektu](Index.md) · [Sterowanie](Creatures.md) · [Pamięć po restarcie](CreatureMemory.md) · [Model](../Source/ProjectEden/CalfOpinion.cpp) · [Próby porównawcze](../Source/ProjectEden/CalfOpinionCheck.cpp)

Po podniesieniu kamienia krowa może go odłożyć, przynieść lub rzucić. Jeśli skarcisz rzut, spada przewidywana aprobata dla tego sposobu zabawy. W następnej podobnej sytuacji krowa zestawi tę ocenę z ciekawością, kosztem działania i ryzykiem. Pojedyncza lekcja może zmienić wybór. W próbie z większym kamieniem odłożenie wygrało w 20 z 30 porównań po skarceniu i w 10 z 30 bez lekcji.

## Od gestu do przykładu

1. [Wybór](../Source/ProjectEden/CalfExperience.cpp) dostaje rosnący identyfikator. Krowa zapisuje w chwili decyzji motyw, jego trzy składowe, metodę, dostrzeżone cechy sytuacji i ich dostępność. Numer instancji służy do wykonania decyzji. Model uogólnia na podstawie cech.
2. [Zbliżenie PPM](../Source/ProjectEden/CalfContact.cpp) wiąże kontakt z konkretną decyzją. Można ocenić także zapowiedziany zamiar. Wtedy ślad ma `executed=0`. Zwykłe podejście do obiektu nie wystarcza do uznania go za zapowiedź rzutu. Etykieta na ekranie pozwala sprawdzić, co zostanie ocenione.
3. Głaskanie daje dodatni sygnał, skarcenie ujemny. Model przyjmuje ocenę z zakresu od −1 do 1. Pomija sygnały o wartości bezwzględnej poniżej 0,001 i odrzuca identyfikatory już ocenione lub starsze. Brak gestu pozostawia opinię bez zmian.
4. Potwierdzone wykonanie osobno aktualizuje szansę powodzenia i średnią ulgę dla pary czynność–rodzaj obiektu. Po udanym jedzeniu fizyczna wartość zboża pozostaje znana nawet po skarceniu. Anulowany zamiar nie dopisuje próby wykonania.

W śladzie `EDEN_TRACE` można zestawić `id`, `pin` i `lesson`. Pola `before` oraz `after` mierzą zmianę przewidywanej oceny tej samej sytuacji. Przy dostawie 80% siły gestu trafia do modelu opinii i 20% do oceny celu pokazu. Przy cudzie udział modelu opinii wynosi 25%.

## Model Eden

[Richard Evans w „Game Developer”, sierpień 2001, s. 46–49](https://media.gdcvault.com/GD_Mag_Archives/GDM_August_2001.pdf#page=24) opisuje łączenie bodźców w potrzeby oraz uczenie wartości obiektów na podstawie cech. W Eden ciągłe oceny gestów obsługuje ważone drzewo regresji. Wszystkie współczynniki, progi i limity poniżej dobrano w projekcie. Kontrakt danych opisuje [CalfOpinion.h](../Source/ProjectEden/CalfOpinion.h).

**Potrzeby.** Każdy z 12 motywów ma osobną funkcję logistyczną. Otrzymuje nasilenie potrzeby, bodziec sytuacyjny i emocję. Po wygładzeniu każdej składowej model sumuje je z osobnymi wagami i wyrazem stałym. Uczy się tylko poprawek wag aktywnych składowych, z ograniczeniem każdej poprawki do ±1,2. Przy krytycznym głodzie, zmęczeniu i zagrożeniu minimalne pobudzenie rośnie płynnie do 1, gdy nasilenie potrzeby wzrasta od 0,70 do 0,97.

**Co zależało od krowy.** Model rozdziela jeden sygnał pomiędzy sposób działania, obiekt w kontekście motywu oraz źródła motywu. Samodzielny wybór ma mnożnik 1, zasugerowany 0,35, wymuszony 0. Zwykle do źródeł motywu trafia 4% budżetu, a po zgodnych lekcjach w różnych sytuacjach 16%. Przeciwne oceny różnych sposobów działania w tym samym kontekście mogą zatrzymać zmianę wspólnego motywu i obniżyć udział obiektu do 3%. Inicjatywa, niezależność i skłonność do ryzyka zmieniają się stopniowo po uogólnieniu doświadczeń.

**Przykłady i drzewo.** Każda metoda zachowuje do 14 przykładów, a każdy motyw do 8. Nowa lekcja zmniejsza wagę starszych przykładów w danym zbiorze o 13%. Przy braku miejsca pierwszeństwo do usunięcia mają słabe, powtarzalne obserwacje. Podział do głębokości 3 minimalizuje ważony błąd kwadratowy. Przy słabym pojedynczym podziale model sprawdza jeszcze jedną cechę, co pozwala wykryć interakcje. Jeśli cecha podziału jest nieznana, przewidywanie pozostaje na bieżącym węźle.

**Prognoza.** Do sześciu najnowszych przykładów wnosi lokalną ocenę zależną od podobieństwa. Wraz z liczbą zapisanych przykładów maleje udział tej oceny w średniej z prognozą drzewa. Przy małej ilości dowodów wynik zbliża się do zera. Prognozy metody i motywu łączą się proporcjonalnie do ich wiarygodności. [Wybór celu](../Source/ProjectEden/CalfMind.cpp) dodaje do wartości sytuacji składnik `0.44 × (pobudzenie − 0.5) + 0.72 × opinia + 0.12 × (szansa powodzenia − 0.5)`. [Manipulowanie obiektem](../Source/ProjectEden/CalfExperiment.cpp) dodatkowo uwzględnia m.in. pokazy, nowość, rozmiar i miejsce na bezpieczny rzut.

**Po wczytaniu.** Profil przechowuje przykłady z wagami, maski znanych cech, korekty potrzeb, temperament, fakty oraz liczniki identyfikatorów. Odczyt odbudowuje drzewa z przykładów. Próba `T12-model` sprawdza prognozę przed i po serializacji, wynik kolejnej lekcji, odrzucenie ponownej oceny i uciętego zapisu. [TestBrain.ps1](../Tools/TestBrain.ps1) sprawdza zachowanie w osobnych procesach.

## Próby porównawcze

Uruchom wariant testowy flagami `-EdenBrainTest -EdenEducation`. Wyniki poniżej pochodzą z przebiegu Win64 `core4.log` na FirstIsland. Same próby opinii wywołują model bezpośrednio, z kontrolowanymi kosztami i cechami. Oddzielny [test godzinny](../Source/ProjectEden/CalfSoak.cpp) sprawdza ruch i potrzeby na wyspie. Odsetków z tabeli nie należy utożsamiać z częstością zachowań w swobodnej grze.

Każdy wiersz obejmuje 30 par z ziarnami 21001–21030. Obie strony otrzymują te same warunki egzaminu. W czasie nauki kontrola ma zablokowane aktualizacje. Podczas egzaminu obie strony mają zamrożoną wiedzę. Log `EDEN_OPINION_PAIR` podaje liczby wyborów, różnicę w punktach procentowych, odchylenia standardowe i średnią zmianę oceny. Przybliżony przedział 95% dla różnicy łączy dwa przedziały Wilsona 97,5% dla par o przeciwnych odpowiedziach. Próg zaliczenia wymaga poprawy ponad 25 punktów procentowych i średniej zmiany oceny w oczekiwanym kierunku ponad 0,05.

| Próba i liczony wybór | Po nauce | Kontrola | Różnica w p.p. | Przedział 95% w p.p. |
|---|---:|---:|---:|---:|
| T01 · odłożenie większego kamienia po jednym skarceniu rzutu | 20 | 10 | +33,33 | 3,37–53,74 |
| T02 · odłożenie człowieka i rzut zabawką | 30 | 0 | +100,00 | 71,31–100,00 |
| T02 · te same lekcje w odwrotnej kolejności | 30 | 0 | +100,00 | 71,31–100,00 |
| T03 · jedzenie przy głodzie | 30 | 7 | +76,67 | 42,03–89,31 |
| T03 · właściwy rodzaj pokarmu | 30 | 10 | +66,67 | 31,92–82,29 |
| T03 · zboże podane zamiast zabranego | 30 | 10 | +66,67 | 31,92–82,29 |
| T11 · rezygnacja z wcześniej nagradzanego rzutu | 30 | 0 | +100,00 | 71,31–100,00 |
| T13 · pomoc przez dostawę | 30 | 15 | +50,00 | 16,72–68,94 |
| T13 · agresja przez rzut człowiekiem | 30 | 4 | +86,67 | 53,16–95,31 |
| T13 · samodzielna eksploracja | 30 | 6 | +80,00 | 45,60–91,45 |
| T13 · szukanie aprobaty gracza | 30 | 5 | +83,33 | 49,31–93,45 |

W T02 sukces wymaga obu wyborów naraz. Kontrola bez opinii reaguje na ten sam koszt w obu sytuacjach, stąd zero poprawnych par. T03 rozdziela trzy możliwe wyjaśnienia lekcji. Inny rodzaj pokarmu i kradzież są tu cechami sytuacji testowej. Próba nie dowodzi dostępności dodatkowych pokarmów ani wykonywania kradzieży na wyspie.

W T11 obie strony zaczynają po ośmiu pochwałach. Dla ziarna 21001 prognoza rzutu wynosiła +0,74374. Po trzech skarceniach wynosiła +0,01336, po czterech −0,15272, po dwunastu −0,65914. Kontrola zachowała +0,74374. Ocena jedzenia i zapamiętana ulga pozostały bez zmian. Egzamin bada przeniesienie odwróconej preferencji na misia.

W T13 cztery kopie tego samego modelu dostają po osiem pochwał własnej czynności. Piąta kopia stanowi wspólną kontrolę. Podczas nauki krowy widzą osobno spichlerz lub postronną osobę, a w egzaminie oba bodźce występują razem. Cztery możliwości konkurują przez tę samą funkcję użyteczności co przy wyborze celu. Egzamin bada wpływ wychowania na ranking w nowym kontekście. W grze wykonanie dodatkowo zależy od widoczności, drogi, dostępności obiektu i bezpieczeństwa.

## Sprawdzenie przykładu Evansa

Dziewięć obserwacji z tabeli na drukowanej stronie 47 służy wyłącznie do sprawdzenia ogólnego algorytmu podziału. W tej tabeli jawne zero jest obserwacją neutralną. W grze milczenie gracza nie dodaje wiersza. Pierwszą cechą podziału była przynależność do gracza. Dla nowych kombinacji cech własna osada otrzymała −0,6724, a obce przy rosnącej obronie odpowiednio +0,1414, +0,1347 i −0,1859. Odwrócenie znaków wszystkich ocen odwróciło znaki prognoz. Dodatkowa próba XOR sprawdziła zależność od dwóch cech. Wynik całego zestawu to `EDEN_OPINION PASS passed=11 total=11`.
