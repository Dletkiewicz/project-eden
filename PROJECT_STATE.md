# Project Eden · 0.2.6 · Widoczność dłoni

Stan z 22 grudnia 2026. Prywatne [repozytorium project-eden](https://github.com/Dletkiewicz/project-eden), main, poprzedni tag v0.2.5. Punkt odniesienia BW-Light-Tools 0.4.0, HEAD 1554891. Następna sesja powinna zacząć od git status i git log -1 oraz [listy priorytetów](ROADMAP.md).

## Start na tym komputerze

- Katalog C:\GameDev\Projects\ProjectEden, uruchom Play.cmd. Gotowy pakiet Development to Builds/Windows/ProjectEden.exe. Zachowaj cały folder Windows.
- Edytor UE 5.9.0 otwiera ProjectEden.uproject, mapa /Game/Generated/FirstIsland. Po Play użyj 1–4, WASD, Q/E, R/F i kółka. [Sterowanie](README.md) i [odtwarzanie po sklonowaniu](Docs/Build.md).
- Dane z gry pozostają na dysku lokalnym. Oryginał, Light i zapisy nie są celami zapisu. BW-Light-Tools pozostał czysty. Kod jest niezależny od OpenBlack. Zależności i wersje podano w Docs/Formats.md oraz Docs/Build.md.

## 0.2.6 · Widoczność dłoni

Dłoń ma widoczną siatkę rzutowaną blisko kamery oraz siatkę świata do cienia. Jednorodne przeskalowanie względem oka zachowuje położenie i rozmiar w kadrze. Oświetlenie widocznej dłoni może się różnić przez zmianę miejsca próbkowania światła.

Pakiet Win64 poprawnie pokazał dłoń przed testową bryłą. Na ujęciu kontrolnym bryła zasłoniła ją całkowicie. Normalne ujęcie startowe potwierdziło cień na piasku. Zrzuty i logi są w Saved/Milestone-0.2.6. Przeszły 33 testy Pythona, kompilacja edytora, próba Living w edytorze oraz Tour i Living przy 30, 60 i 120 Hz w Win64.

## Archiwum 0.2.5 · Dłoń i kamienie

W 1080p docelowy rozmiar oddalonej dłoni wynosi około 22–25 px. Na dwóch referencjach użytkownika pomarańczowa część zajmowała w przybliżeniu 18 × 20 px przy wysokości 879 px i 18 × 19 px przy 913 px. Porównujemy obwiednię geometrii z orientacyjną obwiednią barwy przy podobnym oddaleniu. Brak identycznych parametrów kamer.

Na ruchomym głazie stuknij PPM, aby go rozłupać, lub przytrzymaj PPM przez 0,20 s, żeby go podnieść. Zwykłe przenoszenie reaguje od razu. Opór włącza drugie przytrzymanie. Backspace przywraca scenę. Wskazówki z lokalnego InfoScript2 i przebieg throwrock.hnd pomogły rozróżnić gesty. Progi i stałe są kalibracją Eden. Testy Pythona 33/33. Kompilacja modułu edytora i próba Rock w UnrealEditor -game przeszły.

W pakiecie 1080p zmierzono dłuższy bok obwiedni 53,6 px na starcie, 22,5 px nad wioską i 23,2 px w panoramie. W 0.2.4 było to odpowiednio 174,0, 98,2 i 49,9 px. Tour potwierdził dotychczasowe wartości RMS dla 1100 próbek kamery oraz poprawne przeciąganie i zoom. Jednorazowy pomiar 1080p poza ekranem dał medianę 3,92 ms i p95 6,79 ms.

Rock w Win64 przy 60 Hz. Maksymalne odchylenie położenia kotwicy chwytu od wskaźnika na badanym odcinku wyniosło 0,005 px. Podczas szybkiego zamachu różnica osiągnęła 90,27 px. Ta próba mierzy geometrię w grze, bez opóźnień sprzętowych. Łagodne odłożenie zachowało kamień. Rzut z prędkością 24,5 m/s zakończył się podziałem po 46,29 m. Ponowny chwyt, trzy poziomy podziału, blokada czwartego poziomu i reset przeszły. Na stromiźnie, przy niskiej kamerze i przeszkodach promień może nie trafić w osiągalne położenie dla trzymanej bryły. Odłamki wykorzystują mniejsze obrócone siatki źródłowe. Nieruchome urwiska i zabawki nie podlegają podziałowi.

Sprawdzono edytor, UnrealEditor -game, pakiet Win64 i zadania Rock, Tour oraz Living (30, 60, 120 Hz). W oknie 960 × 540 stuknięcie PPM na lewym głazie samouczka utworzyło dwa toczące się odłamki, Backspace przywrócił pierwotny głaz. Przytrzymanie PPM i rzut przeszły próby automatyczne. Narzędzie do obsługi okna nie potrafi przeciągać PPM. Pliki w Saved/Milestone-0.2.5 zawierają logi, porównanie HandScale.png (góra 0.2.4, dół 0.2.5) i Split.png. Kolejną kalibrację wykonać na podstawie oceny gracza, zwłaszcza dla zamachu, przeszkód i kątów bliskich horyzontowi.

## Archiwum 0.2.4 · The Living Hand

Importer odczytuje 18 ścieżek z 60 klatkami dla 22 kości. Przeszły 33 testy Pythona. Po aktualizacji z 0.2.3 uruchom `python Tools/hand.py`, Build i Package. Zmienił się wymagany schemat lokalnego Hand.json. Materiał oraz tekstura pozostają zgodne. Algorytm ruchu kamery i krzywa skali dłoni pozostały bez zmian.

Testy edytora. Załadowano mapę FirstIsland i sprawdzono render w UnrealEditor -game. Pierwszy test wskazania przechodził mimo zbyt dużego przechyłu dłoni w spoczynku. Po obejrzeniu klatek zmieniono zgięcie palca i dodano limit 25° korekty na piasku w teście. Przebieg 60 Hz dał 7,63°, błąd RMS 0,235 px i maksymalny 2,006 px. Krzywa skali jest zgodna z wersją 0.2.3, obwiednia w pikselach zmienia się także z pozą.

Pakiet Win64 Development z 22 grudnia 2026 przeszedł Tour i Living. Dłuższy bok obwiedni dłoni przy ramieniu 26,2 / 83 / 501 / 2630 m wyniósł odpowiednio 174,0 / 98,2 / 62,8 / 49,9 px. W pięciu ujęciach palec znajdował się 6–14 cm nad podłożem. W teście lotu zmierzono zasięg 27,90 m i lądowanie. Przeciąganie zakończyło się błędem 0,044°. Obrót, pochylenie i przeciąganie według 1100 próbek HND zachowały błędy z 0.2.3. W jednym przebiegu Tour 1080p bez widocznego okna mediana wyniosła 3,36 ms, p95 6,06 ms. Nie jest to pomiar długiej rozgrywki.

| Krok symulacji | Klatki | Odchylenie palca RMS / maks. w px | Średni czas DrawHand CPU |
|---|---|---|---|
| 30 Hz | 180 | 0,082 / 0,515 | 36,15 µs |
| 60 Hz | 360 | 0,235 / 2,006 | 39,14 µs |
| 120 Hz | 720 | 0,265 / 2,560 | 40,84 µs |

Wszystkie trzy przebiegi dały 6 cm nad piaskiem, 1,5 cm przy przeciąganiu i wygaszenie przechyłu ruchowego do 0,001° po pół sekundy. Różne kroki próbkują tor w innych chwilach. Rozgrzewka trwa 30 klatek, więc zmienia też fazę ruchu palców. Pomiar projekcji pomija chwyt i powrót z kotwicy przedmiotu. Nie obejmuje opóźnienia systemowego myszy i monitora.

W oknie pakietu 960 × 540 sprawdzono przywrócenie widoku 6, PPM na kamieniu, przeniesienie przy zoomie, odłożenie, przeciągnięcie LPM o 172,4 px i obrót od prawej krawędzi. Widok 1 posłużył do sprawdzenia położenia dłoni nad zatoką i powyżej horyzontu. Narzędzie do obsługi okna nie udostępnia przeciągania z PPM, więc zamach i rzut przeszły wyłącznie próbę automatyczną. Podczas testu okna widoczny był dodatkowy wskaźnik z niebieską poświatą. W klatkach zapisanych przez silnik występuje sama dłoń.

Materiały lokalne są w Saved/Milestone-0.2.4. Before i After zawierają zrzuty, Editor zawiera obrazy z UE. Comparison.png pokazuje kolejne wersje w widoku otwarcia. Poses.png zawiera spoczynek, najazd, chwyt i przeciąganie. The-Living-Hand.mp4 to 180 klatek testu z pakietu Win64 połączonych lokalnie przez FFmpeg z imageio-ffmpeg w Saved/FilmTools. Nie jest to zapis ręcznej rozgrywki. Skrót Project Eden na pulpicie wskazuje na aktualny pakiet.

Pozostają różnice na ostrych grzbietach i przy prawej krawędzi, gdzie fragment dłoni może wychodzić z kadru. Zakresy zgięcia, czasy przejść i ruch spoczynkowy są autorską kalibracją. Do dalszej oceny potrzebne jest nagranie tych samych gestów w oryginale. Nie uruchamiano oryginalnego programu. Zachować izolację profili i zapisów.

## Archiwum 0.2.3 · Kontakt dłoni z terenem i kamera

Dłoń jest ustawiana przy trafieniu promienia. Dawny limit odległości od oka 8,5 m został usunięty. Wysokość palca w spoczynku nad terenem to 9–24 cm, podczas przeciągania zmierza do 2 cm. Wysokość trzymanego przedmiotu ustala osobna sprężyna. Ustawienia myszy są włączane, gdy istnieje kontroler gracza. Użyj Prepare po aktualizacji z poprzedniej wersji, aby zbudować materiał nadgarstka.

W katalogu Data/HandDemo oryginalnej instalacji znajdują się przebiegi ruchu z czasami, kierunkiem i położeniem kamery. Test w CameraDemo.cpp używa ich bez zapisu do katalogu gry. Mierzy odpowiedź algorytmu w UE przy zapisanych odstępach czasu i aspekcie 16:9. Zestaw służył do dopasowania, nie jest niezależnym zbiorem testowym. W zoom.hnd współrzędne wskaźnika są stałe podczas ruchu obu przycisków. Nie da się z nich odtworzyć surowych przesunięć myszy. Stały punkt odniesienia zoomu potwierdzono w nagraniu. Nie zweryfikowano czułości kółka w oryginalnej grze. Nie uruchamiano runblack.exe ze względu na brak izolacji profili i rejestru.

Testy 0.2.3 z 21 grudnia 2026. 31/31 Pythona, Assets, edytor, UnrealEditor -game i Win64 Tour przeszły. Test interaktywny przez zdarzenia okna Windows 960 × 540 potwierdził ruch palca, szybki gest LPM 172,4 px, klawisz 6, PPM na kamieniu, przenoszenie, zoom i puszczenie. Przed poprawką ten sam gest raportował 0 px. AEdenController zapisuje pozycję już przy naciśnięciu. Przy połączeniu wielu zdarzeń w klatce duży skok może użyć poprzedniej pozycji palca jako przybliżenia. Rzut sprawdzono automatycznie.

Porównanie 1100 próbek w Win64. Błąd RMS kąta wyniósł 0,797° dla obrotu oraz 0,555° dla pochylenia. Przy przeciąganiu błąd RMS położenia oka wyniósł 0,842 m. W pięciu kadrach na ziemi punkt palca był 24 cm nad gruntem. Pojedynczy przebieg 1080p miał medianę 8,46 ms i p95 10,99 ms. Wcześniejszy test dwóch jednoczesnych kopii przy niskiej liczbie klatek przekroczył czas przewidziany na lądowanie. Nie zakładać niezależności fizyki od liczby klatek przy takim obciążeniu. Logi i zrzuty pozostają w Saved/Milestone-0.2.3. Dalej sprawdzić inne stoki, krawędzie ekranu, niskie FPS i reakcję dłoni z nagraniem tej samej sekwencji w uruchomionym oryginale w izolacji.

## Archiwum 0.2.2 · Kamera i skala dłoni

Przy przeciąganiu i zoomie HandInput.cpp zapamiętuje miejsce trafienia i koryguje położenie kamery na jego płaszczyźnie. Zmiany odległości są interpolowane logarytmicznie. HandVisual.cpp korzysta z odległości do celu, głębokości względem kamery i czasu klatki. Punkt odniesienia to lokalne ilustracje porad Data/tips.bik (klatki 7, 12 i 14, licząc od zera). Różne pozy i brak danych kamery nie pozwalają wyznaczyć krzywej oryginału. Do porównania w następnej sesji pozostają czas reakcji na identyczny ruch, położenie palców przy trzymaniu obiektów różnych wielkości oraz krawędzie ekranu.

Wyniki 0.2.2 z 21 grudnia 2026. Testy Pythona 31/31. Edytor EDEN_EDITOR_READY. UnrealEditor -game i Win64 Development 1920 × 1080 przeszły Tour. Po wcześniejszym błędzie przy długiej klatce zapisu obrazu test liczy odstęp od wysłania zwolnienia PPM. W obu próbach carry=1 i released=1. Pakiet przeszedł próbę rzutu, lądowania i resetu. Po ruchu kamery o 14,898 m błąd kierunku wyniósł 0,000° w precyzji logu, po zoomie 0,008°. Wysokości rzutu dłoni w pięciu kadrach przy długościach ramienia 19,6 / 83 / 241 / 501 / 2630 m wyniosły 209 / 125 / 95 / 71 / 60 px. Przy równoczesnej pracy drugiej instancji mediana wyniosła 15,41 ms, p95 24,90 ms. Nie jest to pomiar wydajności w izolacji. Podczas ręcznego sprawdzania okna utracono fokus. Nie potwierdzono pełnej sekwencji fizycznego wejścia. Logi i obrazy zapisano w Saved/Milestone-0.2.2.

## Archiwum 0.2.1 · Model i sterowanie dłonią

Dłoń jest widoczna od startu. Po 5 kliknij głaz PPM, puść i przesuń mysz. Ponowny PPM odkłada, przytrzymanie z zamachem rzuca. LPM przeciąga teren. Tools/hand.py i Tools/hand_anim.py pobierają model neutralny, skórę i pozy. Po aktualizacji starszej kopii wykonaj Prepare, Package i Tour. Na ekranie dłoń powstaje w czasie gry.

Testy 0.2.1: 31/31, EDEN_EDITOR_READY, UnrealEditor -game i Win64 Tour z EDEN_POINTER PASS, EDEN_HAND_COLLISION PASS i EDEN_CONTROLS PASS. Do 50 obiektów dodano 3 małe skały wapienne, w tym kamień po lewej na starcie. Zrzuty i logi w Saved/Milestone-0.2.1. Test położenia kursora korzysta z kontrolera UE. Brakuje porównania czasowego z oryginałem.

## Archiwum 0.2.0 · Fizyka dłoni

- EdenHand.cpp steruje chwytem, rzutem i synchronizacją z Chaos. Scenery.cpp dodaje obwiednie wybranych przeszkód. EdenIsland.cpp włącza kolizję powierzchni lądu podczas gry. Powrót do stanu początkowego przez Backspace, bez zapisów na dysku.
- Próba ręczna w [README](README.md). HandCheck.cpp wykonuje test rozłożony na kolejne klatki w ramach Tour. Na czas kompilacji i testów używaj jednego procesu UE naraz przy małej ilości wolnej pamięci.

Testy 0.2.0 zakończone. 27/27 testów Pythona, kompilacja edytora, podgląd mapy, UnrealEditor -game oraz pakiet Win64 Development 1920 × 1080. W Tour wykryto 50 ciał i 246 obwiedni przeszkód. W próbie rzutu do przodu głaz wzniósł się o 2,21 m, wylądował i po 3 s przemieścił się o 27,25 m w poziomie. Testy obejmują kontakt z terenem, gest, reset po umieszczeniu w wodzie oraz przywrócenie transformacji. W oknie gry sprawdzono 5, przeciąganie LPM i Backspace. Brak osobnego testu uderzenia w budynek. Zrzuty HandGrip.png i HandThrow.png oraz logi są w Saved/Milestone-0.2.0.

## Archiwum 0.1.2 · Pierwsza lokacja

- Zakres obejmuje wyłącznie korektę Land1. Widok początkowy i klawisz 6 odtwarzają demonstrację Drag ze skryptu samouczka. Narzędzie Tools/land1.py wyodrębnia pozycję i cel kamery do Content/Local/Opening.json. Oba punkty znajdują się wewnątrz początkowej strefy. Usunięto lustrzane odbicie świata.
- Oryginalne 14 kafli podłoża, 16 typów drzew i 9 tekstur koron zastąpiły proceduralne odpowiedniki. Obiekty pochodzą z tego samego Land1. Po aktualizacji starszej kopii wykonaj Prepare i Package. Patrz [weryfikacja](Docs/Fidelity.md) i [drzewa](Docs/Trees.md).
- 27 testów Pythona i audyt zgodności przeszły. Pozycja, kierunek i orientacja są testowane przez EDEN_OPENING. Odtwarzamy statyczne otoczenie. Brak rodziny, rekinów i przebiegu sceny. Brak porównania z oryginalnym kadrem z tego samego momentu. Woda, światło, cienie i zakres widzenia w 16:9 są przybliżone.

Edytor i pakiet Win64 Development przeszły kontrolę. W 1920 × 1080 test startu zwrócił błąd położenia 0,0000 cm względem wektora skryptu, yaw −60,1634° i pitch −21,5518°. Ruch i kolizje przeszły test regresji. W Saved/Milestone-0.1.2 jest kadr Eden4.png i wcześniejsza próba BeforeFov.png. Oba obrazy pochodzą z Eden.

## Archiwum 0.1.1 · Wierność samouczka

- Uruchom Play.cmd, klawisz 6 wraca do celu kamery Land1. Klawisz 5 włącza próbę chwytu. Przytrzymaj LPM i przesuń punkt WASD. Backspace odtwarza układ.
- Import i testy opisuje [raport zgodności](Docs/Fidelity.md). 50 modeli obiektów, 26 kafli atlasu, 354 instancje i 1395 roślin. Usunięto losowe zagęszczanie. Domyślna geometria zachowuje przekątne. Opcja -EdenSmooth zmienia wysokości pośrednie maksymalnie o 35 cm.
- Priorytetem są dalsze elementy skryptu, porównanie perspektywy i obrotów z grą, potem fizyka chwytu. Obecny stan nie obejmuje ludzi, zwierząt, strumieni ani logiki samouczka.

### Weryfikacja 0.1.1

- 21 testów Pythona zakończonych powodzeniem. Raport Saved/Fidelity.json potwierdza zgodność 47 025 węzłów z uzupełnieniem morza, przekątnych, zalania oraz pozycji i typów drzew. Porównanie sprawdza dane wejściowe renderera.
- Edytor potwierdził liczbę instancji i dwa komponenty powierzchni. W trybie -game z -EdenSmooth zaliczono test obwiedni, chwytu i powrotu do pierwotnej transformacji. 372 736 trójkątów terenu. Na ujęciu plaży wciąż widać kanciaste krawędzie. Kamera startuje nad plażą z celem samouczka, orientacja jest przybliżona.
- Test mechaniki wywołuje funkcje C++ bez fizycznego kliknięcia LPM. Nie potwierdza całej obsługi myszy. Zastosowano animację materiału dla koron. Ocena ruchu wiatru w czasie i ręczne porównanie z klasyczną grą pozostają otwarte.

Pakiet Win64 Development zbudowano i uruchomiono w 1920 × 1080 bez prezentacji na monitorze. Pięć zrzutów, kontrole kamery, odłożenia i resetu przeszły. Na trasie 10 s zebrano 2627 próbek, mediana 2,60 ms, p95 5,63 ms, minimalny prześwit nad podłożem 2,60 m. Wynik nie gwarantuje wydajności podczas gry. Kopie logów i klatek zapisano w Saved/Milestone-0.1.1.

## Archiwum 0.1.0 · Zrealizowane etapy

1. Audyt UE, Visual Studio, SDK, Blendera, narzędzi i integracji. Przegląd Light, porównanie rewizji z GitHub. LFS zainstalowany lokalnie. Sprawdzono reguły ignorowania wyjść i zasobów.
2. Inwentaryzacja 1009 plików bez błędu odczytu metadanych. Import EDN1 z 100 bloków, 225 × 209 węzłów z uzupełnieniem morza. Krok 10 m, szczyt 166,16 m. Odczyt 40 modeli i 195 instancji, w tym 36 budynków i 2 centra osad. Atlas 22 tekstur. Zachowane 1395 punktów drzew i krzewów. Raporty Saved/Inventory.json, Terrain.json i PropsReport.json.
3. Scena składa się z dwóch komponentów powierzchni oraz 50 grup z 22 709 instancjami, licząc także proceduralnie dodaną roślinność i skały. Cztery warstwy podłoża, animowany materiał wody, niebo, chmury, słońce i mgła. Kod oraz przepływ danych w [architekturze](Docs/Architecture.md).
4. Usunięto błędy wejścia Enhanced Input, podglądu bez odświeżania i UVChannelData przy streamingu. Po ocenie zrzutów poprawiono ekspozycję, model koron, atlas budynków, rozmieszczenie głazów, widoczność przy dużej wysokości oraz granice płycizn.
5. Odtworzono import z osobnej kopii plików z indeksu Git. SHA-256 siatki, obu JSON i TGA zgodne. Po skopiowaniu skompilowanego modułu edytora ponowne wygenerowanie trzech materiałów, trzech tekstur i mapy w tej kopii przeszło poprawnie.

## Wyniki weryfikacji 0.1.0

- 14/14 testów Pythona, bez pominięć. Sprawdzono pliki źródłowe, błędne wejścia, przekątne i wysokości, dekodery, UV oraz geometrię. Dodatkowo Blender CLI sprawdził dziesięć modeli scenerii.
- Kompilacje ProjectEdenEditor i ProjectEden Win64 Development zakończone powodzeniem. UAT BuildCookRun zakończył archiwizację. Edytor otworzył FirstIsland, test Python potwierdził liczbę komponentów i zapisał kadr 1600 × 900. Sprawdzono również UnrealEditor -game. W zwykłym oknie z Play.cmd potwierdzono widok zatoki, przejście klawiszem 2 do wioski i zbliżenie kółkiem.
- Trzy uruchomienia pakietu Win64 z -RenderOffscreen -EdenTour, 1920 × 1080, D3D12, RTX 4070 SUPER. Każde zarejestrowało cztery kadry i zaliczyło test przekazania W, E, R i Page Up do kontrolera. Minimalny prześwit na trasie 2,60 m.

| Próba | Próbki | Mediana | 95. percentyl |
|---|---:|---:|---:|
| 1 | 2425 | 3,92 ms | 6,23 ms |
| 2 | 2591 | 3,54 ms | 5,73 ms |
| 3 | 2706 | 3,49 ms | 5,09 ms |

Mierzono odstęp klatek z Tick podczas dziesięciu sekund ruchu po rozgrzaniu, po wykonaniu zrzutów. Budżet 60 FPS to 16,67 ms. Pomiar nie obejmuje prezentacji na monitorze, pierwszego ładowania, długiej sesji ani symulacji mieszkańców. To nie jest profil GPU ani gwarancja stałych 60 FPS.

Dowody lokalne w Saved/Milestone-0.1.0. Eden0–3.png pochodzą z EXE, EditorView.png z edytora. Są też Final-Run1–3.log i Tests.log. W Saved/Before znajdują się wcześniejsze kadry robocze. Po kolejnym pakowaniu oceniać aktualne logi i daty obrazów.

## Otwarte zagadnienia z wersji 0.1.0

- Wizualny prototyp wyspy. Oryginalna rzadka siatka daje kanciaste brzegi i stoki. Oryginalne modele budynków zachowują niską szczegółowość. Typy drzew są uproszczone. Nie potwierdzono każdej orientacji i fundamentu względem oryginału.
- Poziom wody 1,15 m i część rozkładu materiałów to decyzje artystyczne. Brak rzek, fizyki fal, przezroczystych płotów, wiatru i kolizji z roślinnością oraz budynkami. Nie przeprowadzono osobnego testu przeciągania obu przycisków myszy.
- RAW, ANM, CBN, SAD i pozostałe formaty opisano według rozpoznanych metadanych. Nie wdrożono ich pełnego odtwarzania. Brak grywalnej kampanii, dłoni, mieszkańców i AI. Następne prace to porównanie referencji, LOD i kolizje kamery, następnie pierwsza interakcja.
