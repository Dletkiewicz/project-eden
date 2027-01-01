# Project Eden 0.6.0 · Dźwięk pierwszej wyspy

Przejmujesz rozwój prywatnego projektu Project Eden w Unreal Engine 5.9. Baza funkcjonalna to 0.5.0 „Żywa wioska”. Pracuj autonomicznie od analizy danych przez implementację po odsłuch wersji Win64 uruchamianej z Play.cmd.

## 1. Kierunek artystyczny i zakres

Project Eden ma być wiernym remasterem Black & White z 2001 roku. Obowiązuje zasada użytkownika „żadnych nowości”. Zachowaj charakter nagrań, rytm zdarzeń, proporcje głośności, perspektywę i ciszę. Modernizuj techniczną stronę odtwarzania tylko tam, gdzie pomaga zachować te cechy.

Używaj oryginalnych nagrań udostępnionych przez użytkownika w jego lokalnej instalacji Complete Collection. Zakres obejmuje wyłącznie sytuacje dostępne już w pierwszej wyspie Eden. Nie dodawaj mechanik, nowych obiektów, sekwencji fabularnych, powiadomień, komentarzy narratora, własnych głosów, współczesnych efektów interfejsu ani dodatkowej muzyki. Nie wprowadzaj budowania, remontów, pogody, cyklu dnia, chowańca, cudów ani moralności, żeby uruchomić znalezione nagranie.

**Próba odbiorowa.** Po uruchomieniu Play.cmd wybieram Graj. Zbliżam się do wioski, wskazuję i podnoszę człowieka, odkładam go, przenoszę się do lasu, wyrywam drzewo, dostarczam je do spichlerza i wracam nad zatokę. Słucham, co zmienia się przy zbliżeniu kamery, a co pozostaje w tle. Każdy słyszalny element powinien dać się uzasadnić materiałem źródłowym. Zachowaj również momenty, w których oryginał milczał.

## 2. Rozpoznanie i organizacja pracy

Zacznij od PROJECT_STATE.md, ROADMAP.md, git status i git log -1. Przeczytaj AGENTS.md, CHANGELOG.md, README.md, Docs/Architecture.md, Docs/Formats.md, Docs/Fidelity.md, Docs/Village.md, Docs/Build.md i Docs/Trees.md. Sprawdź bieżący stan plików, także nieśledzonych. Zmiany 0.5.0 mogą nadal znajdować się wyłącznie w katalogu roboczym. Zachowaj je.

Rozdziel niezależne zadania między subagentów w granicach dostępnych miejsc. Przed rozpoczęciem uzgodnij wspólny identyfikator próbki, format manifestu i sposób przekazywania zdarzeń. Proponowany podział obejmuje odczyt banków, ustalenie powiązań z grą, odtwarzanie przestrzenne w UE oraz testy i odsłuch. Główny agent odpowiada za integrację, ostateczny dobór nagrań i weryfikację. Nie twórz kilku importerów tego samego formatu.

## 3. Inwentaryzacja lokalnych nagrań

Ustal katalog gry przez istniejącą konfigurację narzędzi i parametr --game. Katalog Audio w sprawdzonej instalacji zawiera 112 banków SAD. W SFX jest 28, w Dialogue 7, w Music 77. Zweryfikuj te liczby w bieżącym środowisku. Zacznij od Tools/inventory.py i jego funkcji directory. Istniejący skaner odczytuje granice sekcji. Nie zakładaj, że dekoduje próbki.

| Materiał do sprawdzenia | Co ustalić |
|---|---|
| Audio/SFX/Game/InGame.sad | Chwyt, wyrywanie, upuszczanie, zderzenia, praca i pozostałe działania dostępne w Eden |
| Audio/SFX/Atmos/ocean.sad i shore.sad | Różnica pomiędzy otwartą wodą i linią brzegową |
| Audio/SFX/Atmos/country.sad, wind.sad i high.sad | Tło lądu, wiatr i ewentualny związek z wysokością obserwacji |
| Audio/Dialogue/villagers.sad | Warianty głosów, reakcje, sytuacje, język i warunki uruchomienia |
| Audio/SFX/Script/Scriptsfx.sad i ScriptSfxEnum.h | Powiązania identyfikatorów ze skryptami. Oddziel efekty misji od zwykłej rozgrywki |
| Audio/Music | Istniejące lokalne nagrania oraz dowody, kiedy i gdzie są odtwarzane |

Nazwy banków wyznaczają miejsca poszukiwań. Nie przesądzają, jaki dźwięk ma zagrać. Nie uruchamiaj automatycznie wszystkich banków Atmos. Nie traktuj editor.sad jako banku menu bez potwierdzenia.

W sprawdzonej instalacji 98 banków ma trzy sekcje kontenera LiOnHeAd, a 14 ma sześć. W jednym z tych 14 kolejność sekcji dodatkowych jest inna. Rozpoznawaj sekcje po nazwie. Zweryfikuj LHFileSegmentBankInfo, LHAudioWaveData i LHAudioBankSampleTable oraz występujące opcjonalnie LHAudioAnimArrayTable, LHAudioListViewText i LHAudioWaveNumTable. Nie zakładaj z góry kodeka, długości rekordu, numeracji, sposobu liczenia przesunięć ani znaczenia pól.

## 4. Jak rozstrzygać, co naprawdę słychać

Najpierw zbuduj lokalny katalog nagrań i mały zestaw odsłuchowy. Porównaj metadane, dostępne lokalne skrypty i tabele, odsłuch próbek oraz dostępne nagrania referencyjne użytkownika. Przy porównaniu odnotuj kontekst, odległość kamery, moment rozpoczęcia, długość, nakładanie i wygaszanie. Nie uruchamiaj oryginalnej gry w sposób mogący zmienić jej profil, zapis, ustawienia lub rejestr.

W Saved/AudioAudit.json zapisz dla każdego zdarzenia jego stan, bank, identyfikator, źródło potwierdzenia i ewentualną niewiadomą. Rozróżnij cztery sytuacje.

1. **Potwierdzone** — znane nagranie i kontekst. Podłącz je do właściwego zdarzenia.
2. **Częściowo potwierdzone** — znana funkcja nagrania, nieznane np. tłumienie lub odstęp. Użyj ostrożnego, opisanego przybliżenia technicznego i oddziel je od faktów.
3. **Nieustalone** — istnieje podejrzany plik, ale brak dowodu na jego użycie w danej sytuacji. Pozostaw go do odsłuchu diagnostycznego.
4. **Potwierdzona cisza lub funkcja poza zakresem** — nie odtwarzaj efektu.

Brak nagrania porównawczego nie oznacza potwierdzonej ciszy. Nie deklaruj zgodności 1:1 na podstawie samego brzmienia próbki. Gdy jedno przypisanie pozostaje niejasne, kontynuuj pozostałe prace. Nie dodawaj zamienników z internetu, generatorów, bibliotek stockowych ani własnej syntezy.

## 5. Import i odtwarzanie

- Rozszerz narzędzia Pythona o sprawdzany odczyt banków, indeks próbek, selektywny import i testy. Waliduj rozmiary, zakresy, liczbę rekordów, kanały, częstotliwość próbkowania, długość i punkty pętli. Błędny rekord nie może prowadzić do odczytu poza sekcją ani podmiany kolejnych identyfikatorów.
- Zachowaj źródłową barwę, dynamikę, tempo, wysokość, stereo i różnice głośności. Unikaj kolejnego kodowania stratnego, odszumiania, automatycznej normalizacji każdej próbki oraz losowego przestrajania głosów. Nie zapętlaj ciszy technicznej, jeżeli istnieją potwierdzone punkty pętli.
- Dobierz najprostszy mechanizm UE zapewniający poprawne odtwarzanie w edytorze i Win64. Krótkie efekty przygotuj przed interakcją. Długie nagrania odczytuj oszczędnie. Podczas chwytu, zderzenia lub wejścia do wioski nie skanuj banku ani nie dekoduj dużego pliku na wątku gry.
- Dla muzyki korzystaj wyłącznie z dostępnych, uprawnionych do użycia lokalnych nagrań użytkownika. Odtwarzaj je w potwierdzonych kontekstach. Nie pobieraj utworów, nie rekonstruuj brakujących fragmentów, nie twórz aranżacji ani stałego tła z przypadkowo wybranego utworu. Zachowaj przerwy. Nie uruchamiaj muzyki przypisanej do nieobecnych wydarzeń.
- Brak opcjonalnego pliku lub urządzenia audio ma pozostawić grę sprawną. Zapisz konkretną diagnozę bez zalewania logu. Test wymagający działającego dźwięku musi jednak zgłosić brak możliwości weryfikacji.

## 6. Integracja z istniejącą wyspą

### Perspektywa i otoczenie

Prześledź AEdenCamera::UpdatePose, rzeczywiste położenie oka, punkt obserwacji i odległość Arm. Porównaj odsłuch tej samej sceny przy gruncie, nad dachami i w panoramie. Sprawdź, czy dla danego rodzaju nagrań oryginał wiązał odsłuch z kamerą, obserwowanym fragmentem terenu czy konkretnym obiektem. Nie dopuść do utraty całej wioski w miksie tylko dlatego, że kamera znajduje się wysoko.

Użyj istniejącego FIslandGrid, poziomu morza, przebiegu wybrzeża i danych aktywnych osad. Sprawdź przejścia ocean–brzeg–ląd oraz wioska–las. Oddziel ciągłe tło od pojedynczych odgłosów. Przejazd wzdłuż brzegu nie może co klatkę restartować fal. Przeskok między widokami 2, 6, 7 i 8 nie powinien zostawiać brzmienia poprzedniej lokalizacji ani powodować trzasku.

### Dłoń, drzewa, płoty i skały

Prześledź EdenHand.cpp, HandInput.cpp, TreePull.cpp, RockBreak.cpp i VillageInteraction.cpp. Punkty poniżej są kandydatami do porównania z materiałem źródłowym. Nie dopisuj osobnego efektu do każdej fazy bez potwierdzenia.

- Rozróżnij wskazanie, udany chwyt, przenoszenie, odłożenie, rzut i rzeczywisty kontakt z podłożem. Pudło kursora nie uruchamia dźwięku chwytu.
- Przy wyrywaniu drzewa sprawdź relację dźwięku z zamknięciem dłoni i momentem puszczenia korzeni. W AEdenCamera::PullTree przejście bUprooted przy TreeBreakTime występuje raz. Użyj go jako punktu synchronizacji, jeżeli nagranie odpowiada wyrwaniu. Jeśli jeden klip obejmuje również fazę naprężenia, zsynchronizuj charakterystyczny fragment z animacją. Nie nakładaj drugiego trzasku.
- Rozdziel RockHit i udane SplitRock. Jedno uderzenie nie może uruchomić tego samego efektu wielokrotnie przez serię kontaktów Chaos. Toczenie, delikatne odłożenie oraz uderzenie rozłupujące porównaj osobno.
- Dostawę drzewa powiąż z wynikiem OfferTree. Odrzucona dostawa nie może zabrzmieć jak przyjęta. Nie dodawaj sygnału nagrody bez odniesienia w oryginale.

### Mieszkańcy i gospodarka

Prześledź VillageSimulation, VillagerMovement, VillagerVisual, VillageEconomy, VillageFamily i VillageRuntime. Sprawdź kroki, pracę siekierą, zbiory, łowienie, podnoszenie ładunku, rozładunek, rozmowy i reakcje na dłoń. Zidentyfikuj, które z tych sytuacji oryginalna gra faktycznie udźwiękawiała indywidualnie, a które były częścią tła.

Jeśli efekt jest związany z ruchem, synchronizuj go z kontaktem stopy, narzędzia lub ładunku. Nie uruchamiaj go co krok symulacji ani przy każdej aktualizacji siatki. Rozpoczęcie marszu do drzewa nie jest uderzeniem siekierą. Przerwanie zadania, utrata celu, podniesienie postaci i reset muszą zatrzymać właściwe źródła.

Zachowaj oryginalny język i funkcję kwestii. Nie mieszaj dialogów samouczka z odgłosami mieszkańców. Rozpoznaj warianty i ograniczenia powtórzeń. Przy dużej grupie mieszkańców dobieraj słyszalne źródła według odległości, znaczenia i dowodów z odsłuchu. Nie nakładaj kilkudziesięciu identycznych głosów w jednej klatce.

### Menu, pauza i reset

Sprawdź EdenMenu.cpp oraz zachowanie po Graj, Esc, Wznów, Backspace i Wyjdź. Nie projektuj nowego menu. Oddziel dźwięki świata od dźwięków interfejsu tylko w zakresie potrzebnym do wiernego zachowania. Po wznowieniu nie odtwarzaj kolejki zaległych kroków ani uderzeń. Po resecie nie zostawiaj zdublowanych pętli.

## 7. Architektura i bezpieczeństwo danych

Utrzymaj rozdział symulacji i prezentacji. Sygnały dźwiękowe mogą czytać zdarzenia, pozycje i stabilne ID. Nie modyfikuj decyzji AI, obliczeń fizyki, rezerwacji, czasu ani generatora losowego symulacji. Jeżeli potrzebny jest wybór wariantu, użyj oddzielnego stanu audio. Nie twórz aktywnego komponentu dźwięku dla każdego obiektu wyspy. Ogranicz liczbę jednoczesnych źródeł i zwalniaj je po zakończeniu.

Complete Collection pozostaje źródłem tylko do odczytu. Nie zmieniaj Light, BW-Light-Tools, profili, zapisów ani rejestru. Nie obchodź zabezpieczeń. OpenBlack może służyć wyłącznie jako odniesienie do formatów. Nie kopiuj ani nie linkuj jego implementacji. Sprawdź pochodzenie i licencję każdej zależności.

Prywatne dane i pochodne przechowuj wyłącznie w Content/Local, Content/Generated i Saved. Pakiet lokalny trzymaj w Builds. Nie umieszczaj banków, nagrań, fragmentów nagrań, zrzutów, lokalnych tabel, konfiguracji ani buildów w Git lub LFS. Nie wysyłaj ich do usług zewnętrznych. Testy parsera w repozytorium oprzyj na sztucznych danych. Nie publikuj projektu.

## 8. Testy i odsłuch

Najpierw testy importerów, potem kompilacja ProjectEdenEditor i ProjectEden Win64 Development, następnie rzeczywisty render i odsłuch. Zachowaj działające testy 0.5.0. Tools/Eden.ps1 oraz Tools/TestVillage.ps1 używają w obecnych próbach -NoSound. Pozostaw te regresje i dodaj osobne uruchomienia audio **bez -NoSound**. Sprawdź, czy mikser faktycznie tworzy sygnał przy użytych parametrach startowych.

| Próba | Warunek zaliczenia |
|---|---|
| -EdenAudioTest | Poprawny odczyt banków, właściwe próbki, kanały, początek i koniec odtwarzania. Błędne dane i brak urządzenia są obsłużone |
| -EdenAudioTour | Ta sama trasa nad oceanem, brzegiem, wioską i lasem w kilku przybliżeniach. Prawidłowe przejścia i brak osieroconych pętli |
| -EdenAudioHand | Udany i nieudany chwyt, wyrwanie, ponowny chwyt, odłożenie, rzut, rozłupanie skały, przyjęcie i odmowa dostawy oraz przeniesienie człowieka |
| -EdenAudioVillage | Praca, rozmowy i przerwanie zadań z bliska i z daleka. Zgodny bilans symulacji z dźwiękiem i bez niego przy tym samym ziarnie i czasie |
| -EdenAudioLifecycle | Menu, pauza, wznowienie, reset i wyjście. Brak podwójnych pętli, narastania liczby źródeł i zaległych zdarzeń |
| -EdenAudioStress | 44, 55, 100, 250 i 500 osób. Porównanie CPU, pamięci, liczby głosów, p95 i p99 czasu klatki z dźwiękiem i bez, w identycznych warunkach |

Możesz połączyć scenariusze w jednym narzędziu, jeśli zachowasz osobne wyniki. Sprawdź synchronizację przy 30, 60 i 120 FPS. W przyspieszonej symulacji nie wysyłaj naraz zdarzeń z wielu minut do miksera. Do oceny rytmu, opóźnień i przejść wykonaj również przebieg w tempie 1×.

**Obowiązkowo odsłuchaj wynik.** Nagraj lokalnie wyjście miksu gry w edytorze i pakiecie Win64, najlepiej bez przechwytywania innych aplikacji. Nie zmieniaj głośności systemu. Porównaj odsłuch oryginalnej próbki z jej odtworzeniem w scenie, a gdy masz dostępną referencję z rozgrywki, również cały kontekst. Wskaż ewentualne trzaski, przesterowanie, zapętlenia, zbyt częste głosy, nadmierne tłumienie, przesunięcia względem animacji i nieprawidłową panoramę. Popraw problemy i powtórz odsłuch. Sam wpis PLAY w logu, niezerowy poziom sygnału ani wykres nie zastępują odsłuchu. Jeśli nie masz możliwości słuchania, oddziel pomiary techniczne od niezweryfikowanej jakości.

## 9. Dostarczenie

Uruchom Play.cmd z normalnym dźwiękiem. Sprawdź, czy gotowy pakiet ma dostęp do wymaganych zasobów bez uruchamiania edytora. Nie kończ na samym parserze, katalogu nagrań, kodzie bez podłączonych zdarzeń ani kompilacji. Jeśli któryś bank pozostaje nierozpoznany, dokończ pozostałe niezależne elementy i wskaż dokładną lukę.

Dokumentuj po polsku, kod i identyfikatory pisz po angielsku. Utwórz Docs/Audio.md z opisem importu, zasad mapowania, testów i ograniczeń. Aktualizuj PROJECT_STATE.md po każdym etapie. Utrzymuj ROADMAP.md, CHANGELOG.md i SemVer. Wersję 0.6.0 oznacz jako gotową dopiero po weryfikacji. Nie usuwaj wcześniejszych zmian użytkownika.

W raporcie końcowym podaj, czego można posłuchać po uruchomieniu gry, które powiązania potwierdzono, które parametry przybliżono, co pozostawiono bez dźwięku i dlaczego. Podaj wyniki testów, pomiary, ocenę odsłuchu i krótką trasę do samodzielnego porównania. Nie proponuj nowych mechanik.
