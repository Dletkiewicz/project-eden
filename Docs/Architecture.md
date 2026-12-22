# Architektura

## Przepływ danych

1. Python poza silnikiem sprawdza lokalne źródła i zapisuje pośrednią siatkę [EDN1](Terrain.md), [obiekty](Props.md), atlas i [drzewa](Trees.md). Nie interpretuje skryptów jako kodu.
2. Python w edytorze importuje tekstury, buduje cztery materiały i poziom FirstIsland z aktorem AEdenIsland oraz PlayerStart. Te pliki można odtworzyć po sklonowaniu. UAT pakuje Content/Local przez UFS i zasoby /Game/Generated.
3. Po otwarciu poziomu odroczone wywołanie na wątku gry tworzy podgląd w edytorze. W grze robi to BeginPlay. Transient komponenty nie są zapisywane z mapą. Wszystkie obiekty sceny używają tego samego lokalnego początku.
4. FIslandGrid sprawdza nagłówek, rozmiar i sumy wag. Poziome metry X,Z źródła stają się X,Y w UE. Przeliczenie na centymetry to 100 × (X − 2000, 2600 − Z, Y). Wysokość jest osią Z. FIslandGrid::Ground interpoluje barycentrycznie po tych samych przekątnych, których używa renderer.
5. AEdenIsland::Surface buduje dwie siatki ProceduralMeshComponent. Kolor wierzchołka terenu przechowuje wagi czterech warstw. Kolor podłoża pochodzi z 14 oryginalnych kafli i par materiałów LND. Wagi EDN1 wpływają tylko na normalne. W siatce oceanu kanały R i G wyznaczają płyciznę i pianę według odległości od brzegu. HLSL animuje normalne i pianę. Brak symulacji hydrodynamicznej.
6. Scenery.cpp odwraca znak drugiej osi pośredniej, liczy normalne i buduje jedną UStaticMesh na wariant. UV ujemne wybiera kolor wierzchołka zamiast próbkowania atlasu. Każdy wariant ma jeden UInstancedStaticMeshComponent. Pozycje wynikają ze skryptu. Dla drzew kanał alfa wierzchołków wyznacza siłę odchylenia przez wiatr. Faza zależy od instancji. Lokalne dane są zaufanym wynikiem konwerterów. Nie ma ścieżki ładowania z internetu.
7. AEdenMode wybiera AEdenCamera. Interpolowane są punkt obserwacji, odległość, nachylenie i azymut. Pozycja oka pozostaje co najmniej 2,6 m nad powierzchnią terenu lub wody. Kamera podnosi się nad osiowo wyrównanymi obwiedniami instancji. Obiekty pomiędzy okiem a celem nadal mogą zasłaniać widok.
8. HandInput.cpp wyznacza promień z położenia kursora, sprawdza teren i sfery obiektów. LPM przesuwa kamerę względem uchwyconego punktu. HandVisual.cpp nakłada teksturę na lokalną siatkę dłoni, korzysta z lokalnej animacji kości i umieszcza palec na promieniu. Przy LPM kamera przesuwa się po płaszczyźnie o nachyleniu oszacowanym z próbek wysokości w kierunku widoku. Uchwyt pozostaje w punkcie pierwszego trafienia. Kółko zmienia odległość od środka widoku, a ruch od górnej lub dolnej krawędzi zmienia kąt przy nieruchomym oku. Ruch nadgarstka nie przesuwa miejsca wskazanego myszą. Dłoń jest ustawiana przy trafieniu w świat i rzuca cień. Rozmiar dłoni zależy od odległości do celu. Wygładzanie skali i przechyłu nadgarstka uwzględnia czas klatki.
9. Pierwszy PPM aktywuje fizykę Chaos. EdenHand.cpp wyłącza grawitację i prowadzi ciało tłumioną sprężyną również po puszczeniu przycisku. Kolejne naciśnięcie rozpoczyna pomiar zamachu. Zwolnienie kończy chwyt odłożeniem lub rzutem. Każda ruchoma instancja podąża za własną sferą z uwzględnieniem lokalnego środka modelu.
10. Po zwolnieniu działa grawitacja, ciągłe wykrywanie kolizji i tłumienie. Ciało styka się z siatką terenu, obróconymi pudełkami części zabudowy, płotów i skał oraz pozostałymi sferami. Nietknięte i uśpione przedmioty są nieruchome. Roślinność, brama i wejścia pozostają bez kolizji. Kształt sfery może powodować przenikanie krawędzi nieregularnych modeli. Woda przywraca położenie początkowe bez symulacji wyporu.


## Dłoń i kontakt z podłożem

HandRig.cpp próbkuje 12 z 18 ścieżek HBN. Łączy lokalne obroty przez SLERP, interpoluje przesunięcia, składa hierarchię i na końcu zamienia osie. Dwie środkowe klatki spoczynku są identyczne. Delikatny ruch palców wynika z próbkowania ścieżek kierunkowych z przesunięciem fazy. Długość przejścia zależy od stanu interakcji. Pozycja myszy trafia do obliczeń od razu. Wygładzane są przechył, skala i wagi póz. Przy opuszczaniu obiektu działa wąski margines do 10 cm na obwodzie jego sfery.

HandContact.h ustala prześwit względem wyższej powierzchni gruntu i wody. Najpierw szuka punktu wzdłuż promienia do oka. Ogranicza ten ruch do 48 cm oraz 1,8% odległości. Następnie koryguje obrót nadgarstka wokół wierzchołka 75, sprawdzając położenie siatki względem terenu. Limit obrotu 53° ogranicza wykręcanie dłoni kosztem możliwego przenikania na urwiskach. Przy chwycie obowiązuje osobna kotwica. Korekta wizualna nie steruje kamerą ani ciałami Chaos.

## Granice systemów

Działa jeden moduł runtime ProjectEden, z oddzielnym odczytem siatki, prezentacją i sterowaniem. Narzędzia importu mają osobny cykl życia. Logika symulacji, AI, interfejs i zapis to kolejne etapy. Nie ma jeszcze ich implementacji.

Docelowy stan świata będzie zawierał stabilne identyfikatory, współrzędne w metrach, czas symulacji i zdarzenia. Renderer odwzoruje stan w komponentach UE. Wejście gracza i AI będą wysyłały polecenia przez te same reguły świata. Interfejs będzie czytał migawki. Zapis będzie obejmował wersję schematu, identyfikator mapy, ziarna losowe i zmiany w stanie, bez wskaźników UE i bez dotykania zapisów oryginału.

## Projekt obserwowalnego AI chowańca

Na każdym kroku zapisać lokalnie identyfikator, czas, spostrzeżenia, potrzeby, emocje, relacje, dostępne zachowania, odrzucone warunki oraz składniki oceny i wybór. Krótka pamięć łączy zdarzenia z reakcją gracza. Utrwalone skojarzenia przechowują liczbę obserwacji, niepewność i zmianę preferencji po nagrodzie lub karze. Oddzielić wnioskowanie od wykonania w świecie. Do testów wprowadzić odtwarzanie tych samych zdarzeń i porównanie wyniku przy stałym ziarnie. Panel diagnostyczny powinien umieć wyjaśnić zmianę decyzji po pokazie gracza, bez wpływu na symulację.
