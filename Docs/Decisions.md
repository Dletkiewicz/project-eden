# Rejestr decyzji · 0.1.0

| Decyzja | Powód i konsekwencje | Kiedy wrócić |
|---|---|---|
| 001. Niezależny import lokalny w Pythonie | Kontrola wersji, testy bez edytora, oddzielenie źródeł od pakowania. OpenBlack służy do analizy formatów. [Źródła i licencje](Formats.md). | Zmiana wydania gry lub formatu. |
| 002. Własna siatka EDN1 i ProceduralMeshComponent | 47 025 węzłów i dwie przekątne pól. Można zachować oryginalną triangulację i bezpośrednio próbkować grunt. Brak narzędzi rzeźbienia Landscape. | Potrzeba malowania poziomu, deformacji albo strumieniowania. |
| 003. Jedna mapa i 50 grup ISM | Mała mapa, wspólne modele, kontrola powtarzalności i rozmiaru. Budowanie siatek przy uruchomieniu obciąża CPU. | Zmierzyć rozruch i porównać z gotowymi Static Mesh przed kolejną wyspą. |
| 004. D3D12, ruchome słońce, Sky Atmosphere, chmury wolumetryczne, cienie kaskadowe, TAA | Pierwszy pomiar dotyczy tej konfiguracji. Lumen, Nanite, PCG, Mass i World Partition wymagają osobnego porównania jakości i kosztu. | Rozbudowa symulacji, geometrii oraz oświetlenia. |
| 005. Osobne dane źródłowe i wynikowe | Gra i Light tylko do odczytu. Eksporty, buildy i zrzuty pozostają poza Git. LFS dla przyszłych własnych uasset, umap, blend, fbx i glb. | Każdy nowy rodzaj danych lub licencja. |
| 006. Kolorowane wierzchołki roślin i atlas UV dla domów | Próba samych kolorów na domach utraciła detale ścian i dachów. Atlas 2048² grupuje 22 obrazy z obramowaniem i zachowuje szczegóły. | Przezroczystość płotów, nowe materiały dachów i LOD. |

## Zastosowanie ustaleń z BW-Light-Tools

Porównano lokalny HEAD i zdalne HEAD 1554891 wersji 0.4.0, README, ROADMAP, CHANGELOG, instrukcje i kod narzędzi. Landscape.cs i manifest pomagają identyfikować LND, Detail.cs opisuje atlas. Villagers.cs, narzędzia People i Visual opisują granice części L3D, przypisania kości oraz maski. Learning/build.ps1 weryfikuje układ Info. Własne narzędzia Eden odczytują obiekty statyczne, omijają warianty szkieletowe i nie zapisują parametrów nauki. Obsługa Win32 w Light.cs, rejestr profili, dgVoodoo2 i odwracalny instalator są specyficzne dla poprzedniego silnika. Eden nie wymaga ich uruchamiania.

## 0.1.1 · Priorytet zgodności mapy

Każdy trójkąt LND dzielimy na cztery, zachowując oryginalną płaszczyznę. W trybie -EdenSmooth środek krawędzi otrzymuje korektę Hermite’a z gradientów końców. Ograniczają ją rozpiętość wysokości, połowa odległości od lustra wody i limit 35 cm. Rozmieszczenie obiektów i test wysokości korzystają z LND w obu wariantach. Na stokach może wystąpić różnica między powierzchnią a podstawą modelu.

Kamera i dłoń dzielą listę obwiedni instancji w centymetrach. Przy 1749 pozycjach sprawdzamy listę liniowo. Przed rozbudową populacji należy zmierzyć koszt i rozważyć indeks przestrzenny.

## 0.2.4 · Lokalna animacja dłoni

Przy 141 wierzchołkach z jedną kością na wierzchołek obliczamy pozycje na CPU. Pozwala to od razu użyć końcowej geometrii do kontroli kontaktu. Nadgarstek pozycjonuje Eden, a oryginalną ścieżkę korzenia zachowujemy do porównań. Podwójne zastosowanie ruchu korzenia przesuwałoby punkt wskazania. Ruch palca i kamery korzysta z bieżącego trafienia. Pozycja przy puszczeniu jest interpolowana w przestrzeni projekcji, żeby ograniczyć skok przy dużej różnicy odległości.

## 0.2.5 · Ruch bez opóźnienia i rozłupywanie

Po puszczeniu przedmiotu dłoń od razu wraca do bieżącej pozycji kursora. Wyłącznie kolejne przytrzymanie PPM uruchamia wygładzanie położenia. Ruch nadgarstka i palców nadal ma własną animację. Poprzedni próg testu panoramy 40 px był sprzeczny z dostarczonymi referencjami. Test skali kontroluje teraz zakres rzutu siatki dla każdego widoku.

Odłamki używają mniejszych, obróconych instancji dostępnej siatki kamienia. Można je ponownie podnosić i rzucać. Nie wykonujemy cięcia geometrii. Progi PPM, prędkości i impulsu ustalono roboczo dla Eden. Zweryfikować ponownie przy zmianie modeli lub kształtów kolizji.
