# Budowanie i kontrola na Windows

## Aktualizacja do 0.20.0

Zachowaj kopię EXE, PDB, PAK i osobno SaveGames zgodnie z procedurą 0.19.0. Zbuduj oba targety Development. Uruchom poniższe próby w osobnych procesach. Poczekaj na końcowy wpis PASS każdej próby. Log pakietu znajduje się w `Builds/Windows/ProjectEden/Saved/Logs`.

```powershell
.\Play.cmd -EdenBrainTest -EdenEducation -unattended
.\Play.cmd -EdenBrainTest -EdenPlanTest -unattended
.\Play.cmd -EdenBrainTest -EdenSoak -unattended
.\Play.cmd -EdenBrainTest -EdenSoak -EdenScarce -unattended
.\Play.cmd -EdenLearningTest -EdenMentorTest -UseFixedTimeStep -FPS=60 -unattended
.\Tools\TestBrain.ps1 -Hz 60
```

Powtórz TestBrain przy 30 i 120 Hz. Wymagaj `EDEN_FORECAST PASS` oraz `EDEN_BRAIN_QA PASS`. [Próby i wyniki](CreatureEducation.md)

## Aktualizacja do 0.19.0

1. Uruchom `python Tools/check_docs.py` i `python -m unittest discover -s Tools`. Do odczytu [czasów chwytu](CreatureGrasp.md) potrzebne jest lokalne Data.zip. Testy są pomijane, gdy odpowiednie dane nie są dostępne.
2. Przebuduj ProjectEdenEditor i ProjectEden Win64 Development. Procedura aktualizacji bez zmiany zasobów jest taka jak [w 0.17.0](#aktualizacja-do-0170). Dla 0.19.0 porównaj zawartość UFS i DefaultGame.ini z 0.18.0. Przed podmianą zachowaj EXE, PDB i PAK. Zachowaj też katalog `Builds/Windows/ProjectEden/Saved/SaveGames`, gdy wymieniasz lub czyścisz build. [Profile i odzyskiwanie](CreatureMemory.md).
3. Uruchom `Tools/TestBrain.ps1 -Hz 30`, następnie powtórz z 60 i 120. Przełącznik `-EditorRoot <katalog_UE>` wybiera edytor. W katalogu MemoryQA danego wariantu powstaje osobny katalog przebiegu. Oczekuj `EDEN_BRAIN_QA PASS` po czterech procesach. Pierwszy test sprawdza widoczny pokaz, zwrot drewna po przerwaniu, częściową dostawę, fizyczny rzut kamieniem, oba gesty, rozliczenie 186 jednostek zboża i zapis wiedzy. W drugim procesie te same warunki mają prowadzić do rzutu bez doświadczeń i odłożenia po wczytaniu skarcenia. Pozostałe próby sprawdzają kopię i ochronę nowszej wersji. Skrypt izoluje pliki i zachowuje wcześniejszy profil testowy.
4. Uruchom `Play.cmd -EdenBrainTest -EdenFieldTrip -EdenRequireCitadel -UseFixedTimeStep -FPS=60 -unattended`. W tym przebiegu nie przestawia się przedmiotów. Oczekuj `EDEN_TRIP PASS` po samodzielnym biegu, chwycie kamienia i powrocie na dostępny grunt w promieniu 8,5 m. Limit błędu między środkiem chwytu i ciałem fizycznym wynosi 25 cm. Próba kończy się najpóźniej po 96 s symulacji.
5. Przygotowanie krótkiego nagrania wymaga pustego katalogu Saved/ChargeFilm pakietu. Użyj `-EdenBrainTest -EdenChargeFilm -UseFixedTimeStep -FPS=30 -unattended` z dźwiękiem deterministycznym jak [w próbie 0.18.0](#aktualizacja-do-0180). Oczekuj 780 klatek z 26 s gry i pliku AudioQA/Charge.wav. Scena pokazowa umieszcza istniejący kamień w pobliżu krowy, potem dodaje stos zboża. Steruje kamerą oraz gestami oceny. Krowa sama decyduje, co podnieść i jak tego użyć. Ten tryb oraz wyprawa z punktu 4 działają bez zapisu.
6. Sprawdź `Tools/TestAudio.ps1 -Suite Mind`, `-Suite Learning`, `-EdenCalfTest` i obsługę luźnych obiektów przez gracza. Przy ocenie wznowienia samodzielności licz również bieg po przedmiot. [Sterowanie i ograniczenia](CreatureObjects.md).

## Aktualizacja do 0.18.0

1. Uruchom `python Tools/check_docs.py` i `python -m unittest discover -s Tools`. W drugiej próbie są też [odczyty parametrów AI](../Tools/test_creature_mind.py). Na komputerze bez zgodnej instalacji PL te trzy testy są pomijane.
2. Przebuduj ProjectEdenEditor oraz ProjectEden dla Win64 Development. Procedura aktualizacji bez zmiany zasobów pozostaje taka jak [w 0.17.0](#aktualizacja-do-0170). Dla 0.18.0 sprawdź różnicę w DefaultGame.ini względem 0.17.0. Przed podmianą zachowaj osobno poprzednie EXE, PDB i PAK. Wykonaj podmianę przy zamkniętym pakiecie. Porównaj sumy plików po skopiowaniu.
3. Uruchom kolejno `Tools/TestAudio.ps1 -Suite Mind` i `Tools/TestAudio.ps1 -Suite Learning`. Każde polecenie sprawdza pakiet przy 30, 60 i 120 FPS. Opcja `-EditorRoot <katalog_UE>` uruchamia te same próby w edytorze. Wyniki w Saved/AudioQA mają prefiksy Win64 lub Editor. Oczekuj `EDEN_MIND PASS`, `EDEN_LEARNING_RULES PASS fast=2/2 classic=9/11 gap=10/51`, `EDEN_LEARNING PASS` oraz miksera bez odrzuconych zdarzeń.
4. Pojedynczy przebieg umożliwia `Play.cmd -EdenMindTest -EdenRequireCitadel -UseFixedTimeStep -FPS=60 -unattended`. Scena trwa 45 sekund czasu gry. [Opis czynności i metryk](CreatureMind.md). Aby sprawdzić poprzednie progi, użyj `Play.cmd -EdenLearningTest -EdenClassicLearning -EdenRequireCitadel -UseFixedTimeStep -FPS=60 -unattended -AudioMixer -DeterministicAudio -ini:Engine:[ConsoleVariables]:au.NeverMuteNonRealtimeAudioDevices=1`.
5. Do zarejestrowania krótkiego przebiegu użyj `-EdenMindTest -EdenChargeFilm -UseFixedTimeStep -FPS=30` z dźwiękiem deterministycznym jak w próbie nauki. Próba trwa 23 sekundy i daje 690 klatek. Poza kontrolowanymi próbami sprawdź też Shift + 9, powrót do ruchu kamery oraz klawisz 9. Sprawdź `-EdenCalfTest` dla smyczy, głaskania i postawy oraz `-Suite Gestures` i `-Suite Miracles` dla rzucania.

## Aktualizacja do 0.17.0

1. W katalogu projektu uruchom `python Tools/check_docs.py`, `python -m unittest discover -s Tools` oraz opcjonalnie `python Tools/creature_research.py` do audytu lokalnych danych. Sprawdź sekcję `cowLearning` w Saved/CreatureResearch.json. Gra nie ładuje tego pliku przy starcie.
2. Przebuduj ProjectEdenEditor i ProjectEden w konfiguracji Win64 Development. Zestaw plików UFS jest taki sam jak w 0.16.1, zmianie ulega tylko numer wersji w DefaultGame.ini. Przy niezmienionych zasobach i ścieżkach można ponownie użyć lokalnego UFS.txt, wypakować nowy pakiet do osobnego katalogu i sprawdzić jego zawartość ze źródłami oraz różnice względem poprzedniej wersji. Po zmianie zestawu zasobów trzeba odświeżyć manifest.
3. Polecenie `Tools/TestAudio.ps1 -Suite Learning` uruchamia w pakiecie trzy próby przy 30, 60 i 120 FPS oraz sprawdza wyniki nauki i mikser. Parametr `-EditorRoot <katalog_UE>` przełącza na edytor. Aby wykonać pojedynczą próbę, uruchom `Play.cmd -EdenLearningTest -EdenRequireCitadel -UseFixedTimeStep -FPS=60 -ForceRes -RenderOffscreen -unattended -AudioMixer -DeterministicAudio -ini:Engine:[ConsoleVariables]:au.NeverMuteNonRealtimeAudioDevices=1`. Powtórz z 30 i 120 FPS w pakiecie oraz w UnrealEditor z projektem i `-game`. Próba wymaga lokalnych banków dźwięku. W logach szukaj `EDEN_LEARNING PASS`, `food=100` i `delivered=704`. W razie błędu sprawdź `EDEN_LEARN check=` i przebieg `EDEN_LESSON`. [Scenariusz](../Source/ProjectEden/CalfLearningCheck.cpp) sprawdza też samodzielne leczenie, przerwanie go, ocenę i brak pobrania mocy gracza. Kadry LearningWatch, LearningFood, LearningMaster, LearningCast, LearningFlight, LearningImpact oraz LearningReport odpowiadają kolejnym etapom. W LearningFlight sprawdź, czy smuga ma miękkie brzegi. Białe prostokąty oznaczają pominięcie maski alfa atlasu.
4. W celu nagrania dodaj `-EdenChargeFilm` do flag próby przy 30 FPS. Użyj pustego katalogu ChargeFilm. Ta wersja próby obejmuje tylko pokaz jedzenia i zbliżenie, a dodatkowe kontrole leczenia są wykonywane w próbie bez nagrywania. Oczekiwane jest `EDEN_CHARGE_FILM PASS frames=480`. Odetnij pierwszą sekundę obrazu i dźwięku jak w [próbie gestów](#aktualizacja-do-0160). Siedem obserwacji przygotowano przed pokazem. Każdy z dwóch następnych rogów otrzymuje zapas mocy na potrzeby testu.
5. Po zmianach wspólnego sterowania i efektów sprawdź także `Tools/TestAudio.ps1 -Suite Gestures`, `Tools/TestAudio.ps1 -Suite Miracles` i `-EdenCalfTest` z parametrami czasu jak wyżej.

## Aktualizacja do 0.16.1

Zastosuj [kroki z 0.16.0](#aktualizacja-do-0160) również przy przejściu z 0.16.0. Odtwórz manifest poleceniem `python Tools/audio_events.py --miracles-only`. Bank po zmianie ma 241 nagrań w 50 grupach. W obu wersjach programu test Gestures sprawdza dodatkowo `EDEN_GESTURE_FREEHAND PASS` i `MiracleCancel row=118`. Testuje 13 ruchów z nierównym czasem klatek, w tym dojazd do S, przerwę w połowie, niezamknięte serce, gesty smyczy oraz ruchy, które nie powinny wybierać czaru. Sprawdza też zwrot mocy za resztę rogu i pojedynczy dźwięk po każdym odwołaniu. W nagraniu po odcięciu rozruchu odwołanie wypada około 8,55 s.

## Aktualizacja do 0.16.0

1. W projekcie z danymi 0.15.1 i lokalnymi archiwami wykonaj `python Tools/gesture_samples.py`, `python Tools/audio_events.py --miracles-only` oraz `python -m unittest discover -s Tools`. Plik Saved/GestureSamples.txt służy wyłącznie do testów i pozostaje poza pakietem. Przebuduj edytor i Win64. W pakiecie UFS odśwież AudioEvents.json i DefaultGame.ini. Gra korzysta z istniejących banków w Saved/ArchiveAudio.
2. Sprawdź `Tools/TestAudio.ps1 -Suite Gestures -EditorRoot <katalog_UE>` i `Tools/TestAudio.ps1 -Suite Gestures`. Skrypt uruchamia `-EdenGestureTest` dla 30, 60 i 120 Hz. Wymaga trafienia 19 wzorców i czterech poprawnych gestów z ruchem dłoni. W logach sprawdź `EDEN_GESTURE PASS`, `MiracleGesture` (35), `MiracleFoodVoice` (4) i `MiracleHealVoice` (6). Obejrzyj GestureSpiral, GestureFood i GestureHeal. Osobno sprawdź `-EdenCalfTest` i `Tools/TestAudio.ps1 -Suite Miracles`.
3. Do parametrów `-EdenChargeFilm` z [sekcji 0.14.0](#aktualizacja-do-0140) dodaj `-EdenGestureTest`. Scena ustawia początkowy zapas blisko kosztu jedzenia, a przed wyborem serca uzupełnia moc i przygotowuje ranną osobę. Dłoń porusza się po testowych ścieżkach z odchyleniami. Próba zapisuje 540 klatek przy 30 FPS i 18 sekund dźwięku z miksera. Do podglądu pomiń pierwszą sekundę obrazu i dźwięku przeznaczoną na wczytanie scenerii. Zwykła rozgrywka wymaga zebrania mocy z modlitw.

## Aktualizacja do 0.15.1

1. Na danych 0.15.0 uruchom `python -m unittest discover -s Tools`, zbuduj edytor i Win64 oraz odśwież konfigurację w pakiecie UFS. Importowane modele, tekstury i materiały pozostają bez zmian.
2. Uruchom `Tools/TestAudio.ps1 -Suite Miracles -EditorRoot <katalog_UE>` i `Tools/TestAudio.ps1 -Suite Miracles`. Dla 30, 60 i 120 Hz sprawdź trzy wpisy `EDEN_PULSE` i końcowy `EDEN_MAGIC PASS`. Skrypt wymaga jednego okręgu w pięciu ujęciach ładowania i rosnącej częstotliwości. W co najmniej dwóch ujęciach bez blasku symbolu lub misy musi wykryć na świeżym obrazie czerwony brzeg w przynajmniej 14 z 24 kierunków. W MagicReady i przy dozowaniu okrąg ma zniknąć.
3. Użyj parametrów `-EdenChargeFilm` z [sekcji 0.14.0](#aktualizacja-do-0140). W tej wersji ujęcia porównują niską, średnią i wysoką moc. Na początku i przy zmianach kamery test ustawia zapas. Pomiędzy ujęciami moc przyrasta dzięki modlitwie. Na końcu widać gotowe serce. Test przechodzi po 330 klatkach. Zwykła rozgrywka nie ma tych skoków mocy.

## Aktualizacja do 0.15.0

1. W projekcie z danymi 0.14.0 uruchom `python -m unittest discover -s Tools`. Wygeneruj od nowa `python Tools/citadel.py` z własnego Data.zip oraz `python Tools/village.py` z lokalnej instalacji. W archiwum potrzebne są też Data/AllMeshes.h, Data/AllMeshes.g3d i Data/Textures/S_SpriteSheet1.raw.
2. Przebuduj edytor i Win64. W pakiecie odśwież UFS z `Citadel.bin`, `Village.json` i konfiguracją. Nie zmieniono shaderów ani gotowanych materiałów względem 0.14.0. Oczekiwane wpisy to `EDEN_CITADEL loaded sections=22 skins=17 triangles=2736` oraz `EDEN_CAST_ART horn=534 heart=310 grain=533 chakra=532 pour=4.00`.
3. Uruchom `-EdenMiraclesTest -EdenRequireCitadel` w obu programach. Obejrzyj MagicHorn, MagicFood, MagicPaused, MagicGrain, MagicMeal i MagicHeal. W pierwszych trzech kadrach porównaj kąt przechylenia rogu, początek i zatrzymanie strumienia oraz stan zapasu. Po stronie Win64 uruchom `Tools/TestAudio.ps1 -Suite Miracles`, `Tools/TestAudio.ps1 -Suite Supply`, `Tools/TestVillage.ps1 -Suite Logic` i grę z `-EdenCalfTest`. W teście magii EDEN_DOSE wymaga 704 jednostek po 120, 240 lub 480 klatkach przy 30, 60 i 120 Hz.
4. Do nagrania dodaj `-EdenCastFilm` do podanej niżej komendy z `-EdenChargeFilm`. Wynik to 360 klatek i 12 sekund nagrania z miksera w tych samych lokalizacjach. Przebieg pokazuje ostatnią część ładowania, podział rogu między spichlerz i plac oraz leczenie. Test ustawia zapas początkowy, uzupełnia go przed wybraniem serca i obniża zdrowie jednej osoby do 30%.

## Aktualizacja do 0.14.0

1. W projekcie z danymi 0.13.0 i własnym `Music.zip` wykonaj `python Tools/audio_events.py --miracles-only`, następnie `python -m unittest discover -s Tools`. Wygeneruj programy edytora i Win64. W pakiecie odśwież manifest `AudioEvents.json` w UFS. Sprawdź obecność `Dialogue/SpellDialogue.sad` i pozostałych banków z `Saved/ArchiveAudio` także w katalogu Saved pakietu.
2. Uruchom `-EdenMiraclesTest -EdenRequireCitadel` w obu programach i `Tools/TestAudio.ps1 -Suite Miracles` w Win64. W 0.14.0 skrypt wymagał przynajmniej dwóch czerwonych obwódek z widocznym otworem na zrzutach MagicCharge, MagicAway i MagicBehind. Od 0.15.1 obowiązuje test pojedynczego okręgu opisany wyżej. Obejrzyj też ujęcia MagicStill i MagicNear. MagicReady pokazuje stan po osiągnięciu kosztu.
3. Do kontroli ciągłego ruchu i polskich głosów uruchom program gry z parametrami poniżej. Scena ustawia początkowy zapas, wybiera jabłko, przenosi kamerę nad agorę i wybiera serce. Test zwykły w punkcie 2 ładuje moc od zera. Wymagany wynik nagrania to `EDEN_CHARGE_FILM PASS`, 330 klatek w `Saved/ChargeFilm` i 11 sekund dźwięku w `Saved/AudioQA/Charge.wav`. Te lokalne pliki diagnostyczne pozostają poza Git.

```text
-EdenChargeFilm -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -ForceRes -AudioMixer -DeterministicAudio -UseFixedTimeStep -FPS=30 -ini:Engine:[ConsoleVariables]:au.NeverMuteNonRealtimeAudioDevices=1
```

## Aktualizacja do 0.13.0

1. Umieść własne `Data.zip` obok `ProjectEden.uproject`. W archiwum muszą być `Data/Citadel/OutsideMeshes/`, `Data/AllMeshes.g3d`, `Data/Textures/` i `Data/Spells/` wraz z katalogami Meshes, LightMaps i ZSpellFiles. Przy gotowych danych wyspy uruchom `python Tools/citadel.py`. Pełne zadania `Import` i `Prepare` wykrywają archiwum automatycznie. Osobną ścieżkę można wskazać przez `--source`. Ponowny import pozostałych zasobów wyspy jest zbędny.
2. Uruchom `python -m unittest discover -s Tools`, następnie zadania `Build`, `Assets` i `Package` z `Tools/Eden.ps1`. Zmieniły się zarówno dane UFS (`Content/Local/Citadel.bin`), jak i gotowane materiały `/Game/Generated/M_Citadel` i `/Game/Generated/M_SpellLight`. Zachowaj kopię wcześniejszego programu i pakietów przed podmianą. Do regeneracji obu materiałów świątyni w poleceniu dla `Tools/materials.py` służy parametr edytora `-EdenCitadelMaterial`.
3. W logu wyszukaj `EDEN_CITADEL loaded` i `EDEN_SPELL_ART loaded`. Wersja EDCT0002 z 0.12.0 zachowuje wieżę i dawne znaki. Brak pliku lub nieprawidłowa struktura powoduje przełączenie na starszą bryłę. Porównanie ręczne wymusza `-EdenPlainTemple`. Nie dołączaj archiwum, danych wynikowych ani zrzutów do Git.

Uruchom w edytorze z opcją `-game`, a potem w programie Win64 po jednej próbie `-EdenMiraclesTest -EdenRequireCitadel` i `-EdenSupplyTest`. Obejrzyj ujęcia MagicAgora, MagicCharge, MagicTemple, MagicHands, MagicCourt, MagicGrain, MagicMeal i SupplyMound w odpowiednim Saved/Screenshots. Szukaj EDEN_MAGIC PASS oraz EDEN_SUPPLY PASS w logach. W teście z dźwiękiem oczekiwane są teraz dwa rzuty jedzenia, jeden na magazyn i drugi na misę. W pakiecie powtórz zestawy Logic z TestVillage oraz Miracles i Supply z TestAudio. [Zakres i źródła](Worship.md).

## Przygotowanie danych od 0.10.0

Uruchom `python -m unittest discover -s Tools`, a następnie `python Tools/village.py`. Obecna symulacja wymaga sekcji miracles w lokalnym Village.json. Po przygotowaniu podstawowych banków z archiwum użytkownika wykonaj `python Tools/audio_events.py --miracles-only`. W pakiecie UFS odśwież Village.json, AudioEvents.json oraz DefaultGame.ini. Oba zestawy ArchiveAudio wymagają dodatkowego banku efektów czarów. Instalacja bez dostępnego dźwięku pozwala sprawdzać logikę.

Wersja edytora i Win64 obsługują `-EdenMiraclesTest`. W pakiecie wykonaj `Tools/TestVillage.ps1 -Suite Logic` oraz `Tools/TestAudio.ps1 -Suite Miracles`. Sposób wykonania i ograniczenia prób opisuje [instrukcja cudów](Miracles.md).

## Sprawdzone stanowisko

Windows 11, i5-14500, RTX 4070 SUPER (sterownik 621.47), 32 GB RAM. Unreal Engine 5.9.0, CL 61469031, Visual Studio Community 2026 18.13.2, MSVC 14.52.37032, SDK 10.0.26100.0. UnrealBuildTool preferuje MSVC 14.50.35717 i ostrzega o nowszej wersji. Użyto narzędzi x64, dołączonego .NET 10 i D3D12. Python 3.13.14 do importu, PythonScriptPlugin do automatyzacji UE, Git 2.56, Git LFS 3.8.1 i gh 2.103.3.

Blender 5.2.5 LTS uruchamia skrypty w tle. Działa walidacja przez bpy i render Cycles. MCP Blendera nie nawiązał połączenia na 9876, zgłosił również nieaktualny dodatek. UE zawiera eksperymentalny ModelContextProtocol. Przy równoczesnej pracy edytorów port 8000 był zajęty. W tym projekcie automatyzację realizują CLI, Python i UAT. Nie ma zależności od usługi MCP.

## Pliki wymagane do odtworzenia

| Źródło lokalne | Użycie |
|---|---|
| `C:\Games\Black and White Complete Collection` | Zgodna rewizja gry, odczyt danych. Parametr `-Game`. |

UE_59_ROOT lub parametr -EngineRoot wskazuje katalog UE_5.9 nad Engine. Domyślnie używany jest wpis użytkownika Unreal Engine Builds 5.9, następnie katalog Epic Games pod profilem użytkownika. Skrypt przetestowano z PowerShell 7 w ścieżce projektu bez spacji. Python zewnętrzny wymaga wersji 3.12+ i biblioteki standardowej.

## Wiara i agora

Przed kompilacją 0.9.0 odśwież dane poleceniem `python Tools/village.py`. W wersji pakietowej zaktualizuj również Village.json wewnątrz UFS. [Próby wiary](BeliefWitnesses.md#weryfikacja) obejmują test agor, zasięgu zdarzeń i dostaw. `Tools/TestVillage.ps1 -Suite Logic` uruchamia też próbę agor.

## Dźwięk

Przy aktualizacji istniejącej wyspy uruchom po kolei `python Tools/eden_audio.py` i `python Tools/audio_events.py` przed kompilacją i pakowaniem. Świeży import zawiera oba kroki. Ścieżkę do banków odczytuje się z Content/Local/AudioEvents.json. Pliki źródłowe pozostają w lokalnej instalacji. Wykonaj [próby miksera i synchronizacji](Audio.md) osobno od regresji z flagą `-NoSound`.

## Menu

Uruchom `Play.cmd -EdenMenuTest -UseFixedTimeStep -FPS=60 -ForceRes -RenderOffscreen -unattended -NoSound` lub przekaż te same flagi do UnrealEditor z projektem i `-game -windowed -ResX=1600 -ResY=900`. Szukaj `EDEN_MENU PASS` oraz normalnego zamknięcia po potwierdzeniu wyjścia. W Saved/Screenshots danego wariantu sprawdź napisy i przyciski na obrazach MenuHome, MenuSettings, MenuPause, MenuHelp i MenuQuit. Sam test logiki nie wykrywa braku tekstu.

Test wysyła klawisze do obsługi menu i nie zmienia ustawień użytkownika. Osobno uruchom Play.cmd bez flag, kliknij Ustawienia, przełącz tryb ekranu, zmień limit FPS i wróć do gry. Sprawdź pauzę, anulowanie wyjścia oraz zachowanie preferencji przy kolejnym uruchomieniu. Przywróć poprzednie wartości.

## Wybór przez prześwit

Po zmianie atlasu uruchom `python Tools/trees.py` i ponownie przygotuj materiały oraz pakiet. Plik `Content/Local/TreeAlpha.bin` zawiera kanał alfa atlasu w wierszach po 1024 bajty. Brak lub zła wielkość maski powoduje ostrzeżenie i ogranicza wykrywanie do trójkątów.

Uruchom `Play.cmd -EdenDepth -UseFixedTimeStep -FPS=60 -windowed -ResX=1920 -ResY=1080 -ForceRes -RenderOffscreen -unattended -NoSound` albo dodaj te same flagi do UnrealEditor z projektem i `-game`. Oczekuj `EDEN_DEPTH PASS`. Sprawdź obrazy DepthNear.png i DepthFar.png. Oba promienie muszą przechodzić przez obwiednię bliższego drzewa, ale po PPM dłoń ma chwycić kolejno bliższy i dalszy pień. Test korzysta z pary z aktualnego układu pierwszej wyspy.

## Próba chwytu

Uruchom Play.cmd -EdenPickup -UseFixedTimeStep -FPS=60 -windowed -ResX=1920 -ResY=1080 -ForceRes -RenderOffscreen -unattended -NoSound. W edytorze podaj projekt i -game z tymi samymi flagami. Sprawdź EDEN_PICKUP PASS oraz obrazy PickupTreePlanted.png, PickupTreeTension.png, PickupTreeBreak.png, PickupTreeLift.png, PickupTree.png, PickupFence.png i PickupRock.png. Test wybiera kursorem po jednym obiekcie każdej kategorii, przenosi go, sprawdza opadanie po puszczeniu, ponowny chwyt i reset. Rozłupywanie i rzut sprawdza osobno Rock. Jeżeli przy zimnym starcie na zrzutach widać tylko teren i dłoń, sprawdź komunikaty o tworzeniu PSO i powtórz próbę z -ini:Engine:[SystemSettings]:r.PSOPrecache.ProxyCreationWhenPSOReady=0 -ini:Engine:[SystemSettings]:r.PSOPrecaching=0 -NoAsyncLoadingThread.

## Zadania Tools/Eden.ps1

| Zadanie | Wynik |
|---|---|
| Prepare | Import, Build i Assets. Zamknij wcześniej edytor tego projektu. |
| Import | Inwentaryzacja, EDN1, modele, atlas TGA, roślinność i kontrola zgodności z Land1. Wyniki w Content/Local i Saved. |
| Build | ProjectEdenEditor Win64 Development. |
| Assets | Kompilacja materiałów przez commandlet z -AllowCommandletRendering i utworzenie FirstIsland przez -nullrhi. Ponownie generuje materiały. Zachowuje istniejący poziom i sprawdza jego aktora. |
| Test | Testy Python. Bez domyślnej instalacji testy integracyjne mogą zostać pominięte. |
| Editor | Otwiera projekt z mapą FirstIsland. Kamera gry jest aktywna po Play. |
| Package | BuildCookRun Win64 Development, wynik w Builds/Windows. Wymaga przygotowanych danych i aktualnego modułu edytora. |
| Play | Uruchamia lokalny build w oknie. |
| Tour | Test spakowanego EXE bez widocznego okna w 1920 × 1080 z D3D12. Raport w Saved/win64-tour.log, pięć ujęć wyspy oraz HandGrip, HandThrow i OpeningGrip w Builds/Windows/ProjectEden/Saved/Screenshots/Windows. |
| Living | Trzy oddzielne uruchomienia pakietu Win64 z symulacją 30, 60 i 120 Hz. Logi Saved/living-win64-*.log. |
| Rock | Test stuknięcia, chwytu, zamachu, zderzenia, chwytu fragmentu, kolejnych podziałów i przywracania obiektów. Log Saved/rock-win64.log. |

Z 0.2.4 wystarczą Test, Build, Package, Tour, Living i Rock. Nie trzeba generować zasobów ponownie.

Po przejściu z 0.2.3 uruchom `python Tools/hand.py`, następnie Test, Build, Package, Tour i Living. Dla nowego stanowiska pozostaje pełne Prepare. Zaktualizowany kod wymaga pola rig.

`Tools/Eden.ps1 Living` powtarza sześć sekund ruchu w widoku samouczka. Sprawdza palce, kąt korekty nadgarstka na piasku, wygaszanie ruchu, najazd na kamień, chwyt, odłożenie i przeciąganie. EDEN_LIVING mierzy błąd projekcji wierzchołka 75 względem kursora bez chwytu i fazy zmiany kotwicy. avgDrawUs obejmuje CPU w DrawHand, bez czasu GPU. Częstotliwość symulacji jest zadana. Nie opisuje wydajności renderowania. Ostatni przebieg pozostawia sześć obrazów Living*.png obok ujęć Tour. Do rejestracji wszystkich klatek uruchom pakiet z `-EdenLiving -EdenHz=30 -UseFixedTimeStep -FPS=30 -EdenFilm -windowed -ResX=1920 -ResY=1080 -ForceRes -RenderOffscreen -unattended -NoSound`. Sekwencja trafi do Builds/Windows/ProjectEden/Saved/LivingFilm.

Tour sprawdza EDEN_POINTER, EDEN_DRAG i EDEN_NAVIGATION. W teście kontroler UE dostaje zdarzenia myszy, skrypt przesuwa wskazanie i wywołuje zoom o trzy kroki. Błąd kierunku po ustaleniu widoku musi być mniejszy niż 0,6°. EDEN_SCALE mierzy obwiednię wierzchołków dłoni w pikselach. Ze względu na obrót dłoni sprawdzamy dłuższy bok obwiedni. Przy 1080p test akceptuje 45–115 px na starcie oraz 18–32 px w czterech dalszych ujęciach. Zakres uwzględnia zmianę pozy dłoni i kąta obserwacji. EDEN_CONTACT mierzy wysokość punktu wskazania względem siatki gruntu. EDEN_DEMO mierzy różnicę między przebiegami z Data/HandDemo a odpowiedzią kamery w Eden. Podaj -Game ze ścieżką instalacji, jeżeli jest inna niż domyślna. Dla próby w edytorze dodaj do -EdenTour argument "-EdenReference=ścieżka do katalogu HandDemo". Tour wymaga wysokości punktu wskazania 0–30 cm w pięciu kadrach i co najmniej 300 próbek w każdym porównaniu. Dopuszczalny błąd średniokwadratowy po pierwiastkowaniu wynosi 2° i 2 m. Są to kryteria regresji Eden. Dodatkowo sprawdź ręcznie fizyczne wejście w Play.

Po zmianach w importowanych teksturach ponów Import i Assets. Po zmianach C++ ponów Build. Następnie Package i Tour. Nie uruchamiaj dwóch kompilacji równocześnie. Kod 10 przy ConflictingInstance oznacza zajęty mutex UnrealBuildTool. Sprawdź wcześniejsze komunikaty przed zmianami SDK.

## Żywa wioska

Po aktualizacji z 0.4.0 uruchom `python Tools/village.py` dla domyślnej instalacji albo przekaż parametr `--game`. Przygotuj wersję edytora i pakiet po wygenerowaniu danych. Import w ramach Prepare uwzględnia już Village.json. Po uruchomieniu Play.cmd wybierz Graj. Widok powinien pokazać spichlerz z zapasami i wskaźnikami potrzeb.

```powershell
.\Tools\TestVillage.ps1 Logic
.\Tools\TestVillage.ps1 Stress
.\Tools\TestVillage.ps1 Film
.\Tools\TestVillage.ps1 Logic -EditorRoot "$HOME\Epic Games\UE_5.9"
```

- Logic sprawdza `-EdenVillageTest` przy 30, 60 i 120 Hz i porównuje bilanse po 1800 s symulacji. Wykonuje też `-EdenEconomyTest`, `-EdenPopulationTest`, `-EdenVillagerHandTest` oraz `-EdenMenuTest`. Parametry pojedynczego testu wioski to `-EdenRate=60` i `-EdenDuration=1800`. Zegar pauzuje na 20 klatek. W teście nie ma sterowania ekonomią przez gracza.
- Stress uruchamia `-EdenVillageStress -EdenCount=44` oraz przebiegi dla 55, 100, 250 i 500 osób. Po 180 klatkach rozgrzewki mierzy 2400 kolejnych odstępów między klatkami. Pomiar odbywa się w rzeczywistym czasie, bez stałego kroku renderowania. Dodatkowe osoby istnieją tylko w tym scenariuszu.
- Film zapisuje 120 kolejnych obrazów przy 30 Hz w katalogu VillageFilm obok Screenshots. Polecenie `-EdenVillageFilm` śledzi jedną postać idącą do pracy. Sprawdź zmianę fazy kroku, położenie stóp i ruch rąk na kolejnych klatkach.
- Logi w Saved mają przedrostek Win64 lub Editor. Sprawdź zrzuty VillageStore, VillageDebug, VillageOverview, VillageCarry, VillageChild, VillagePerson, VillageLift i VillageGift. Uruchom też dotychczasowe Tour, Living i Rock oraz uruchomienia z `-EdenPickup` i `-EdenDepth` w takich samych warunkach jak Rock.

## Kontrola rozłupywania

`Tools/Eden.ps1 Rock` uruchamia pakiet 1080p z `-EdenRock -UseFixedTimeStep -FPS=60`. Te same parametry z `-game` działają w UnrealEditor. Sprawdź EDEN_ROCK PASS i obrazy RockTap, RockCarry, RockSwing, RockSplit, RockPieces oraz RockPickup obok ujęć Tour. W wyznaczonym ruchu przez pusty teren sprawdzamy maksymalną różnicę położenia chwytu i kursora do 1 px, a przy szybkim zamachu od 10 px do 20% wysokości okna. Próba wymaga dwóch fragmentów po stuknięciu i po uderzeniu, braku rozpadu po zwykłym odłożeniu i odzyskania pierwotnej liczby instancji oraz ciał po resecie.

## Widoczność dłoni przez przeszkodę

Po aktualizacji wykonaj Build i Package. Uruchom pakiet z `-EdenLiving -EdenOcclusion -EdenHz=60 -UseFixedTimeStep -FPS=60 -windowed -ResX=1920 -ResY=1080 -ForceRes -RenderOffscreen -unattended -NoSound`. Test ustawia przed dłonią bryłę bez kolizji. HandOccluded.png pokazuje ujęcie z wyłączoną nakładką. HandVisible.png powinien pokazać dłoń przed bryłą. Oba obrazy są w katalogu zrzutów pakietu.

## Kontrola widoku edytora

Uruchom z katalogu projektu. Skrypt zamyka tę instancję po sprawdzeniu grup obiektów i zleceniu zrzutu.

```powershell
$ue = Get-ItemPropertyValue 'HKCU:\Software\Epic Games\Unreal Engine\Builds' -Name '5.9'
& "$ue\Engine\Binaries\Win64\UnrealEditor.exe" "$PWD\ProjectEden.uproject" "-ExecutePythonScript=$PWD/Tools/editor_check.py" -NoLiveCoding -culture=en -RenderOffscreen -unattended -NoSound -nop4 -nosplash "-abslog=$PWD/Saved/editor_check.log" "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False"
```

Oczekiwane są EDEN_EDITOR_READY i świeży Saved/EditorView.png. Do próby gry w edytorze zamiast -ExecutePythonScript użyj -game -EdenTour -windowed -ResX=1920 -ResY=1080 -ForceRes i zmień nazwę logu. Zrzuty trafią do Saved/Screenshots/WindowsEditor. Pierwsza kompilacja shaderów może potrwać kilka minut. Gdy Zen jest niedostępny, można użyć lokalnego katalogu przez argumenty `-NoZenAutoLaunch "-DDC=(InstalledEnginePak,Local)" "-LocalDataCachePath=$PWD/Saved/VillageDDC"`.
