# Historia zmian

## 0.2.6 · 2026-12-22 · Widoczność dłoni

- Dłoń pozostaje widoczna przed koronami drzew i inną geometrią zasłaniającą wskaźnik. Zwykłe oświetlenie i cień dłoni nadal pochodzą z głównej siatki.

## 0.2.5 · 2026-12-22 · Dłoń i kamienie

- Mniejsza dłoń z uwzględnieniem odległości i nachylenia widoku. Skala przy oddaleniu odpowiada w przybliżeniu proporcjom z dwóch dostarczonych zrzutów.
- Przenoszenie bez opóźnienia i wyczuwalny opór tylko podczas zamachu po ponownym naciśnięciu PPM.
- Krótki PPM rozłupuje ruchomy głaz. Przytrzymanie lub przesunięcie podnosi go. Po mocnym rzucie kamień może pęknąć przy uderzeniu. Backspace przywraca oryginalne obiekty.
- Test Rock kontroluje rozpad, przenoszenie, zamach, podniesienie fragmentu, limit podziału i reset.

## 0.2.4 · 2026-12-22 · The Living Hand

- Import 18 ścieżek z lokalnego HBN. Szkielet dłoni korzysta z 22 kości, interpolacji lokalnych obrotów i kierunkowych ruchów palców.
- Nadgarstek reaguje na prędkość ruchu, nachylenie gruntu i poziom wody. Na płaskim piasku palec zbliża się do podłoża podczas przeciągania.
- Zmiana ułożenia przy najeździe, chwycie i puszczeniu. Margines wyjścia stabilizuje wskazanie przy brzegu obiektu. Po rzucie dłoń wraca do kursora niezależnie od lotu przedmiotu.
- Zadanie Living dla pakietu Win64 oraz opcjonalny zapis klatek przy użyciu -EdenFilm. Po aktualizacji z poprzedniej wersji odśwież Hand.json poleceniem `python Tools/hand.py` i przebuduj pakiet.

## 0.2.3 · 2026-12-21 · Kontakt dłoni z terenem

- Dłoń nad ziemią znajduje się przy trafieniu promienia. Nadgarstek reaguje na obie osie ruchu, zanika na końcu siatki i rzuca cień z bliska.
- Wskazanie startowe pochodzi z pierwszego pokazu przeciągania. Sterowanie myszą inicjalizuje się po przejęciu postaci przez kontroler.
- Zmieniono pole widzenia, kierunek obrotu przy krawędzi i reakcję przeciągania. Pochylenie przy krawędzi obraca widok wokół oka. Zoom zachowuje środek widoku.
- Tour odtwarza ruchy myszy z trzech lokalnych plików HND i mierzy błąd względem zapisu.

## 0.2.2 · 2026-12-21 · Kamera i skala dłoni

- Przeciąganie terenu zachowuje punkt uchwytu, a kółko myszy przybliża wybrane miejsce. Prędkość obrotu uwzględnia rozdzielczość.
- Zmieniono ułożenie palców i nadgarstka oraz płynną zmianę wielkości dłoni od zbliżenia do panoramy.
- Tour mierzy błąd kierunku po przeciąganiu i przybliżaniu oraz rozmiar rzutu siatki dłoni na ekran.

## 0.2.1 · 2026-12-21 · Dłoń gracza

- Dodano widoczny od startu model neutralnej dłoni z teksturą i pozami z danych gracza.
- Powiązano położenie palca z myszą, chwyt i rzut z PPM, przeciąganie terenu z LPM oraz obrót z wciśniętym kółkiem.
- Dodano kontrolę importu i test zachowania chwytu po puszczeniu PPM.

## 0.2.0 · 2026-12-20 · Fizyka dłoni

- Włączono symulację Chaos dla chwytanych głazów i zabawek, grawitację, kolizje i obrót podczas lotu.
- Dodano sterowanie wysokością, rzut gestem, rzut spacją, podgląd toru i przywracanie przedmiotów po kontakcie z wodą.
- Rozszerzono Tour o próbę upuszczenia, lotu, kontaktu z podłożem, gestu i resetu.

## 0.1.2 · 2026-12-20 · Pierwsza lokacja

- Przywrócono widok nauki przesuwania kamery na podstawie skryptu Drag. Sprawdzono go względem granic strefy początkowej i skorygowano orientację osi dla świata, sterowania i obiektów.
- Przywrócono źródłowe modele i tekstury roślin oraz podłoże z kafli Land1. Widok otwarcia jest pierwszym kadrem testu Win64.

## 0.1.1 · 2026-12-20 · Land1

- Dodano niezależny audyt LND i rozmieszczenia oraz powrót do celu kamery samouczka. Usunięto losowe pozycje scenerii.
- Rozszerzono import o 159 obiektów i pełniejsze transformacje 241 instancji. Dodano kamienne cokoły dla sześciu wariantów domów.
- Zagęszczono teren, dodano opcjonalne wygładzanie, cztery warianty drzew i ruch koron. Zmieniono pianę, kierunek słońca i światło nieba.
- Kamera omija obwiednie. Prototyp dłoni przenosi głazy i zabawki oraz przywraca układ. Test pakietu sprawdza pięć ujęć i zmianę transformacji.

## 0.1.0 · 2026-12-20 · The First Island

- Utworzono prywatny projekt C++ UE 5.9 i narzędzia do lokalnej konwersji wyspy, katalogowania formatów, kompilacji, pakowania oraz testów.
- Odtworzono siatkę Land1, warstwy trawy, ziemi, piasku i skał, ocean z animowanym materiałem, oświetlenie i atmosferę.
- Umieszczono 195 obiektów ze skryptu, odtworzono UV z 22 tekstur i wykorzystano 1395 punktów roślinności. Dodano autorskie modele drzew, krzewów, traw, kwiatów i głazów.
- Dodano płynną kamerę z czterema widokami, ochroną przed zejściem pod grunt i trybem pomiarowym.
- Poprawiono podgląd w edytorze przy wyłączonym odświeżaniu, metadane UV w buildzie Windows i czytelność panoramy.
- Zakres testów i ograniczenia są w [PROJECT_STATE.md](PROJECT_STATE.md).
