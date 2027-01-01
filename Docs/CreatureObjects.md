# Jak krowa uczy się używać przedmiotów

[Mapa projektu](Index.md) · [Wybór zajęcia](CreatureMind.md) · [Chwyt](CreatureGrasp.md) · [Zapis wiedzy](CreatureMemory.md)

## Próba na pierwszej wyspie

1. Puść smycz klawiszem **L** i włącz śledzenie przez **Shift + 9**. Zabierz dłoń znad krowy. Zwykłe **9** ustawia ją do zbliżenia i przerywa bieżące zajęcie.
2. Poczekaj na wyprawę po kamień lub połóż go kilka metrów od krowy na otwartym terenie. Przedmiot musi przestać się toczyć. Jeśli chcesz sprawdzić dostawę, zostaw stos zboża albo drewna poza placem modlitw i spichlerzem. Głodna krowa w pierwszej kolejności szuka posiłku.
3. Po podniesieniu zobaczysz podpis **PPM · Podniesienie kamienia**. To jest czynność, którą możesz właśnie ocenić. Jeśli chcesz oduczyć rzucania, poczekaj na podpis **Rzut kamienia**. Za wczesne skarcenie może zniechęcić krowę do sięgania po kamienie.
4. Kliknij krowę **PPM**. Sprawdź podpis w zbliżeniu. Powoli przesuń dłoń po futrze i wróć, żeby ją pochwalić. Szybki, zdecydowany ruch w bok oznacza skarcenie. Po przyjęciu oceny pojawi się **Zapamiętano**. Pierwszy gest wpływa też na trwałą więź. Kolejne gesty w tym zbliżeniu zmieniają chwilowe emocje i nie oceniają tej samej czynności drugi raz.
5. Przy kolejnym spotkaniu z podobnym przedmiotem krowa weźmie pod uwagę tę ocenę. Po zamknięciu gry i uruchomieniu tego samego wariantu nadal zna Twoje oceny. Położenie przedmiotów i zapasy wioski zaczynają się od stanu wyspy.

## Od pokazu do decyzji

Na smyczy nauki pokaż odłożenie przedmiotu, rzut lub dostarczenie zapasów. Krowa musi widzieć czynność. Sprawdzenie uwzględnia punkt wypuszczenia przedmiotu, kierunek spojrzenia, odległość, przeszkody, głód i bieżące zajęcie. Komunikat potwierdza zauważony pokaz. Odczep smycz, żeby krowa spróbowała sama.

[Wybór i przebieg](../Source/ProjectEden/CalfExperiment.cpp) rozdzielają dwie decyzje. Najpierw krowa ocenia, po co warto pobiec. Po obejrzeniu zdobyczy wybiera jedną z dostępnych czynności. Rzadziej próbowane zachowania zyskują na atrakcyjności. Widziany pokaz zwiększa chęć naśladowania. Nieudana próba ją obniża. Krowa może odłożyć przedmiot, rzucić go na wolny teren lub przynieść w okolice swojego punktu powrotu. Przy dostawie porównuje znane spichlerze według odległości, niedoboru, wolnego miejsca i wiarygodności wspomnienia. Rezerwacje niewidocznych tragarzy pozostają w księdze wioski. Przy rozładunku magazyn uwzględnia je w faktycznej pojemności. Reszta ładunku trafia na ziemię.

[Ocena zachowania](../Source/ProjectEden/CalfExperience.cpp) ma osobne liczniki prób, sukcesów, demonstracji i ocen dla każdej pary czynności i rodzaju celu. Krowa rozróżnia kamienie, zabawki, zboże, drewno i ludzi. [Model opinii](../Source/ProjectEden/CalfOpinion.cpp) bierze pod uwagę m.in. różnicę między misiem i kostką, rozmiar, ludzi i spichlerz w pobliżu, głód oraz zapotrzebowanie wioski. Drzewa regresji dobierają podziały według zmniejszenia ważonego błędu kwadratowego. Osobno uczy się oceny celu i sposobu jego osiągnięcia. Sprawdzając zachowanie po lekcji, porównuj krowy w podobnym stanie i przy podobnym dostępie do przedmiotów.

## Co widzi i jak zmienia zdanie

Przenieś widoczny stos zboża, kiedy krowa odwraca głowę. Głodna krowa może najpierw podejść do starego miejsca. Kiedy zobaczy, że jest puste, przestanie uznawać je za źródło jedzenia i rozejrzy się obok. Jeśli widziała nowe położenie, może od razu wybrać nową trasę. Odgłos ścinania drzewa lub żniw kieruje spojrzenie w przybliżonym kierunku. Sam dźwięk nie wprowadza osoby do listy widzianych mieszkańców.

[Percepcja](../Source/ProjectEden/CalfPerception.cpp) sprawdza obrót głowy, kąt, odległość, teren, świątynię i powierzchnie scenerii. Znajomość położenia słabnie liniowo. Poniżej 20% pewności miejsce przestaje być celem. Zobaczenie pustego miejsca od razu obniża pewność do 9%. Brak widoczności sam w sobie nie oznacza zniszczenia rzeczy ani śmierci mieszkańca.

| Obserwacja | Rozpoznanie | Liczba wpisów | Usunięcie bez ponownej obserwacji |
|---|---|---:|---:|
| Człowiek | numer mieszkańca | 18 | po 14 s |
| Spichlerz | identyfikator osady z mapy | 8 | po 220 s |
| Luźny przedmiot lub stos | numer elementu sceny albo rodzaj zasobu i miejsce na ziemi | 32 | po 150 s |

Oddzielne tablice przechowują do 32 relacji i 32 zdarzeń. Zdarzenie zawiera m.in. miejsce, czas, uczestnika, wynik, emocję i ocenę. Bliskie powtórzenia tego samego zdarzenia są łączone. Przeciwne wyniki i przeciwne oceny zostają osobnymi przykładami. Przypominanie wpływa na wybór osoby lub miejsca bez ponownego naliczania nagrody. Znajomość, zaufanie i lęk wobec konkretnej osoby wynikają z kontaktów. Pochwała gracza za rzut nie usuwa lęku zapisanego po lądowaniu.

[Profil](CreatureMemory.md) pamięta czas od obserwacji w sekundach symulacji. Zamknięta gra nie postarza wspomnień. Po wznowieniu krowa musi ponownie zobaczyć obiekt, żeby zaliczyć go do aktualnie widocznych. Wyspa zaczyna z początkowym składem mieszkańców. Przy pierwszym skanie odrzucane są wspomnienia i relacje przypisane do numerów osób urodzonych w poprzedniej rozgrywce oraz położenia dołączonych do sceny odłamków skał. Ponowne wykorzystanie numeru nie przypisze noworodkowi cudzej relacji ani odłamkowi obcej pozycji.

## Podnoszenie i przerwanie próby

[Chwyt](../Source/ProjectEden/CalfObjects.cpp) korzysta z istniejących obiektów. Przed podniesieniem sprawdza ich faktyczną dostępność i położenie. Dłoń gracza i krowa nie mogą jednocześnie trzymać tej samej rzeczy lub osoby. Komenda albo zbliżenie przed wypuszczeniem przerywa próbę i zwraca ładunek na ziemię. Rzucone zabawki oraz kamienie obsługuje fizyka UE.

Przy wyborze kierunku rzutu krowa omija zapamiętane pozycje ludzi. W chwili wykonania symulacja sprawdza obecność wszystkich osób na torze, również niewidzianych. Numery mieszkańców i elementów sceny są rozróżniane przy sprawdzaniu przeszkód i po przerwaniu próby. Przerwa przed ponownym podejściem do mieszkańca nie blokuje kamienia o tym samym numerze. Dla stosu liczy się rodzaj zasobu i miejsce. Przesunięcie innego stosu na zwolniony indeks w tablicy nie daje do niego dostępu.

Krowa może wziąć na ręce stojącego, wolnego dorosłego. Wykluczone są m.in. dzieci, osoby z ładunkiem, w ciąży, przydzielone do modlitwy, aktualnie zajęte pracą albo ze zdrowiem poniżej 65%. Przy zapowiedzi ryzykownego rzutu może pojawić się **Waha się i szuka wzroku**. Wejdź w zbliżenie, żeby ocenić zamiar przed wykonaniem. Po wypuszczeniu ocena dotyczy wykonanego działania.

Mieszkaniec zachowuje pracę i dom. W czasie lotu pozycję jego stóp wyznacza łuk balistyczny z grawitacją świata. Przed wypuszczeniem sprawdzanych jest 12 odcinków toru, a przy lądowaniu ponownie sprawdzane jest wolne miejsce. Zajęcie celu w trakcie lotu wymusza próbę lądowania obok. Zablokowany zamach kończy się odłożeniem. Przerwanie chwytu nie daje premii za łagodny kontakt. Model nie symuluje obrażeń od lądowania ani zderzeń w locie z przeszkodą wprowadzoną po wypuszczeniu.

## Źródła i granice zgodności

[Dane potrzeb i czynności](CreatureMindData.md) podają wersję gry i znaczenie odczytów. [Opis wyboru zachowania](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/docs/creature-chooser.md) posłużył do analizy roli doświadczeń i drzew decyzyjnych. Kod wyboru, uczenia i format profilu są własne. Czasy klipów krowy pochodzą z archiwum Data.zip użytkownika. [Pomiary i różnice ruchu](CreatureGrasp.md) opisują, które wartości można potwierdzić. Ruch kończyn jest proceduralny.

Poniższe parametry dobrano dla Eden 0.20.0 na pierwszej wyspie.

| Parametr | Wartość w Eden | Gdzie sprawdzić |
|---|---|---|
| Obserwacja | maks. 6 skanów na sekundę. Ludzie i stosy do 31 m, spichlerze do 54 m, dłoń do 31 m lub 45 m na smyczy nauki | `ScanVillage` |
| Przeszukanie pamięci sąsiedztwa | do 30 m co najmniej 0,45 s od poprzedniego przeglądu, przy braku pilniejszej potrzeby | `ConsiderObjects` |
| Dalsza wyprawa | najwcześniej po 23 s, kolejne próby co najmniej 55 s później, do 145 m od krowy i 130 m od domu | `ConsiderObjects` |
| Obserwacja pokazu | do 40 m i 120° od kierunku spojrzenia | `Observes` |
| Zasięg chwytu i ładunek | do 3,45 m, do 220 jednostek z jednego stosu | `CalfCarry` |
| Czas na otwarcie oceny | do 5 s po podniesieniu, do 10 s po zakończeniu czynności, do następnego zdarzenia | `FCalfExperience::Record` |
| Spotkanie z mieszkańcem przy podnoszeniu | do 18 m, od 15. sekundy, min. 48 s między podejściami | `ConsiderObjects` |
| Pamięć przykładów w drzewach | do 14 na metodę i 8 na cel, głębokość do 3 | `CalfRegression` |

Każdy skan zaczyna od miejsca, w którym poprzedni skończył przeglądać listy. Przegląd obejmuje do 96 wpisów ludności, 8 osad, 48 pozycji w rejestrze obiektów fizycznych i 48 stosów. Bieżący cel i obserwowany pracownik są sprawdzani dodatkowo w pierwszej kolejności. Sprawdzenie dwóch dawnych miejsc może wymagać dodatkowych 96 porównań stosów. Zmysły wykonują maksymalnie 17 zapytań o przecięcie promienia ze scenerią w jednym skanie. Każde takie zapytanie nadal sprawdza granice elementów sceny. Pokazy, planowanie drogi i fizyka chwytu mają osobne zapytania.

Zabawki za przeszkodą trzeba najpierw wynieść na otwarty teren. Brakuje m.in. przenoszenia zwierząt, wyrywania drzew przez krowę oraz odtwarzania oryginalnego szkieletu. Identyczność wag i częstotliwości z pierwowzorem pozostaje niepotwierdzona.

## Jak sprawdzić wynik

[Próby percepcji](../Source/ProjectEden/CalfPerceptionCheck.cpp) są częścią uruchomienia `-EdenBrainTest -EdenEducation` na FirstIsland. Korzystają z obiektów wioski i przywracają stan scenariusza. Szczegóły pozostałych pomiarów zawiera [opis prób wychowania](CreatureEducation.md).

| Wpis w logu | Warunek |
|---|---|
| `EDEN_SENSE T05` | Dwie kopie tego samego stanu wybierają różne trasy po przeniesieniu zboża. Pierwsza idzie do zapamiętanego punktu, druga do zaobserwowanego nowego położenia. Próba ustawia pierwszą krowę na końcu trasy i sprawdza korektę wspomnienia. |
| `EDEN_SENSE T08` | Po utracie celu i przy rezerwacji dłonią ilość zboża musi pozostać bez zmian. Z 313 jednostek krowa podnosi 220. Dwukrotne przerwanie zwraca ładunek raz. Próba ustawia krowę przy drugiej osadzie. Przy pełnym spichlerzu zostaje 313 na ziemi, a przy 41 wolnych miejscach musi zostać 272. Pierwsza osada nie dostaje zboża. |
| `EDEN_SENSE T10` | Dwaj mieszkańcy zamieniają się miejscami. Przy jednakowym zdrowiu krowa wybiera wcześniej nagrodzonego mimo większej odległości. Po wyłączeniu przypominania wybiera bliższego. Powtórne włączenie i przeciwne doświadczenia odwracają preferencję. Próba obejmuje też zapis i odczyt przez archiwum w pamięci, ponowne użycie numerów oraz odejście osoby z symulacji. Wpis zmarłego w spisie wioski nie może ujawnić krowie zgonu. Dopiero sprawdzenie ostatniego miejsca potwierdza nieobecność. |
| `EDEN_PASSENGER` | Chwyt rzeczywistego mieszkańca, blokada równoczesnego podniesienia dłonią, przerwanie, odłożenie, lot i ponowna kontrola miejsca lądowania. |
| `EDEN_SENSE_BUDGET` | Widoczne zboże umieszczone po 96 ukrytych stosach drewna musi zostać zauważone w ciągu sześciu skanów przy zachowaniu limitów pracy. |
