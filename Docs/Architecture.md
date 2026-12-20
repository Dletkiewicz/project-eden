# Architektura

## Przepływ danych

1. Python poza silnikiem sprawdza lokalne źródła i zapisuje pośrednią siatkę [EDN1](Terrain.md), [obiekty](Props.md), atlas i [drzewa](Trees.md). Nie interpretuje skryptów jako kodu.
2. Python w edytorze importuje tekstury, buduje cztery materiały i poziom FirstIsland z aktorem AEdenIsland oraz PlayerStart. Te pliki można odtworzyć po sklonowaniu. UAT pakuje Content/Local przez UFS i zasoby /Game/Generated.
3. Po otwarciu poziomu odroczone wywołanie na wątku gry tworzy podgląd w edytorze. W grze robi to BeginPlay. Transient komponenty nie są zapisywane z mapą. Wszystkie obiekty sceny używają tego samego lokalnego początku.
4. FIslandGrid sprawdza nagłówek, rozmiar i sumy wag. Poziome metry X,Z źródła stają się X,Y w UE. Przeliczenie na centymetry to 100 × (X − 2000, 2600 − Z, Y). Wysokość jest osią Z. FIslandGrid::Ground interpoluje barycentrycznie po tych samych przekątnych, których używa renderer.
5. AEdenIsland::Surface buduje dwie siatki ProceduralMeshComponent. Kolor wierzchołka terenu przechowuje wagi czterech warstw. Kolor podłoża pochodzi z 14 oryginalnych kafli i par materiałów LND. Wagi EDN1 wpływają tylko na normalne. W siatce oceanu kanały R i G wyznaczają płyciznę i pianę według odległości od brzegu. HLSL animuje normalne i pianę. Brak symulacji hydrodynamicznej.
6. Scenery.cpp odwraca znak drugiej osi pośredniej, liczy normalne i buduje jedną UStaticMesh na wariant. UV ujemne wybiera kolor wierzchołka zamiast próbkowania atlasu. Każdy wariant ma jeden UInstancedStaticMeshComponent. Pozycje wynikają ze skryptu. Dla drzew kanał alfa wierzchołków wyznacza siłę odchylenia przez wiatr. Faza zależy od instancji. Lokalne dane są zaufanym wynikiem konwerterów. Nie ma ścieżki ładowania z internetu.
7. AEdenMode wybiera AEdenCamera. Interpolowane są punkt obserwacji, odległość, nachylenie i azymut. Pozycja oka pozostaje co najmniej 2,6 m nad powierzchnią terenu lub wody. Kamera podnosi się nad osiowo wyrównanymi obwiedniami instancji. Obiekty pomiędzy okiem a celem nadal mogą zasłaniać widok.
8. EdenHand.cpp wybiera instancję według poziomej odległości od znacznika. Każdy głaz i zabawka mają niewidoczną sferę USphereComponent. Jej środek wyznacza środek lokalnej obwiedni modelu, a promień połowa początkowej wysokości obwiedni świata. Pozycja i obrót ciała wracają do instancji z uwzględnieniem przesunięcia lokalnego środka względem początku modelu.
9. Chwyt aktywuje symulację Chaos, wyłącza grawitację i prowadzi ciało w stronę celu tłumioną sprężyną. Prędkość ruchu myszy jest filtrowana ze stałą 85 ms. Poniżej 4 m/s zwolnienie chwytu oznacza upuszczenie. Powyżej progu nadawana jest prędkość od 5,5 do 24,5 m/s. Spacja daje stałe 15,5 m/s pod kątem 26°. Zmiana kadru i wyłączenie dłoni zwalniają chwyt bez rzutu.
10. Po zwolnieniu działa grawitacja, ciągłe wykrywanie kolizji i tłumienie. Ciało styka się z siatką terenu, obróconymi pudełkami części zabudowy, płotów i skał oraz pozostałymi sferami. Nietknięte i uśpione przedmioty są nieruchome. Roślinność, brama i wejścia pozostają bez kolizji. Kształt sfery może powodować przenikanie krawędzi nieregularnych modeli. Woda przywraca położenie początkowe bez symulacji wyporu.


## Granice systemów

Działa jeden moduł runtime ProjectEden, z oddzielnym odczytem siatki, prezentacją i sterowaniem. Narzędzia importu mają osobny cykl życia. Logika symulacji, AI, interfejs i zapis to kolejne etapy. Nie ma jeszcze ich implementacji.

Docelowy stan świata będzie zawierał stabilne identyfikatory, współrzędne w metrach, czas symulacji i zdarzenia. Renderer odwzoruje stan w komponentach UE. Wejście gracza i AI będą wysyłały polecenia przez te same reguły świata. Interfejs będzie czytał migawki. Zapis będzie obejmował wersję schematu, identyfikator mapy, ziarna losowe i zmiany w stanie, bez wskaźników UE i bez dotykania zapisów oryginału.

## Projekt obserwowalnego AI chowańca

Na każdym kroku zapisać lokalnie identyfikator, czas, spostrzeżenia, potrzeby, emocje, relacje, dostępne zachowania, odrzucone warunki oraz składniki oceny i wybór. Krótka pamięć łączy zdarzenia z reakcją gracza. Utrwalone skojarzenia przechowują liczbę obserwacji, niepewność i zmianę preferencji po nagrodzie lub karze. Oddzielić wnioskowanie od wykonania w świecie. Do testów wprowadzić odtwarzanie tych samych zdarzeń i porównanie wyniku przy stałym ziarnie. Panel diagnostyczny powinien umieć wyjaśnić zmianę decyzji po pokazie gracza, bez wpływu na symulację.
