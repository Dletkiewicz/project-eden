# Samodzielne zachowanie krowy

[Mapa projektu](Index.md) · [Źródła i parametry oryginału](CreatureMindData.md) · [Smycze](Creatures.md) · [Lekcje](CreatureLearning.md) · [Testy](Build.md)

## Jak to zobaczyć

1. Jeśli trzymasz smycz, puść ją klawiszem **L**. Jeśli krowa jest przywiązana, pierwsze **L** bierze smycz do ręki, a drugie ją odpina. Po odpięciu krowa uznaje bieżące miejsce za środek okolicy, którą bada.
2. **Shift + 9** włącza śledzenie. Nad dolną krawędzią widać aktualne zajęcie. **WASD**, kliknięcie, ponowne **Shift + 9** albo wybór innego widoku kończy śledzenie. Samo **9** ustawia bliską kamerę i daje około pięciu sekund na kontakt.
3. Weź zboże i zatrzymaj dłoń nad dostępną ziemią w pobliżu. Krowa może podbiec i zaczekać. Pokarm z dłoni nadal podajesz przez przytrzymanie PPM nad krową. Głodna krowa potrafi sama podejść do stosu, kucnąć i zjeść porcję. Na początku gry jest najedzona. Scenariusz `-EdenMindTest` zaczyna się przy głodzie 54% i stosie 430 jednostek, więc pozwala obejrzeć posiłek bez czekania.
4. Po wizycie, wyprawie lub podejściu do dłoni kliknij PPM na krowie. Nazwa przy suwaku mówi, co oceniasz. Pierwsze pogłaskanie lub skarcenie zmienia preferencję tej czynności. Bezpośrednio po jedzeniu lub własnym cudzie krowy ocena dotyczy odpowiednio posiłku lub cudu. [Profil krowy](CreatureMemory.md) zachowuje oceny i wiedzę o cudach po zamknięciu gry.
5. Zostaw w okolicy kamień lub porcję zapasów, opróżnij dłoń i odsuń ją od krowy. Gdy pojawi się „Ogląda znalezisko”, możesz wejść w zbliżenie, żeby ocenić podniesienie. Jeśli chcesz ocenić [dalsze użycie przedmiotu](CreatureObjects.md), poczekaj, aż krowa go wypuści.

## Jak zapada decyzja

[TickCalf](../Source/ProjectEden/Calf.cpp) oddziela decyzje o ruchu, naukę, fizykę smyczy i animację. [TickExperiment](../Source/ProjectEden/CalfExperiment.cpp) sprawdza, czy odpięta krowa może zająć się przedmiotem. W pozostałych chwilach [FCalfMind](../Source/ProjectEden/CalfMind.cpp) planuje swobodne zachowania. Zwykła komenda gracza i podejście do uwięzi korzystają z tej samej siatki nawigacji, ale mają własną trasę. Rozpoczęty bieg może ustąpić miejsca wykonaniu poznanego cudu. Próba narysowania znaku sama w sobie nie zatrzymuje krowy.

| Sytuacja | Wybór |
|---|---|
| Ruch w pobliżu | Spojrzenie może się zmienić w trakcie biegu. Przy obrocie do 22,5° do śledzenia wystarczą oczy i szyja. Na zakręcie głowa wyprzedza zmianę kierunku. |
| Mieszkaniec pracuje lub niesie towar | Krowa sprawdza widoczność, wybiera punkt obok człowieka i może zmienić trasę, jeśli osoba odejdzie. Przestaje śledzić osobę podniesioną przez gracza. |
| Wyprawa | Z dwunastu kierunków wybiera przejście, uwzględniając wysokość terenu, wolne miejsce i ostatnie sześć przystanków. W pobliżu granicy obszaru rośnie znaczenie powrotu. |
| Kamień, kostka lub miś | Po [podniesieniu i obejrzeniu](CreatureGrasp.md) krowa może odłożyć przedmiot, zabrać go w okolice miejsca odpięcia albo rzucić na wolny teren. Wybór zależy m.in. od wcześniejszych prób, pokazów i ocen. |
| Stos i głód poniżej 40% | Krowa może podnieść zboże lub drewno i odłożyć porcję albo zanieść ją do spichlerza, jeśli jest w nim miejsce. Niedobór danego zasobu sprzyja dostawie. |
| Stos i głód od 40% | Krowa zbliża się do zboża i sprawdza stos ponownie w chwili ugryzienia. Pobiera najwyżej porcję odpowiadającą brakującej energii. Własne jedzenie nie uszczupla spichlerza ani racji na placu modlitw. |
| Zmęczenie od 40% | Po zatrzymaniu krowa odpoczywa aż do wyzerowania zmęczenia. Krótsze przerwy w wędrówce mogą wystąpić wcześniej. |

## Co jest przybliżeniem

[Dane instalacji PL i porównanie repozytoriów](CreatureMindData.md) opisują źródła, potrzeby i działania. Eden stosuje własny wybór spośród dostępnych czynności. Do strojenia przyjęto kontrolę otoczenia co 0,2 s, zainteresowanie mieszkańcami do 29 m, zwykłe wyprawy w promieniu około 36 m, odstęp około 5,4 m od mieszkańca i zmianę preferencji zwykłej czynności po ocenie o 0,22. [Poszukiwanie przedmiotów](CreatureObjects.md) ma osobne zasięgi i [reguły uczenia](../Source/ProjectEden/CalfExperience.cpp). Prędkość bazowa 7,2 m/s pochodzi z wcześniejszego sterowania Eden. Nie odtworzono pełnego systemu planowania z Black & White. Po wznowieniu gry krowa korzysta z wcześniejszych doświadczeń, ale zaczyna z nowym stanem ciała i otoczenia.

## Gdzie diagnozować problem

- Jeśli krowa stoi, w [Tick](../Source/ProjectEden/CalfMind.cpp) sprawdź stan smyczy, kontakt, zajęcie dłoni, oczekiwanie po pokazie i rozdzielenie trasy gracza od trasy własnej. W logu próby `EDEN_MIND_STATE` pole `action` odpowiada kolejności [ECalfAct](../Source/ProjectEden/CalfMind.h).
- Jeśli krowa omija przedmiot, sprawdź w [ConsiderObjects](../Source/ProjectEden/CalfExperiment.cpp) głód, przerwę po posiłku, dostępność trasy i ocenę podniesienia. W logu szukaj kolejno `EDEN_OBJECT approach`, `pick`, `choose` i `release`. Rozpoznaną ocenę przedmiotu potwierdza `EDEN_FEEDBACK`.
- Jeśli głowa lub kopyta nie nadążają, sprawdź [ruch i postawę](../Source/ProjectEden/CalfMotion.cpp), [model](../Source/ProjectEden/CalfVisual.cpp) i [obrożę](../Source/ProjectEden/CalfLead.cpp).
- Jeśli nie działa odtworzenie cudu, zacznij od [warunków lekcji](CreatureLearning.md). W [WantsToCast](../Source/ProjectEden/CalfLearning.cpp) krowa sprawdza cel jeszcze w biegu.
- [TestCalfMind](../Source/ProjectEden/CalfMindCheck.cpp) rejestruje dystans, liczbę biegów i wizyt, czas ruchu głowy, jedzenie, przerwanie przez gracza i wznowienie aktywności. Mierzy także okresy postoju. Zmiany położenia mieszkańców mogą dawać różne przebiegi dla różnych częstotliwości klatek.
