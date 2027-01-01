# Plan rozwoju

## Zasada remasteru

Punktem odniesienia jest Black & White z 2001 roku. Zachowujemy zasady, charakter i zakres oryginału. Autorskie rozszerzenia AI opisujemy osobno od ustaleń historycznych. Gdy brakuje potwierdzenia, opisujemy lukę i oddzielamy techniczne przybliżenia od ustalonych zachowań.

## 0.20.0 · Wychowanie i autonomia

- Przenieść test dwóch zastosowań leczenia na podlewanie i gaszenie, gdy pojawią się oba skutki w świecie.
- Porównać style wychowania w dłuższych rozgrywkach na wyspie. Obecne próby pięciu stylów mierzą wybory modelu.
- Powiązać wiedzę chowańca z przyszłym zapisem całej wyspy. Dziś po restarcie odtwarzany jest profil wiedzy.

## 0.19.0 · Pierwsza wyspa

Krowa [eksperymentuje z przedmiotami](Docs/CreatureObjects.md) i zachowuje [profil wiedzy](Docs/CreatureMemory.md) po zamknięciu gry.

- Zmierzyć tempo wygaszania ocen i częstość powtórzeń w porównywalnych warunkach w grze PL. Sprawdzić uczenie się różnych zastosowań tego samego przedmiotu w długiej sesji.
- Porównać ułożenie dłoni i pracę łokci podczas [chwytu](Docs/CreatureGrasp.md). Pozostają interakcje z drzewami, ludźmi i zwierzętami.
- Przy zapisie wyspy powiązać profil z konkretnym światem i odtworzyć pozycję, kondycję oraz stan otoczenia bez podwajania ładunku.

Działa [samodzielne zachowanie krowy](Docs/CreatureMind.md). Do testów włączone są szybkie lekcje.

- Zmierzyć zasięg spacerów, tempo biegu i czas śledzenia jednej osoby w tej samej wersji gry. Rozwinąć zachowania zależne od wieku. [Dane i zakres porównania](Docs/CreatureMindData.md).

Działa [nauka jedzenia i leczenia](Docs/CreatureLearning.md). Kolejne kroki w tym obszarze są związane z samouczkiem.

- Porównać liczbę pokazów leczenia, widoczność za przeszkodą i tempo powrotu mocy z nagraniem tej samej wersji gry. [Źródła i rozbieżności](Docs/CreatureLearningData.md).
- Włączyć lekcję przy spichlerzu po odblokowaniu etapu 8. Dodać jednorazowe bańki do nauki.

Działają [totem, zmiana wiernych, modlitwa, dwa cuda i posiłki na placu](Docs/Miracles.md). [Indeks zachowań i modeli](Docs/Worship.md) opisuje zakres sprawdzony w źródłach. [Dane i źródła](Docs/MiracleData.md) rozdzielają wartości z tabel od hipotez. Dalsze prace koncentrują się na tej wyspie.

- Zweryfikować animację i wielkość poświaty jedzenia oraz wysokość czerwonego blasku przy różnych poziomach mocy. [Ustalenia i braki](Docs/Worship.md#symbole-i-światło).
- Porównać ustawienie muru względem wejścia z zapisem przebiegu misji. Zbadać zmianę wariantu wieży i tekstur wraz z rozwojem gracza. Brama obsługuje przydział wiernych. Widok wnętrza i etap budowy pozostają do zaimplementowania.
- Zmierzyć na materiale porównawczym czas kurczenia okręgu przy kilku poziomach mocy, moment zapowiedzi i czas ładowania z zapasu. Zmierzyć w tej samej wersji gry zmianę stanu spichlerza po pełnym rogu i krótkim kliknięciu. Zweryfikować dźwięk i animację odwołania cudu w oryginale oraz sposób rozliczenia częściowo opróżnionego rogu.
- Zmierzyć wpływ ładowania na tempo narastania głodu i długość odpoczynku. Zweryfikować zmianę wiernych przy braku dorosłych. Porównać tolerancję rozpoznawania spiral i drugiego gestu podczas swobodnego rysowania w obu grach.
- Przygotować postęp samouczka z budową świątyni, nauką opieki nad chowańcem, smyczą i pierwszym użyciem mocy. Zachować możliwość osobnego sprawdzania każdej lekcji.
- Sprawdzić wpływ cudów na świadków przed włączeniem przyrostu wiary.

## 0.9.0 · Wiara i agora

Gotowe są [odczyt danych startowych, wskazanie agory i licznik osób w zasięgu](Docs/BeliefWitnesses.md). Następnym etapem jest ustalenie, kiedy mieszkaniec staje się świadkiem i jak jego reakcja przekłada się na wiarę osady.

- Zacząć od [indeksu źródeł i audytu](Docs/Belief.md), [porównania wersji](Docs/Belief141.md) i [punktów integracji](Docs/BeliefIntegration.md). Dla pozostałych mechanik korzystać z [mapy systemów](Docs/BWSystems.md).
- Każdą liczbę powiązać z wydaniem, źródłem, jednostką, momentem użycia i testem zgodności. Nie uzupełniać luk wartościami umownymi. Zachować pełną precyzję danych wejściowych.
- Najpierw porównać stan osady dla każdej strony po odczycie mapy i po starcie kampanii. Potem zweryfikować reakcje świadków, zmiany od potrzeb i znudzenia oraz warunki zmiany właściciela. Osobno sprawdzić, kiedy skrypt lekcji może zerować wiarę Azteków.

## Kierunek wizualny

Zachować stylizowane proporcje, kolorystykę i czytelność obiektów w widoku z góry. Dopracować przede wszystkim sylwetki oglądane z bliska. Przy pierwszym mieszkańcu sprawdzić zaokrąglony zarys dłoni, wyodrębniony kciuk, zgięcie palców i przejście w nadgarstek. Porównać ujęcie robocze i zbliżenie przed zwiększaniem szczegółowości reszty modelu. Ruch dłoni gracza ma być krótki i bezwładność powinna pojawiać się przy świadomym zamachu.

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

## 0.3.0 · Drzewa, płoty i kamienie

- Chwyt, upuszczanie i rzucanie drzewami, segmentami ogrodzeń i mniejszymi formacjami wapiennymi. Test EdenPickup.

## 0.3.1 · Wyrywanie drzew

- Animacja obciążenia i zerwania, bryła korzeni, ślad na gruncie, opadające liście i grudki, kołysanie podczas przenoszenia. Widok 7 i test kolejnych faz.

## 0.3.2 · Szybki chwyt drzewa

- Krótki chwyt i pionowe wyrwanie. Zatrzymanie kursora zatrzymuje drzewo bez dodatkowego kołysania.

## 0.3.3 · Wybór drzewa

- Wybór widocznego fragmentu korony z uwzględnieniem przezroczystości. Sygnalizacja celu u podstawy pnia i test Depth.

## 0.4.0 · Menu i pauza

- Ekran startowy z widokiem zatoki, pauza, lokalne ustawienia, sterowanie i potwierdzanie wyjścia.

## 0.5.0 · Żywa wioska

- Dwie osady, mieszkańcy, potrzeby, rodziny, zapasy, autonomiczna praca i przydzielanie preferencji dłonią. [Opis symulacji](Docs/Village.md).

## 0.6.0 · Dźwięk pierwszej wyspy

- Lokalny odczyt efektów, tło zależne od kamery, odgłosy mieszkańców, dłoni i fizyki. [Wyniki i zakres](Docs/Audio.md) oraz [założenia etapu](Docs/Prompt-0.6.0-Audio.md).
- Do porównania z referencyjnym nagraniem z rozgrywki pozostają proporcje głośności, perspektywa i momenty ciszy.

## 0.6.1 · Przydzielanie profesji

- Podgląd docelowego zawodu, czytelne potwierdzenie i polskie kwestie lokalne.
- Priorytet pracy i rodziny ustawiany przez gracza.

## Kolejne prace nad interakcją

- Sprawdzić zachowanie korzeni przy ostrożnym odkładaniu. Zmierzyć trafienia w pnie w gęstym lesie.

- Porównać nagrania gestów z oryginału i Eden. Zmierzyć ustawienie dłoni nad grzbietami, na prawo od środka widoku i powyżej horyzontu.

- Dokładniejsze bryły zabawek i skał, reakcje na zderzenia, wypór oraz porównanie animacji dłoni klatka po klatce.
- Oddzielić dane symulacji, polecenia gracza i odtwarzalny zapis Eden. Zweryfikować cykl zapis–odczyt.

## Następne etapy

1. Jeden mieszkaniec od L3D przez szkielet i ANM po spojrzenie, mruganie i IK. Porównać głowę i dłonie z osiągnięciami Light.
2. [Chowaniec · stan 0.8.6 i źródła](Docs/Creatures.md). Działają kontakt, ocena posiłku, ruchy dłoni bez klikania, prowadzenie i regulowana uwięź. Dalej samodzielny wybór, obserwacja mieszkańców, emocje, więź, osobowość, zmiany sylwetki i walka.
3. Gesty i cuda, wiara, wpływy, moralność oraz efekty Niagara. Dzień, pogoda, rzeki i kampania.

Zakres kolejnych etapów zależy od wyników testów, jakości i budżetu 16,67 ms na klatkę.

## 0.7.0 · Zbiory i zapasy

Działa zbiór i przekazywanie zapasów przez dłoń. Do porównania pozostaje tempo podnoszenia i wysypywania oraz dobór dźwięków w nagraniu referencyjnym.
