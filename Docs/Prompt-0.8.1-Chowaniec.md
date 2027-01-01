# Project Eden · 0.8.1 · Kontakt z chowańcem

Pracujesz w prywatnym projekcie UE 5.9 na bazie 0.8.0. **Zaimplementuj, uruchom i sprawdź poprawki obecnej krowy.** Gracz ma poczuć rozmiar i siłę chowańca już z wysokości wioski. Po zbliżeniu ma od razu zrozumieć, jak go pogłaskać, skarcić i odczytać jego reakcję. Prowadzenie powinno działać bez zaglądania do klawiszologii.

Zacznij od `PROJECT_STATE.md`, `ROADMAP.md`, `git status`, `AGENTS.md` oraz `Docs/Creatures.md`. Zachowaj bieżące zmiany, w tym pliki nieśledzone. Przed edycją zapisz lokalnie krótką próbę obecnej wersji. Podziel między agentów wygląd i ruch, smycz i wybieranie obiektów oraz dźwięk. W głównym zadaniu połącz sterowanie z kamerą i sprawdź całość. Korzystaj z istniejących systemów. Nie rozszerzaj zakresu o inne zwierzęta, walkę, cuda, rozwój gatunku czy nowe menu.

## 1. Najpierw rozdziel czynności dłoni

W `EdenCamera.cpp`, `CalfInput.cpp` i `CalfGesture.cpp` usuń zależność rysowania od przytrzymania i zwolnienia PPM. Rozdziel swobodny ruch dłoni, prowadzenie, regulację smyczy, podawanie pokarmu i zbliżenie. Jedno wejście może wykonać tylko jedną czynność. Sprawdź też `TickSupply`, które obecnie dostaje stan PPM osobno.

| Sytuacja | Oczekiwane działanie |
|---|---|
| Pusta dłoń nad terenem | Narysowanie kwadratowej spirali samym ruchem myszy przywołuje smycz nauki i pokazuje małe wzory przy dolnej prawej krawędzi. |
| Wybór lub zmiana smyczy | Zaokrąglone E wybiera naukę, serce współczucie, pionowy zygzak agresję. Wszystko bez klikania, w tym zmiana podczas prowadzenia. Zmiana rodzaju nie kasuje uwięzi ani jej długości. |
| PPM na krowie bez niesionego przedmiotu | Wejście w osobne zbliżenie. Zachowaj aktywną smycz i miejsce przywiązania. |
| PPM ze zbożem nad krową | Zachowaj karmienie, animację, możliwość odmowy i bilans ziarna. |
| Smycz w ręce | PPM na ziemi oznacza chód, dwa kliknięcia bieg. Podwójny PPM na budynku lub drzewie przywiązuje chowańca. |
| Smycz przywiązana | PPM na linie skraca ją do wskazanego miejsca. Przeciągnięcie liny z PPM reguluje długość. Podwójny PPM na tym samym obiekcie oddaje koniec do ręki. |
| Klawisz L | Przy uwięzi przejmij koniec, przy prowadzeniu puść smycz, przy wolnym chowańcu weź ostatni rodzaj. Zachowaj potrząśnięcie dłonią jako sposób puszczenia trzymanej smyczy. |

Próbkuj położenie wskaźnika w krótkim buforze czasowym. Rozpoznawaj pełny znak po domknięciu lub krótkim wyhamowaniu, z tolerancją na krzywe linie, różne rozmiary i tempo. Wykorzystaj istniejące próbkowanie po długości ścieżki. Dopiero pewny znak wywołuje pojedynczą reakcję. Stosuj krótki zanikający ślad przy świadomym rysowaniu. Zwykłe wskazywanie obiektów nie może stale malować ekranu. Czyść bufor przy ruchu kamery, przeciąganiu, użyciu przycisków, pauzie, zmianie trybu i programowym przestawieniu kursora. Rozróżnij zygzak od potrząśnięcia na boki.

## 2. PPM ma otwierać kontakt z krową

Zachowaj pod klawiszem 9 zwykły podgląd. Dla PPM zapamiętaj pełną pozę kamery i płynnie dojedź przed chowańca. Krowa przystaje i spogląda na dłoń. Pokaż oczy, uszy, pysk, obrożę i brzuch. Sprawdź kadr przy ścianie, drzewie i na zboczu. Usuń przesłonięcia przez dobór kąta i odległości. Nie teleportuj krowy. Po puszczeniu PPM zbliżenie pozostaje aktywne. Kolejny PPM lub Esc przywraca poprzedni widok i sterowanie. Pierwsze Esc nie otwiera równocześnie pauzy.

- Zacznij przyjmować dotyk po ustabilizowaniu kadru i pierwszym zwolnieniu przycisku. W zbliżeniu wystarczy ruch myszy. Dłoń dotyka powierzchni ciała. Zablokuj polecenia świata, rysowanie znaków i potrząśnięcie smyczą.
- Spokojne, powtarzane przesunięcia po głowie lub brzuchu nagradzają. Wyraźny szybki zamach w bok z kontaktem karci raz. Oceń kierunek, przebytą drogę, czas i kontakt. Pomijaj pojedyncze skoki kursora, powrót dłoni po zamachu oraz ruch poza sylwetką. Zapewnij krótką przerwę między reakcjami.
- W chwili dotyku skoordynuj palce, spojrzenie, powieki, uszy, ciężar tułowia i głos. Przy głaskaniu krowa nadstawia głowę i rozluźnia barki. Po skarceniu cofa głowę i reaguje zgodnie z kierunkiem ruchu.
- Tylko w zbliżeniu pokaż **Obrażenia, Głód i Zmęczenie** w procentach oraz dwukierunkową skalę bieżącej oceny. Zostaw twarz i obszar dotyku odsłonięte. Wartości pochodzą ze stanu symulacji. Wykorzystaj `Hunger`, dodaj brakujące stany, powiąż zmęczenie z wysiłkiem i odpoczynkiem. Przy braku źródła obrażeń prawidłowe jest 0%. Nie utożsamiaj skarcenia z utratą zdrowia ani chwilowej oceny z trwałą więzią.
- Obecne 3 s po posiłku łatwo stracić na ruch kamery. Jeśli gracz wszedł w kontakt na czas, zachowaj ocenianą czynność na czas przejścia i pierwszej świadomej reakcji. Jeden posiłek może zmienić preferencję tylko raz. Wyjście, kolejna czynność i ponowne wejście nie mogą ponownie ocenić tej samej porcji.

## 3. Smycz ma wyznaczać rzeczywisty zasięg

W `Calf.cpp` kotwicą jest dziś wyłącznie drzewo, a `CalfLead.cpp` rysuje odcinek z ugięciem. Dodaj rzeczywisty punkt mocowania, długość swobodną, aktualne naprężenie i stan uchwytu. Z tej samej krzywej wyznaczaj widoczny przebieg oraz trafienie kursora w linę.

1. Zinwentaryzuj typy zabudowy na wyspie. Uwzględnij **każdy budynek**, w tym spichlerze, domy, budynki specjalne i obiekty poza aktywną osadą. W `Scenery.cpp` część obiektów pomija kolizję `bSolid`. Sprawdź także wieloczęściowe obiekty. Samo `Village->Homes` nie zapewni pełnego pokrycia.
2. Wybieraj najbliższą widoczną powierzchnię pod kursorem. Mocuj koniec na dostępnej stronie obiektu, prowadź do osiągalnego miejsca na zewnątrz. Zachowaj obsługę drzew. Upewnij się, że podwójny PPM na spichlerzu nie pobiera zapasów, a po odłożeniu smyczy spichlerz znowu działa.
3. Uwiązana krowa powinna móc chodzić w obrębie dostępnego terenu. Przy skróceniu wraca krokami, po wydłużeniu dociera dalej. Nadmiar liny zwisa, pod obciążeniem lina prostuje się i sprężyście ustępuje. Przy granicy krowa wyhamowuje i przenosi ciężar ciała. Ogranicz rozciąganie. Unikaj szarpnięć, przenikania przez budynek i podłoże oraz przeciągania krowy przez przeszkody.
4. Zmiana długości nie przesuwa punktu mocowania. Po utracie obiektu bezpiecznie zwolnij smycz. Po przejęciu końca do ręki przywróć prowadzenie. Przerwanie przeciągania nie może pozostawić zablokowanego kursora.

## 4. Więcej majestatu i szybsza reakcja

Zachowaj młodą, łaciatą krowę Project Eden. W `CalfVisual.cpp` popraw przede wszystkim sylwetkę czytelną na tle domów i mieszkańców. Sprawdź skalę w tym samym kadrze przed i po. Wzmocnij obręcz barkową, kark, przedramiona i oparcie kopyt. Zmniejsz wrażenie plastikowej maskotki przez spójne przejścia między bryłami, subtelne zróżnicowanie sierści, rogów i wilgotnego pyska oraz bardziej skupione spojrzenie. Materiały obroży powinny różnić się także z daleka. Boski charakter buduj skalą, postawą i świadomą reakcją na gracza. Bez aureoli, świecących oczu, run i stałych cząsteczek.

Zmierz obecną prędkość na prostej i po nawrocie. Bazowe wartości w `TickCalf` to 247 i 520 cm/s przed wpływem nastroju i skrętu. Jako **pierwszą próbę strojenia** przyjmij 370 cm/s w chodzie i 720 cm/s w biegu. Na tej samej prostej 20 m przy neutralnym nastroju skróć czas dojścia o minimum 25% dla obu poleceń. Sprawdź też reakcję ze startu i z obrotu o 180°. Dopasuj długość wykroku, rytm kopyt, pracę miednicy, hamowanie i bezwładność barków. Kopyto w fazie podparcia pozostaje na ziemi. Po zmianie skali zaktualizuj strefy dotyku, pysk, obrożę, nawigację i kamerę.

## 5. Dźwięk ma prowadzić gracza

Rozbuduj `CalfSound.cpp` i obecny mikser. Jako odniesienie dla tempa, dynamiki i perspektywy potraktuj interakcje z pierwszego Black & White. Opracuj własne brzmienia lub wykorzystaj odpowiednie materiały dostarczone przez użytkownika do tego celu. Nie kopiuj cudzych nagrań. Zadbaj o głębszy, oddechowy głos młodego, dużego zwierzęcia i o naturalne różnice między powtórzeniami.

- Rysowanie ma delikatnie reagować na prędkość dłoni. Trafiony znak dostaje pojedyncze potwierdzenie i odgłos wybranej smyczy. Swobodny ruch kursora pozostaje cichy.
- Rozróżnij zapięcie, tarcie liny, narastające naprężenie i puszczenie. Płynnie wyciszaj tarcie po zatrzymaniu, również po utracie kotwicy.
- Zgraj uderzenia kopyt z kontaktem z gruntem. W zbliżeniu wyróżnij oddech, pomruk przy głaskaniu i krótką reakcję po skarceniu. Wróć płynnie do perspektywy wioski. Bez dodatkowej muzyki i współczesnych sygnałów menu.

## 6. Odbiór w działającej grze

Najpierw testy importerów, potem kompilacja, render w edytorze i pakiecie Win64 według `Docs/Build.md`. Rozszerz `CalfCheck.cpp` i `AudioCheck.cpp`. Przetestuj pełną obsługę wejścia, w tym klatki z puszczonym PPM. Dzisiaj `EdenCamera.cpp` przekazuje też brak wciśnięcia jako zwolnienie. Samo wywołanie funkcji rozpoznawania kształtu nie sprawdza działania w grze.

| Próba | Warunek odbioru |
|---|---|
| Gesty przy 30, 60 i 120 FPS | Spirala, E, serce i zygzak działają bez przycisku. Sprawdź niedokładne znaki, różne rozmiary i tempo. Minuta zwykłego wskazywania, obracania i zbierania bez przypadkowej zmiany smyczy. |
| Posiłek i dotyk | Podaj zboże, kliknij krowę, odczekaj bez ruchu, pogłaszcz i wyjdź. Powtórz z karceniem. Ocena następuje dopiero po kontakcie. Sprawdź pojedynczą zmianę preferencji i powrót kamery. |
| Kotwice | Sprawdź automatycznie wszystkie typy budynków, ręcznie co najmniej dom, spichlerz, budynek specjalny i drzewo. Skróć i wydłuż linię, zmień rodzaj smyczy, przejmij koniec, usuń kotwicę w teście. |
| Wygląd i ruch | Obejrzyj ujęcia przed i po w wiosce, w profilu podczas biegu oraz w zbliżeniu przy ścianie. Podaj czasy na 20 m i po nawrocie. |
| Dźwięk i regresje | Odsłuchaj nagranie z miksera podczas rzeczywistej interakcji. Sprawdź synchronizację, nakładanie próbek i ciszę po wyjściu. Powtórz EdenSupplyTest, EdenVillagerHandTest, EdenEconomyTest i EdenMenuTest. |

Zaktualizuj pomoc w grze, `README.md`, `Docs/Creatures.md`, `Docs/Audio.md`, stan projektu, wersję i historię zmian. Zostaw działający pakiet uruchamiany przez `Play.cmd`. W odpowiedzi po polsku podaj sterowanie, wyniki pomiarów, sprawdzone typy budynków i pozostałe ograniczenia. Rozróżnij weryfikację automatyczną od ręcznej i odsłuch od samego pomiaru sygnału.

### Podstawa decyzji

[Instrukcja Black & White na PC](https://www.mogelpower.de/manuals/Black_and_White_Handbuch.pdf), strony drukowane 16–18 i 37, opisuje statystyki, nagradzanie, obsługę smyczy i jej długości. [Poradnik Creature FAQ](https://www.supercheats.com/pc/walkthroughs/blackandwhite-walkthrough01.txt), część „The Leashes”, omawia znaki i prowadzenie. Instrukcja opisuje przytrzymanie przycisku akcji przy kontakcie. W Eden celowo wybieramy pojedynczy PPM do trwałego zbliżenia i rysowanie bez przycisków zgodnie z życzeniem gracza. Konkretne szybkości i kryteria czasowe są założeniami tej iteracji.
