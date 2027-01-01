# Dźwięk pierwszej wyspy

## Głosy i dźwięki cudów

Numery poniżej są indeksami od zera w bankach z `Music.zip`. Obie zapowiedzi zawierają własny podkład. W grze odtwarzany jest cały klip PCM 22050 Hz mono.

| Zdarzenie | Bank | Indeks | Materiał |
|---|---|---|---|
| Ruch dłoni podczas rysowania | SFX/Game/InGame.sad | 2 | G_HandGesture_02, pierwsze 1,65 s w `CalfSounds/draw.wav` |
| Rozpoznanie spirali lub symbolu cudu | SFX/Game/InGame.sad | 35 | G_SpellGestureRecognise |
| Kliknięcie symbolu | SFX/Game/InGame.sad | 41 | G_ClickOnSpell_01 |
| Odwołanie wybranego cudu | SFX/Game/InGame.sad | 118 | G_ShakeHand_01 |
| Przepływ energii | SFX/Game/InGame.sad | 134 | G_WorshipDrain_01 |
| Osiągnięcie kosztu | SFX/Game/InGame.sad | 34 | G_SpellPowerUpBand |
| Wybór jabłka | Dialogue/SpellDialogue.sad | 4 | Róg obfitości. Cud jedzenia. |
| Wybór serca | Dialogue/SpellDialogue.sad | 6 | Zdrowie. Cud uleczenia. |
| Rzut leczenia i jedzenia | SFX/Game/spells.sad | 17 i 18 | S_Heal i S_SprinkleFood |
| Nieudany rzut | SFX/Game/InGame.sad | 36 | G_SpellCastFailure |

Głośność szelestu rysowania zależy od prędkości dłoni. Po rozpoznaniu spirali słychać potwierdzenie. Rozpoznanie symbolu wycisza końcówkę poprzedniej próbki i uruchamia drugie, cichsze potwierdzenie wraz z polską nazwą wybranego cudu. Głosy smyczy i cudów wyciszają się wzajemnie przy zmianie wyboru. Przy starszym manifeście bez `MiracleGesture` wybór gestem zachowuje dźwięk kliknięcia i zapowiedź.

Wiersz 35 zawiera 3,378 s dźwięku. W archiwum `Data.zip` skrypty `SF_Gesture` i `SF_GestureChain` nie określają chwili jego odtworzenia. Dobór momentów oraz względnej głośności obu potwierdzeń jest przybliżeniem. W logach z włączonym śledzeniem po rozpoznaniu obu znaków sprawdź dwa wywołania `MiracleGesture row=35` z wartościami `gain=0.200` i `gain=0.110`, a następnie pojedyncze `MiracleFoodVoice row=4` albo `MiracleHealVoice row=6`.

Od 0.15.0 każde rozpoczęcie wysypywania zboża uruchamia S_SprinkleFood. Puszczenie PPM lub opróżnienie rogu wygasza dźwięk po co najmniej 0,2 s od jego uruchomienia. Wznowienie korzysta z osobnego kanału, dzięki czemu nie urywa polskiej zapowiedzi. Próba z dwoma miejscami zrzutu oczekuje dwóch uruchomień tego efektu i jednego S_Heal.

Od 0.16.1 potrząśnięcie dłonią, odłożenie cudu na symbol lub Esc wycisza zapowiedź, potwierdzenie gestu, kliknięcie, sygnał błędu, ładowanie i ewentualny strumień zboża. Odwołanie działa także w pierwszych 0,2 s zrzutu. Słychać wtedy `G_ShakeHand_01` (stereo, 22 050 Hz, 2,19 s). Następny wybór wycisza końcówkę tego efektu. W logach szukaj `MiracleCancel row=118 gain=0.360`. W starszym manifeście bez tego zdarzenia odwołanie jest ciche. Nazwa próbki odpowiada potrząśnięciu ręką. Użycie jej przy wszystkich trzech sposobach odwołania oraz głośność dobrano w Eden. Brakuje potwierdzenia tych powiązań w pierwowzorze.

Nowy wybór zastępuje poprzednią zapowiedź. Klawisz Esc przerywa ją. Oddalenie kamery pozostawia głos i ładowanie w miksie. Podczas dłuższego ładowania dźwięk przepływu powtarza się po czasie trwania próbki. Najmocniejszy akcent sygnału gotowości wypada około 0,8 s od jego początku. Gra szacuje pozostały czas na podstawie bieżącej liczby modlących się. Przy pełnym zapasie sygnał startuje przy wyborze. Dobór próbek ładowania, głośność i synchronizacja wynikają z nazw, odsłuchu i pomiaru, a dokładny moment wywołania w pierwowzorze pozostaje niepotwierdzony. [Nagrywanie obrazu i miksera](Build.md#aktualizacja-do-0140).

## Odsłuch

Uruchom **Play.cmd** i wybierz **Graj**. Podejdź do pracującego drwala i porównaj jego kroki oraz uderzenia z widokiem znad dachów. Podnieś mieszkańca PPM i odłóż go na ziemi. Naciśnij **7**, podnieś drzewo, poczekaj na odsłonięcie korzeni i naciśnij **8**. Drugim PPM odłóż drzewo nad spichlerzem. Krótki trzask to oderwanie korzeni. Dłuższy stuk słychać dopiero po przyjęciu drewna. Widok **1** pozwala przejść do zatoki, **2** do wioski, **3** do panoramy, a **6** do ujęcia otwierającego.

## Archiwum 0.8.6

Edytor czyta `Saved/ArchiveAudio`, a Win64 korzysta z `Builds/Windows/ProjectEden/Saved/ArchiveAudio`. Oba katalogi powstały z dostarczonego przez użytkownika `music.zip`. Obecność katalogu włącza ten tryb przed odczytem ścieżek z manifestu. Brak lub błąd pojedynczego nagrania oznacza pominięcie próbki. Bez całego katalogu działa poprzedni tryb opisany poniżej.

Z dziewięciu banków wybrano 241 próbek dla 50 grup zdarzeń. Cztery kwestie przypisania ról zdekodowano ponownie z archiwum. W podkatalogu `CalfSounds` znajduje się 27 plików WAV, w tym trzy zapowiedzi. Odgłos przesuwania smyczy zestawiono z tarcia materiału przy zapięciu i cichego odgłosu piły. Naprężenie łączy skrzypienie drzewa z szarpnięciem zapięcia. Oba efekty są adaptacją. Nie dodano odtwarzania ścieżki muzycznej ani kwestii niezwiązanych z aktualnymi zdarzeniami gry.

Odtworzenie lokalnego zestawu z katalogu projektu wymaga Pythona 3.12 i lokalnego FFmpeg. Skrypty robocze, archiwum i wyniki pozostają poza Git. Po pakowaniu na nowo można przywrócić cały folder ArchiveAudio z kopii edytora. Nie należy przenosić do niego starych podmian WAV.

```powershell
python Saved/CalfZipQA/prepare.py
python Saved/LeadQA/prepare_voices.py
python Saved/Lead086/prepare.py
python Saved/Audio086/install.py
python Tools/audio_events.py --miracles-only
```

W logach sprawdź `EDEN_AUDIO_SOURCE archive=1`, `EDEN_AUDIO_BANK loaded=241 missingGroups=0` i `EDEN_CALF_ARCHIVE missing=0 synthetic=0`.

## Dane lokalne bez ArchiveAudio

Gra odczytuje dźwięk z lokalnego katalogu Audio użytkownika. Nie trzeba importować nagrań do edytora. Wersja Win64 korzysta z tego samego katalogu. Po przeniesieniu instalacji można wskazać katalog Audio parametrem `-EdenAudioRoot="D:\Gry\Complete Collection\Audio"`. Przy zmianie wydania wykonaj ponowny import i weryfikację.

```powershell
python Tools/eden_audio.py
python Tools/audio_events.py
python -m unittest discover -s Tools
```

Oba narzędzia przyjmują `--game` z katalogiem nadrzędnym Audio. Są częścią `Tools/Eden.ps1 Import`. Pierwszy skrypt zapisuje w Saved audyt wszystkich banków i indeks wybranych 16 banków. Drugi weryfikuje powiązania, uzupełnia AudioAudit.json, zapisuje AudioLinks.json i AudioEvents.json w Saved oraz tworzy lokalny manifest Content/Local/AudioEvents.json. Manifest zawiera lokalizację, nazwę banku, rozmiar, identyfikator wiersza liczony od zera, przesunięcie, długość i CRC32. Po jego zmianie odśwież pakiet UFS. Dane lokalne, indeksy, nagrania z testów i build pozostają poza repozytorium.

Sprawdzono 112 plików SAD, w tym 28 SFX, 7 Dialogue i 77 Music. 98 kontenerów miało trzy sekcje, a 14 sześć. W jednym z nich zamieniono kolejność dwóch dodatkowych sekcji. Odczyt po nazwie zachowuje identyfikatory nawet przy pustych wierszach. Z 19 910 rekordów 212 jest pustych. Pozostałe to 2713 PCM16, 98 MS ADPCM i 16 887 MPEG Layer II. Skaner nie znalazł odrzuconych rekordów.

## Powiązania i granice pewności

| Sytuacja | Co potwierdzono | Co przybliżono |
|---|---|---|
| Menu, chwyt i reakcje | Nazwy w InGame wskazują przycisk, ziemię, wodę, przedmiot i trzy grupy postaci. | Moment wejścia dłoni w wodę i głośność. |
| Drzewo | W InGame są osobne nagrania łamania i upadku. | Trzask przypisano jednorazowemu oderwaniu przy 0,14 s. Upadek odpowiada zakończeniu ścinki przez drwala. |
| Skała, drzewo, płot i woda | Tabele w editor.sad łączą rodzaj obiektu, rozmiar i powierzchnię z nagraniami zderzeń. InGame zawiera stuknięcia w głaz. | Promienie, siła i odstęp 0,36 s między uderzeniami tego samego obiektu. Rozpad po rzucie nie dokłada stuknięcia dłoni. |
| Mieszkańcy | SmallSounds.SAS i tabele akcji potwierdzają ruch, siekierę, pracę rolnika i zarzucanie wędki. Akcja rozmowy 137 ma pustą listę w tym wydaniu. | Grunt dla kroków na trawie i żwirze pochodzi z dominującej warstwy terenu. Ruch rolnika wykorzystuje pierwszy kontakt narzędzia z ziemią. Nie potwierdzono osobnego efektu sierpa. |
| Spichlerz | Nazwy rozróżniają odkładanie drewna i żywności oraz rozmiar ładunku. | Duży stos przypisano udanej dostawie drzewa. Mały odpowiada rozładunkowi przez mieszkańca. |
| Tło | Wybrane nagrania stereo i pojedyncze efekty pochodzą z country, ocean, shore i high. Tabela drzew identyfikuje szelest. | Udziały zależą od poziomu morza, 81 próbek terenu i odległości oka od obserwowanego punktu. Odstępy, położenie krótkich odgłosów, perspektywa i połączenia pętli są szacunkowe. |

29 kontroli nazw i tabel dotyczy także materiału pozostawionego bez przypisania. W sześciu bankach odtwarzania 227 wskazań w 36 grupach prowadzi do 221 różnych fragmentów. Sześć par wierszy skał korzysta z tych samych danych. Nie ma osobnej nagrody za dostawę, sygnału chybienia, sztucznych rozmów ani kwestii misji. Nie potwierdzono wyzwalacza muzyki dla symulowanych zdarzeń pierwszej wyspy. Brak przypisania nie dowodzi ciszy w każdej sytuacji oryginalnej gry.

## Odtwarzanie

Przy starcie FEdenAudioBank sprawdza dozwolone banki, granice, rozmiary, sumy kontrolne i nagłówki RIFF. Wczytuje wybrane fragmenty PCM16 i MS ADPCM 22 050 Hz do pamięci. Składnikiem programu jest własny czytnik tych formatów. Do odtwarzania wystarczą moduły UE. Biblioteka standardowa Pythona wystarcza do indeksowania i testów. Brak urządzenia, źródła lub banku pozostawia grę grywalną. Test dźwięku bez sygnału ma się nie powieść.

FEdenAudio odczytuje położenia i stan wioski. Fazy stóp oraz uderzeń korzystają z tych samych parametrów co VillagerVisual. Zmienna losowość wariantów ma własne ziarno. Skok czasu powyżej 0,26 s pomija zaległe kroki. Przy zbiegu kilku kroków w klatce pierwszeństwo ma najbliższa postać. Podniesienie przerywa efekty pracy. Głos reakcji odtwarza się tylko po udanym chwycie.

Jeden USoundWaveProcedural dostarcza stereo do głównego miksu UE. FEdenMixer przyjmuje polecenia z wątku gry, utrzymuje cztery niezależne pozycje pętli i najwyżej 20 efektów jednorazowych. Panorama krótkich efektów świata ustalana jest przy ich rozpoczęciu. Efekty dłoni i menu są pośrodku. Zachowano prędkość, wysokość, stereo i różnice poziomu między wariantami. Łączenie końca i początku tła zajmuje do 384 klatek źródła. Pauza wygasza świat, pozostawiając obsługę przycisków. Reset czyści bieżące efekty i stan śledzenia bez tworzenia kolejnego źródła.

## Weryfikacja

```powershell
.\Tools\TestAudio.ps1 Film -EditorRoot "$HOME\Epic Games\UE_5.9"
.\Tools\TestAudio.ps1 Logic
python Tools/audio_timing.py --mode Editor
python Tools/audio_timing.py --fps 30 60 120
.\Tools\TestAudio.ps1 Stress
```

Flagi `-EdenAudioTest`, `-EdenAudioTour`, `-EdenAudioHand`, `-EdenAudioVillage` i `-EdenAudioLifecycle` uruchamiają tę samą trasę z osobnymi wynikami. Od 0 s jest ocean, od 2,5 s brzeg, od 5 s panorama, od 7,5 s osada, od 10 s zbliżenie mieszkańca, po 13 s chwyt i odłożenie, od 14,5 s drzewo, od 17 s magazyn, od 18,5 s głaz. Przy 21 s następuje pauza. Po wznowieniu widać reset, pracę i powrót nad wodę. Próbę pełnego magazynu wykonuje wyłącznie scenariusz testowy, przywracając pojemność przed następnym krokiem symulacji.

FEdenAudioCapture rejestruje główny miks gry przed wyjściem na urządzenie. W teście offline zegar miksera postępuje o czas jednej klatki gry. W trybie zwykłym steruje nim urządzenie. Pliki stereo PCM16 trafiają do Saved/AudioQA. Skrypt audio_timing.py bada obecność obu kanałów w różnych częściach trasy, ciszę podczas pauzy i korelację przebiegu czterech efektów ze źródłowymi próbkami. Wynik nie obejmuje opóźnienia urządzenia, systemu ani słuchawek.

Przebieg 1× z urządzeniem Windows można powtórzyć przez `Play.cmd -EdenAudioTest -EdenAudioShot -AudioMixer`. Próba kończy się sama. Odsłuchaj plik Builds/Windows/ProjectEden/Saved/AudioQA/Scene.wav przed następnym testem. Opcjonalna flaga EdenAudioShot zapisuje obraz w chwili śledzenia mieszkańca.

## Wyniki z 29 grudnia 2026

- Testy syntetyczne i regresje Pythona 60/60. Kompilacja ProjectEdenEditor i ProjectEden Win64 Development przeszła. Pakiet wykorzystuje dotychczasowe zasoby mapy. Przy aktualizacji UFS porównano po rozpakowaniu wszystkie 1964 pliki z wejściem.
- Trasa w edytorze przy 60 FPS oraz Win64 przy 30, 60 i 120 FPS przeszła. Każde nagranie offline ma 30,997 s przy 48 kHz. W każdym wystąpiły pojedyncze reakcje na chwyt mieszkańca, oderwanie korzeni, skuteczną dostawę i rozłupanie stuknięciem. Pusty chwyt i odmowa pełnego magazynu nie dodały efektu. Między 21,5 a 22,0 s podczas pauzy oba kanały zawierają same zera.
- Przy 60 FPS szczyt wyjścia edytora i Win64 wynosił 0,4463 pełnej skali. Cztery efekty dopasowane do materiału źródłowego miały w trzech przebiegach Win64 przesunięcia od −8,77 do +19,38 ms względem zegara zdarzeń. Korelacje wyniosły 0,751–0,992. Skok czasu miksera testowego korygowano w kodzie rejestracji, bez zmian zegara gry.
- Odsłuchano próbki lokalne oraz miks edytora i pakietu. Początkowo kroki najbliższej osoby zlewały się z ruchem tłumu. Po ograniczeniu zasięgu, wspólnym odstępie dla dwóch nawierzchni i wyborze najbliższej osoby liczba kroków przy 60 FPS spadła z 43 do 32. Słychać kolejne plany wody i lądu, wyraźny chwyt i krótkie oderwanie korzeni. Nie wykryto trzasków na zmianach widoku ani serii zaległych kroków po pauzie. Brakuje nagrania tej samej trasy z oryginalnej gry do potwierdzenia proporcji i rytmu.
- Przez Play.cmd uruchomiono również grę w tempie 1× z mikserem WASAPI, wyjściem Focusrite USB Audio i renderowaniem poza ekranem. Rejestracja trwała 30,933 s, szczyt 0,4443, maksymalnie 7 równoczesnych źródeł, zero odrzuconych zdarzeń, ograniczonych próbek i przesterowań. Windows odmówił monitorowania restartu usługi audio w tej sesji. Zwykłe odtwarzanie działało. Nie sprawdzono automatycznego powrotu po awarii usługi ani odsłuchu akustycznego.
- Osobny test menu z dźwiękiem oraz z nieistniejącym katalogiem banków zakończył się wynikiem PASS. Zarówno `-EdenAudioTest -NoSound`, jak i test z błędnym katalogiem nagrań zgłosiły oczekiwane `FAIL reason=unavailable`. Nie odłączano fizycznego interfejsu audio.
- Bilans po 1800 s symulacji jest identyczny z dźwiękiem i bez. Pozostały 83 osoby, 167 jednostek żywności i 138 drewna. Odnotowano 28 narodzin, zero nieudanych zadań i zero blokad.

Regresje Win64 Tour, Living, Rock, Depth, Pickup i TestVillage Logic przeszły. Na obrazach sprawdzono menu, pauzę, rozpoznanie bliższego i dalszego drzewa, chwyt, odrywanie korzeni, przenoszenie mieszkańca oraz przyjęcie drewna.

### Koszt działania

Pomiar Win64 w 1920 × 1080 z widokiem spichlerza. Każda próba miała 180 klatek rozgrzewki i 2400 klatek pomiaru. W tabeli pierwsza wartość dotyczy włączonego audio, a druga flagi `-NoSound`. Po próbie z czasem rzeczywistym powtórzono serię ze stałym krokiem symulacji 1/240 s. Czasy klatek zmierzono niezależnym zegarem rzeczywistym. W parach zgadzała się liczba widocznych osób.

| Osoby ogółem | W kadrze | Średnia klatka, ms | p95, ms | p99, ms | Pamięć procesu, MiB | Obsługa zdarzeń, µs/kl. | Miks, µs/kl. |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 44 | 27 | 3,250 / 3,459 | 4,992 / 4,418 | 5,743 / 5,321 | 1211,3 / 1065,3 | 2,06 | 1,23 |
| 55 | 27 | 2,536 / 3,424 | 3,031 / 4,109 | 3,456 / 4,492 | 1073,4 / 1037,1 | 1,89 | 0,77 |
| 100 | 56 | 3,378 / 3,712 | 4,345 / 4,535 | 4,647 / 4,908 | 1073,1 / 1044,9 | 2,76 | 0,99 |
| 250 | 132 | 3,506 / 3,817 | 4,585 / 6,000 | 6,444 / 7,712 | 1054,0 / 1021,4 | 5,33 | 0,99 |
| 500 | 252 | 2,879 / 4,052 | 5,275 / 7,359 | 10,196 / 14,257 | 1062,7 / 1044,3 | 8,32 | 0,82 |

Ostatnie dwie kolumny obejmują odpowiednio pracę FEdenAudio::Listen oraz czas FEdenMixer::Render podzielony przez liczbę aktualizacji. Nie obejmują pełnego kosztu silnika, sterownika ani wszystkich obsług zdarzeń wejścia. W tym oddaleniu osiągnięto do trzech źródeł jednocześnie, bez gubienia efektów. Trasa ze zbliżeniami osiągnęła siedem. Pamięć zaalokowana na próbki wyniosła 14,72 MiB w grze i 14,38 MiB w edytorze. Zużycie pamięci całego procesu obejmuje również inne zasoby UE. Pojedyncze przebiegi i zmienne obciążenie komputera nie pozwalają przypisać różnicy czasu całej klatki samemu dźwiękowi.

## Aktualizacja 0.6.1

Cztery potwierdzenia profesji pobierane z udostępnionego lokalnego banku Guidance wymagają polskiej wersji gry oraz lokalnego FFmpeg. Tools/audio_events.py przygotowuje PCM16 w Saved/RoleVoice i zapisuje wskazania oraz CRC32 w lokalnym manifeście. Nie przenosi nagrań do pakietu UFS ani Git. Przy braku FFmpeg lub innej wersji językowej pomija potwierdzenia. Pozostałe efekty działają. Przydział tragarza nie używa nagrania kupca.

Próba: Play.cmd -EdenRoleTest -AudioMixer -DeterministicAudio -UseFixedTimeStep -FPS=60. Oczekuj EDEN_ROLE_TEST PASS, EDEN_ROLE_FAMILY PASS i pliku Roles.wav w Saved/AudioQA pakietu. Następnie python Tools/role_timing.py. W edytorze przekaż te flagi do UnrealEditor z -game i projektem, a do skryptu dodaj --editor. Test skraca ciążę wyłącznie w kontrolowanej próbie symulacji.

Wynik edytora i Win64: PASS czterech przydziałów przez promień kursora i obsługę upuszczenia PPM, narodziny dziecka po 30 s w próbie, 9,984 s miksu, szczyt 0,552, 0 przesterowanych próbek, 0 ograniczeń i 0 odrzuconych zdarzeń. Korelacje kwestii: drwal 0,864, rolnik 0,820, rybak 0,782, rozpłodnik 0,857; przesunięcia od -16,40 do +14,54 ms. Potwierdzenie pomiarowe nie zastępuje odsłuchu akustycznego.

## Zbiory w 0.7.1

Dłoń wywołuje istniejące grupy Lift i Food przy nabieraniu, Food podczas wysypywania i przy przyjęciu ziarna, Wood po zakończeniu ruchu desek, Chop przy obu cięciach drzewa (0,48 i 0,86 s) oraz Gift po ułożeniu desek (1,56 s). Narzędzie audio_timing.py sprawdza obecność obu uderzeń w nagraniu z miksera. To przybliżenie z istniejących zdarzeń projektu. Nie zmieniano manifestu ani banków. EdenSupplyTest z aktywnym mikserem zapisuje liczniki EDEN_SUPPLY_SOUND.

## Krowa w 0.8.0

[CalfSound.cpp](../Source/ProjectEden/CalfSound.cpp) syntetyzuje po trzy warianty każdego z sześciu zdarzeń. Są to muczenie, parsknięcie, ciche pomrukiwanie, stuk kopyta, szczęk klamry i szelest liny. Dźwięki powstają w pamięci w formacie mono 22 050 Hz. Mikser dobiera głośność i panoramę do położenia. Krótkie odstępy ochronne ograniczają nakładanie się dźwięków. Głosy krowy korzystają z jednego kanału logicznego. Nie wymagają importu plików z banków chowańców.

Do testu w Win64 użyj parametrów `-EdenCalfAudio -AudioMixer -DeterministicAudio -UseFixedTimeStep -FPS=60 -ini:Engine:[ConsoleVariables]:au.NeverMuteNonRealtimeAudioDevices=1`. Sprawdź `EDEN_CALF_AUDIO PASS gates=1 signal=1` w logu i nagranie `Saved/AudioQA/Calf.wav` w katalogu uruchomionej wersji. Próba z 30 grudnia 2026 potwierdziła sygnał dla każdego z sześciu zdarzeń w pierwszym wariancie. Nie oceniano podobieństwa brzmienia do gry referencyjnej.

## Kontakt z krową w 0.8.1

Wszystkie odgłosy krowy, rysowania i smyczy powstają w kodzie Eden. Obniżono podstawową częstotliwość głosu, wzmocniono rezonans klatki piersiowej i szum oddechu. Mikser ma po trzy warianty jedenastu krótkich zdarzeń. Głos może przerwać poprzednią reakcję z krótkim wygaszeniem. Stuk kopyta wyzwala zmiana fazy podparcia, a skrzypienie liny pojawia się po przekroczeniu progu naprężenia. Po rozluźnieniu może zabrzmieć ponownie.

Znak ma jedno potwierdzenie słyszalne przy dłoni. W smyczy nauki słychać drewniane stuknięcie, we współczuciu miękkie pociągnięcie materiału, w agresji krótki szczęk ogniw. Trzy ciągłe warstwy reagują na prędkość rysowania, prędkość regulacji liny oraz fazę oddechu w zbliżeniu. Mikser wygładza ich poziomy między klatkami. Po ustaniu ruchu, utracie kotwicy lub przerwaniu regulacji tarcie wygasa. Podczas zbliżenia środek panoramy podąża za przejściem kamery, a głośność tła wioski stopniowo spada do 43% wartości bazowej. Rysowanie i dotyk blokują plusk wskaźnika. Nie dodano muzyki.

### Dwie próby miksera

W obu próbach użyj `-AudioMixer -DeterministicAudio -UseFixedTimeStep -FPS=60 -ini:Engine:[ConsoleVariables]:au.NeverMuteNonRealtimeAudioDevices=1`. Nagrania pozostają w lokalnym katalogu `Saved/AudioQA` danej wersji.

| Flagi | Kontrola | Nagranie |
|---|---|---|
| `-EdenCalfAudio` | `EDEN_CALF_AUDIO PASS` sprawdza pauzę, odległość, blokadę duplikatów, aktywację wszystkich trzech warstw i wygaszenie zbliżenia. | `Calf.wav` zawiera zdarzenia w izolacji, następnie rysowanie, tarcie i oddech. |
| `-EdenCalfAudio -EdenCalfTest` | `EDEN_CALF_INTERACTION PASS` wymaga sygnału, synchronizacji kopyta, reakcji, wyciszenia zbliżenia oraz braku utraty zdarzeń, ograniczania amplitudy i konfliktu głosów. | `CalfInteraction.wav` zawiera rzeczywistą ścieżkę wejścia z otoczeniem wioski. |

`EDEN_CALF_SYNC` podaje korelację pierwszego wariantu z nagraniem głównego miksu oraz przesunięcie względem czasu zlecenia. Dla kopyta wymagane są korelacja co najmniej 0,23 i bezwzględne przesunięcie poniżej 85 ms. Pomiar obejmuje pierwsze 90 ms próbki i pomija czas wyjścia na urządzenie. `EDEN_CALF_RETURN` sprawdza po 350 ms od powrotu kamery, czy wygasły oddech i głos uruchomiony w zbliżeniu. Wioska może nadal brzmieć. W `EDEN_CALF_MIX` bity 1, 2 i 4 oznaczają odpowiednio aktywację rysowania, tarcia i oddechu. Odsłuch nagrań wymaga osobnej oceny, zwłaszcza dla proporcji głosu i tła.

### Wyniki odsłuchu i pomiarów 0.8.1

31 grudnia 2026 w edytorze i Win64 uruchomiono symulowane wejście przy 60 FPS z nagrywaniem miksera. W odsłuchanych fragmentach nagrania Win64 słychać zmianę barwy po znakach, rytmiczne uderzenia podczas biegu, niski pomruk przy głaskaniu i krótkie parsknięcie po zamachu. W tle między reakcjami pozostają odgłosy wyspy. Głos ma nadal syntetyczną barwę. Odsłuch dotyczył fragmentów nagrania, bez oceny opóźnienia głośników i przestrzenności na docelowym sprzęcie.

W próbie 110 s przy 60 FPS nagranie stereo PCM16 48 kHz miało szczyt 0,329 i zero przesterowanych próbek. Pierwsze badane kopyto miało przesunięcie −1,69 ms, a parsknięcie +9,75 ms. Trzy potwierdzenia gestów miały przesunięcia od +1,56 do +6,69 ms. Nie wykryto konfliktu głosów. Sześć powrotów kamery wyciszyło dźwięki zbliżenia. Osobny test zdarzeń i zaniku warstw również przeszedł.

## Zapowiedzi smyczy w 0.8.4

Do 22 efektów dołączono w obu lokalnych katalogach CalfSounds trzy wycinki wypowiedzi polskiej lektorki samouczka z dostarczonego archiwum. Nazwy plików to `voice_learn.wav`, `voice_kind.wav` i `voice_chain.wav`. Wycięcie fraz odtwarza lokalny skrypt `Saved/LeadQA/prepare_voices.py`. Przygotowane pliki z tego samego katalogu trafiają do `Saved/CalfSounds` i `Builds/Windows/ProjectEden/Saved/CalfSounds`.

Po rozpoznaniu gestu najpierw słychać efekt, a 100 ms później nazwę. Kolejny gest wycisza poprzednią zapowiedź. Brak pliku pozostawia efekt i napis. Kliknięcie ziemi odtwarza wzmocnione potwierdzenie rozkazu przy dłoni, niezależnie od odległości krowy. Dobór próbek i synchronizacja są adaptacją dla Eden. Nie potwierdzono, czy oryginał stosował te same nagrania przy wywołaniu smyczy.

## Lokalny zestaw 0.8.3

W tej instalacji użytkownik dostarczył archiwum `music.zip`. Wykorzystano wyłącznie efekty z katalogów SFX/Creature i SFX/Game. Muzyka i dialogi pozostały bez zmian. W edytorze i pakiecie są po 22 pliki WAV, przygotowane z 23 pozycji banków. Wyrównano poziomy, skrócono wybrane wejścia, a do potwierdzeń gestów wybrano różne fragmenty. Dla skarcenia zestawiono kontakt dłoni z krótką reakcją głosową. Wybrane warianty i momenty ich odtwarzania to decyzje dla Eden. Nie potwierdzano ich kolejności w pierwowzorze.

| Zdarzenie | Przyjęte przypisanie |
|---|---|
| Głos, nagroda, skarcenie | Po trzy warianty głosu średniej krowy. Skarcenie zawiera także dźwięk uderzenia. |
| Chodzenie i bieg | Trzy warianty kroku średniego chowańca. |
| Jedzenie i odmowa | Osobne odgłosy żucia i parsknięcia. |
| Kontakt | Cichy wdech i wydech z odstępem pomiędzy powtórzeniami. |
| Wskazanie kierunku, zapięcie i puszczenie | Potwierdzenie polecenia, zapięcie smyczy i potrząśnięcie dłonią. |
| Rysowanie i trzy znaki | Dźwięk ruchu dłoni oraz trzy krótkie potwierdzenia z efektem zapięcia. |
| Tarcie i naprężenie liny | Synteza Eden. W bankach nie znaleziono jednoznacznych odpowiedników. |

Nagrania są lokalne. Przy ponownym przygotowaniu pakietu należy zachować folder z efektami w Saved. Po usunięciu lokalnych podmian wróci synteza. Zestaw nie trafia do Git.

## Własne nagrania krowy i smyczy od 0.8.2

Nagrania są opcjonalne. Wystarczy jeden plik, np. `murmur.wav` z pomrukiem nagradzanej krowy. Pozostałe efekty zachowają dotychczasowe brzmienie.

1. Zamknij grę. Przygotuj własny efekt jako WAV (RIFF, PCM 16-bitowy, mono lub stereo, 8000–48000 Hz, 0,05–4 s, do 1 MiB na plik). Usuń ciszę z początku, szczególnie przy kopytach. Dla krótkich powtarzanych efektów wybierz nagrania rzędu 0,2 s. W przypadku warstw ciągłych wybierz płynnie zapętlający się fragment.
2. Utwórz folder właściwej wersji i włóż do niego plik o nazwie z tabeli. Dla gry z `Play.cmd` użyj `Builds/Windows/ProjectEden/Saved/CalfSounds`, dla edytora `Saved/CalfSounds`. Obie ścieżki są względem katalogu projektu. Wystarcza restart gry, bez kompilacji i ponownego pakowania.
3. Uruchom grę z dźwiękiem. Przy próbie `murmur.wav` wejdź w zbliżenie PPM, puść przycisk i pogłaszcz krowę. W dzienniku w `Saved/Logs` danej wersji szukaj `EDEN_CALF_WAV loaded=murmur.wav`. Zapis `rejected` oznacza pominięcie wadliwego pliku. Całkowicie ciche próbki również są pomijane. Do przywrócenia domyślnego efektu wystarczy przenieść jego pliki poza katalog i ponownie uruchomić grę.

| Nazwa pliku | Kiedy go słychać |
|---|---|
| `moo.wav` | Zwykłe muczenie |
| `snort.wav` | Reakcja na skarcenie |
| `chew.wav` | Przeżuwanie po przyjęciu zboża od 0.8.3 |
| `refuse.wav` | Odmowa zboża od 0.8.3 |
| `murmur.wav` | Pomruk po nagrodzeniu |
| `hoof.wav` | Kontakt kopyta z podłożem |
| `buckle.wav` | Zapięcie lub przywiązanie |
| `rope.wav` | Polecenie ruchu na smyczy |
| `release.wav` | Puszczenie smyczy |
| `learn.wav`, `kind.wav`, `chain.wav` | Potwierdzenie nauki, współczucia lub agresji, odpowiednio |
| `strain.wav` | Naprężenie liny |
| `draw.wav`, `friction.wav`, `breath.wav` | Warstwy ciągłe rysowania, tarcia liny i oddechu, odpowiednio |

W krótkich efektach podstawowa nazwa zastępuje wszystkie trzy warianty. Pliki z końcówką `_1`, `_2` albo `_3` mają pierwszeństwo tylko w swoim miejscu cyklu. Przykładowo `murmur.wav` i `murmur_2.wav` dają kolejno pomruk podstawowy, drugi i podstawowy. Sam `murmur_2.wav` pozostawia pierwszy i trzeci wariant syntetyczny. Warstwy ciągłe korzystają wyłącznie z nazwy podstawowej.

Gra wczytuje pliki przy starcie miksera i przelicza je w pamięci na mono 22050 Hz. Zbyt wysokie szczyty redukuje do poziomu efektów domyślnych. Materiały źródłowe pozostają bez zmian. Przed aktualizacją pakietu zachowaj własne nagrania także poza katalogiem `Builds`.

W Win64 0.8.2 sprawdzono podmianę pomruku syntetycznym plikiem testowym stereo 44,1 kHz o długości 0,30 s. Mikser wczytał 6615 próbek mono. W nagraniu z próby izolowanej sygnał kończył się po 0,30 s. Uszkodzony drugi wariant został pominięty. Po usunięciu obu plików testowych wrócił domyślny pomruk trwający ok. 0,8 s. W wydaniu nie ma nowych nagrań z zewnętrznych banków.
