# Plan rozwoju

## 0.1.0 · The First Island

- Lokalny import wyspy oraz części statycznej scenerii, kamera, materiały i wersja Win64.
- Kontrole w [stanie projektu](PROJECT_STATE.md).

## 0.1.1 · Weryfikacja krajobrazu

- [Audyt Land1](Docs/Fidelity.md), obiekty i roślinność według skryptu, dodatkowa geometria, wiatr i podstawowy chwyt.

## 0.1.2 · Zgodność treści

- Sprawdzić brakujące strumienie, pola, latarnie i pozostałe typy skryptu. Przed kolejną wyspą rozszerzyć raport dla jej danych.

- Porównać kąty i położenie budynków oraz punkty brzegowe z referencjami oryginału. Poprawić ostre przejścia skał i osadzenie głazów.
- Zmierzyć czas klatek podczas zwykłej gry w 1080p i przy pełnym obrocie nad zwartym lasem. Rozszerzyć test kolizji kamery o widoczność celu oraz test myszy i kółka.
- Sprawdzić LOD lasu, drogę do wioski, przezroczystość płotów, wahania wody i wiatr.

## 0.2.0 · Pierwsza interakcja

- Chwyt i rzut głazami oraz zabawkami z użyciem sfer Chaos, kontakt z terenem i reset w wodzie.

## 0.2.1 · Dłoń

- Neutralny model lokalny, pozy palców, przeciąganie terenu, przenoszenie i rzut drugim PPM.

## 0.2.2 · Kamera i skala dłoni

- Kalibracja względem lokalnych kadrów porad, zoom do wskazanego miejsca i test przeciągania.

## 0.2.3 · Kontakt dłoni z terenem

- Ruch w przestrzeni świata, cień i porównanie reakcji kamery z zapisami gestów HND.
- Dalszą kontrolę ruchu i kontaktu opisuje etap 0.2.4.

## 0.2.4 · The Living Hand

- Animacja palców i nadgarstka na szkielecie, kontakt z terenem i stabilizacja wyboru przedmiotu.
- Powtarzalny test Living przy trzech krokach symulacji i lokalne nagranie w UE.

## 0.2.5 · Dłoń i kamienie

- Kalibracja rozmiaru według dwóch zrzutów, osobna dynamika przenoszenia i zamachu.
- Interaktywne odłamki, maksymalnie trzy poziomy podziału oraz test Rock.

## Kolejne prace nad interakcją

- Porównać nagrania gestów z oryginału i Eden. Zmierzyć ustawienie dłoni nad grzbietami, na prawo od środka widoku i powyżej horyzontu.

- Dokładniejsze bryły zabawek i skał, reakcje na zderzenia, wypór oraz porównanie animacji dłoni klatka po klatce.
- Oddzielić dane symulacji, polecenia gracza i odtwarzalny zapis Eden. Zweryfikować cykl zapis–odczyt.

## Następne etapy

1. Wioska z zasobami, budowaniem i populacją. Zmierzyć koszt aktorów, zanim zapadnie decyzja o Mass.
2. Jeden mieszkaniec od L3D przez szkielet i ANM po spojrzenie, mruganie i IK. Porównać głowę i dłonie z osiągnięciami Light.
3. Chowaniec z obserwowalną pamięcią, potrzebami, uczeniem, emocjami, więzią i osobowością. Dalsze prace nad CBN, zmianami sylwetki, interakcjami i walką.
4. Gesty i cuda, wiara, wpływy, moralność oraz efekty Niagara. Dzień, pogoda, rzeki, dźwięk i kampania.

Zakres kolejnych etapów zależy od wyników testów, jakości i budżetu 16,67 ms na klatkę.
