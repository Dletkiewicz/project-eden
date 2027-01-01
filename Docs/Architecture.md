# Architektura

## Przepływ danych

1. Python poza silnikiem sprawdza lokalne źródła i zapisuje pośrednią siatkę [EDN1](Terrain.md), [obiekty](Props.md), atlas i [drzewa](Trees.md) oraz [dane osad](Village.md). Nie interpretuje skryptów jako kodu.
2. Python w edytorze importuje tekstury, buduje cztery materiały i poziom FirstIsland z aktorem AEdenIsland oraz PlayerStart. Te pliki można odtworzyć po sklonowaniu. UAT pakuje Content/Local przez UFS i zasoby /Game/Generated.
3. Po otwarciu poziomu odroczone wywołanie na wątku gry tworzy podgląd w edytorze. W grze robi to BeginPlay. Transient komponenty nie są zapisywane z mapą. Wszystkie obiekty sceny używają tego samego lokalnego początku.
4. FIslandGrid sprawdza nagłówek, rozmiar i sumy wag. Poziome metry X,Z źródła stają się X,Y w UE. Przeliczenie na centymetry to 100 × (X − 2000, 2600 − Z, Y). Wysokość jest osią Z. FIslandGrid::Ground interpoluje barycentrycznie po tych samych przekątnych, których używa renderer.
5. AEdenIsland::Surface buduje dwie siatki ProceduralMeshComponent. Kolor wierzchołka terenu przechowuje wagi czterech warstw. Kolor podłoża pochodzi z 14 oryginalnych kafli i par materiałów LND. Wagi EDN1 wpływają tylko na normalne. W siatce oceanu kanały R i G wyznaczają płyciznę i pianę według odległości od brzegu. HLSL animuje normalne i pianę. Brak symulacji hydrodynamicznej.
6. Scenery.cpp odwraca znak drugiej osi pośredniej, liczy normalne i buduje jedną UStaticMesh na wariant. UV ujemne wybiera kolor wierzchołka zamiast próbkowania atlasu. Każdy wariant ma jeden UInstancedStaticMeshComponent. Pozycje wynikają ze skryptu. Dla drzew kanał alfa wierzchołków wyznacza siłę odchylenia przez wiatr. Faza zależy od instancji. Lokalne dane są zaufanym wynikiem konwerterów. Nie ma ścieżki ładowania z internetu.
7. AEdenMode wybiera AEdenCamera. Interpolowane są punkt obserwacji, odległość, nachylenie i azymut. Pozycja oka pozostaje co najmniej 2,6 m nad powierzchnią terenu lub wody. Kamera podnosi się nad osiowo wyrównanymi obwiedniami instancji. Obiekty pomiędzy okiem a celem nadal mogą zasłaniać widok.
8. HandInput.cpp wyznacza promień z położenia kursora, sprawdza teren i sfery obiektów. LPM przesuwa kamerę względem uchwyconego punktu. HandVisual.cpp nakłada teksturę na lokalną siatkę dłoni, korzysta z lokalnej animacji kości i umieszcza palec na promieniu. Przy LPM kamera przesuwa się po płaszczyźnie o nachyleniu oszacowanym z próbek wysokości w kierunku widoku. Uchwyt pozostaje w punkcie pierwszego trafienia. Kółko zmienia odległość od środka widoku, a ruch od górnej lub dolnej krawędzi zmienia kąt przy nieruchomym oku. Ruch nadgarstka nie przesuwa miejsca wskazanego myszą. Dłoń jest ustawiana przy trafieniu w świat i rzuca cień. Rozmiar dłoni zależy od odległości do celu. Wygładzanie skali i przechyłu nadgarstka uwzględnia czas klatki.
9. HandInput.cpp zapamiętuje pozycję naciśnięcia PPM. Dla kamienia o promieniu przynajmniej 60 cm stuknięcie wywołuje SplitRock. Po osiągnięciu limitu podziału stuknięcie podnosi fragment. Przytrzymanie przez 0,20 s lub ruch dłuższy niż 0,9% wysokości ekranu wybiera chwyt. Pozostałe przedmioty można podnieść od razu. Po puszczeniu PPM obiekt zostaje w dłoni. Kolejne naciśnięcie rozpoczyna zamach, a zwolnienie odkłada przedmiot lub nadaje prędkość rzutu.
10. Po zwolnieniu działa grawitacja, ciągłe wykrywanie kolizji i tłumienie. Ciało styka się z siatką terenu, obróconymi pudełkami części zabudowy, płotów i skał oraz pozostałymi sferami. Nietknięte i uśpione przedmioty są nieruchome. Roślinność, brama i wejścia pozostają bez kolizji. Kształt sfery może powodować przenikanie krawędzi nieregularnych modeli. Woda przywraca położenie początkowe bez symulacji wyporu.


## Dłoń i kontakt z podłożem

HandRig.cpp próbkuje 12 z 18 ścieżek HBN. Łączy lokalne obroty przez SLERP, interpoluje przesunięcia, składa hierarchię i na końcu zamienia osie. Dwie środkowe klatki spoczynku są identyczne. Delikatny ruch palców wynika z próbkowania ścieżek kierunkowych z przesunięciem fazy. Długość przejścia zależy od stanu interakcji. Pozycja myszy trafia do obliczeń od razu. Wygładzane są przechył, skala i wagi póz. Przy opuszczaniu obiektu działa wąski margines do 10 cm na obwodzie jego sfery.

HandContact.h ustala prześwit względem wyższej powierzchni gruntu i wody. Najpierw szuka punktu wzdłuż promienia do oka. Ogranicza ten ruch do 48 cm oraz 1,8% odległości. Następnie koryguje obrót nadgarstka wokół wierzchołka 75, sprawdzając położenie siatki względem terenu. Limit obrotu 53° ogranicza wykręcanie dłoni kosztem możliwego przenikania na urwiskach. Przy chwycie obowiązuje osobna kotwica. Korekta wizualna nie steruje kamerą ani ciałami Chaos.

## Chwyt i rozłupywanie

Przy przenoszeniu algorytm szuka wzdłuż promienia punktu, w którym skała znajduje się 3 m nad gruntem, a górna kotwica pokrywa się z pozycją myszy. W tej samej klatce przesuwa sferę z testem kolizji i aktualizuje instancję siatki. Na niskim ujęciu i przy przeszkodach pierwszeństwo ma ochrona przed przenikaniem. Tylko zamach ma opóźnienie wykładnicze o stałej czasu 45 ms. Prędkość startowa wynika z oddzielnego pomiaru ruchu myszy.

RockBreak.cpp dzieli ruchome kamienie na dwie osobne instancje tej samej siatki. Każda otrzymuje połowę masy i skalę równą pierwiastkowi sześciennemu z 0,5 względem rodzica. Limit wynosi trzy poziomy i minimum 20 cm promienia fragmentu. Po rzucie z prędkością co najmniej 18 m/s zdarzenie Chaos może oznaczyć kamień do podziału, jeśli impuls normalny podzielony przez masę wynosi co najmniej 5 m/s. Właściwa zmiana listy ciał następuje po iteracji SyncBodies. Backspace usuwa dodane instancje w odwrotnej kolejności i odtwarza zapisane transformaty.

## Granice systemów

Działa jeden moduł runtime ProjectEden, z oddzielnym odczytem siatki, prezentacją i sterowaniem. Narzędzia importu mają osobny cykl życia. AEdenCamera prowadzi sesję wioski. FVillageSimulation zarządza czasem, potrzebami, decyzjami i rezerwacjami mieszkańców. VillagerVisual i VillageLandscape pokazują stan świata. AEdenMenu steruje pauzą i rysuje informacje o wiosce. Szczegóły zawiera [opis wioski](Village.md).

Współrzędne w symulacji są w centymetrach. Rekordy zachowują stałe identyfikatory przez całą sesję. Przyszły zapis Eden powinien obejmować wersję schematu, identyfikator mapy, stan generatora losowego, zegar i rekordy wraz z ich powiązaniami. Zasoby renderera i indeksy przestrzenne można odbudować. Wersja 0.5.0 zachowuje na dysku wyłącznie ustawienia.

## Dźwięk

AEdenCamera przekazuje widok i zdarzenia do FEdenAudio. VillageAudio czyta stabilne identyfikatory, stan i fazę widocznych czynności. Symulacja nie zależy od odtwarzania. Na starcie FEdenAudioBank ładuje wybrane fragmenty wskazane przez lokalny manifest. Kolejka z jednym producentem i jednym odbiorcą przekazuje polecenia do FEdenMixer. Zawartość banku pozostaje niezmienna przez czas życia źródła proceduralnego. FEdenAudioCapture jest aktywne tylko w próbach trasy. [Dane, przypisania i pomiary](Audio.md).

## Projekt obserwowalnego AI chowańca

[Analiza działania chowańców, lokalny indeks i pierwsza próba](Creatures.md) opisują źródła, ograniczenia i miejsca integracji z dłonią oraz wioską.

Na każdym kroku zapisać lokalnie identyfikator, czas, spostrzeżenia, potrzeby, emocje, relacje, dostępne zachowania, odrzucone warunki oraz składniki oceny i wybór. Krótka pamięć łączy zdarzenia z reakcją gracza. Utrwalone skojarzenia przechowują liczbę obserwacji, niepewność i zmianę preferencji po nagrodzie lub karze. Oddzielić wnioskowanie od wykonania w świecie. Do testów wprowadzić odtwarzanie tych samych zdarzeń i porównanie wyniku przy stałym ziarnie. Panel diagnostyczny powinien umieć wyjaśnić zmianę decyzji po pokazie gracza, bez wpływu na symulację.
