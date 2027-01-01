# Wiara i świadkowie · 0.15.0

Stan z 1 stycznia 2027. Analiza dotyczy lokalnej kampanii podstawowej Complete Collection. [Źródła i ograniczenia](Belief.md) oraz [układ tabel](BeliefInfo.md) opisują wersje danych. Nie uruchamiano oryginalnej gry i nie zmieniano jej plików, profili ani zapisów.

## Co można sprawdzić w grze

Naciśnij **2**, zbliż się do agory Nordów i pozostaw dłoń nad budynkiem przez **2 sekundy**. Działa też agora Azteków. Nie trzeba naciskać przycisku myszy. Po zejściu z budynku odliczanie zaczyna się od nowa. Karta pokazuje początkowy wynik gracza oraz jego limit. U Nordów widać **9,238 / 10**, u Azteków **0,000 / 10** i odrębne **0,300000** dla strony neutralnej. Wynik gracza podajemy z dokładnością do trzech miejsc. [Pełny zapis mapy](BeliefLand.md) zachowuje 9,238012 u Nordów i brak jawnego wpisu dla gracza u Azteków.

[Inicjalizacja w win1.41](Belief141.md#jak-sprawdzać-pojedynczą-turę) nadaje graczom zero i limit 10 przed zastosowaniem deklaracji mapy. W `Challenge.chl` w funkcji `SetAztecTownBeliefToZero` przed instrukcją 23116 występują argumenty 1 oraz 0. Potwierdza to oddzielne potraktowanie gracza i strony neutralnej. Nie wnioskujemy stąd, że skrypt wymusza zero przez całą misję. Wartość 10 określa limit wyniku. Próg przejęcia miasta zależy od innych czynników.

**F3** pokazuje także ostatnią zmierzoną czynność. Przy dostawie widoczna ilość to liczba jednostek przyjętych w Eden. Licznik w zasięgu obejmuje żywych mieszkańców z danej osady, poza trzymanymi w ręce i osobą bezpośrednio podnoszoną lub odkładaną. Dla każdej osady pomiar odbywa się wokół rzeczywistego miejsca zdarzenia. Wykorzystujemy odległość poziomą i uwzględniamy granicę promienia. Są to założenia pomiaru w Eden. Zasięg nie rozstrzyga o widoczności, uwadze, stanie mieszkańca, trwającej reakcji ani wpływie zdarzenia na jego wiarę.

## Co potwierdzają oryginalne pliki

| Miejsce | Ustalenie | Zastosowanie lub brak |
|---|---|---|
| Scripts/InfoScript2.txt, wiersze 2858–2860, 6938 | Odczyt po dwóch sekundach i osobne informacje o stronach | Czas sprawdzamy względem zegara symulacji, bez czasu menu. |
| Ten sam plik, 4216, 3822, 3842–3843 | Pomoc rozróżnia przyrost nad mieszkańcem i brakującą wiarę przy agorze. Teksty przewidują liczby bez miejsc po przecinku. | Brakuje przelicznika między wielkością wewnętrzną a wyświetlaną. W Eden pokazujemy wynik w jednostkach wewnętrznych z polskim przecinkiem. |
| Ten sam plik, 1514–1518, 4229–4234, 4239, 5215 | Znaczenie mają różnorodność, potrzeby osady, chowaniec, pomoc w niebezpieczeństwie oraz strach. Wspomniane są także dostawy i misjonarze. | Samo trafienie w magazyn nie wyznacza wielkości zmiany. Porównać dostawy przy niedoborze i przy nadwyżce z kontrolą bez gracza. |
| Ten sam plik, 6292–6293 | Dwa opisy wrażenia mieszkańca | Nie da się z tych napisów ustalić czasu trwania ani liczby punktów. |
| Scripts/Land1.txt, 9–10, 57, 117–118, 124 | Pozycje agor są inne niż pozycje utworzenia osad i spichlerzy. | Model dobieramy po pozycji centrum i nazwie. Test kursora używa powierzchni widocznego modelu. |

### Ślady reakcji w info.dat

W pliku o SHA-256 podanym w [BeliefInfo.md](BeliefInfo.md) tabela VILLAGER_STATE_TABLE_INFO zaczyna się od bajtu 471232. Zawiera 255 rekordów po 260 bajtów. W każdym jest nazwa w polu od +40 do +167. [Czytnik](../Tools/belief_audit.py) zapisuje nazwy z numerami oraz pozycjami w lokalnym raporcie. Kluczem jest numer. Nazwa nie jest unikatowa.

| ID stanów | Obserwacja |
|---|---|
| 19 i 20, 21 i 22 | Oddzielne stany dla podejścia do żywności lub drewna i dotarcia do celu. |
| 138 i 139 | Nazwy wskazują przygotowanie i szukanie mieszkańca, któremu można coś przekazać. Nie rozstrzygają, czy przenosi się w ten sposób wiara. |
| 140 | Podejście do obiektu, żeby mu się przyjrzeć. |
| 141 i 142 | Oba rekordy mają nazwę Impressed(Reaction). Ich pozycje to 507892 oraz 508152. Pierwsze słowa mają różne wartości, 385 oraz 343. Brakuje potwierdzenia ich znaczenia i powiązania z tekstami 6292–6293. |
| 155–157, 158, 159–160 | Odrębne stany reakcji na chowańca i dłoń. |

Raport uwzględnia też pola +216 i +224 w tabelach POT_INFO, MOBILE_OBJECT_INFO, MOBILE_STATIC_INFO i CREATURE_INFO. Przykładowo POT_INFO zaczyna się od 285116, szerokość rekordu wynosi 308. Dla pojemników na żywność i drewno, ID 0 i 1, pierwsze pole zawiera f32(0,0015) i f32(0,0011), drugie w obu wynosi 0. Dla mobilnego pojemnika na drewno z innej tabeli wartość pierwszego pola wynosi f32(0,0015). To powód, by ustalić rzeczywisty typ obiektu przed próbą obliczania efektu. Wartości nie określają nagrody za jedną porcję.

## Pomiar w Eden

| Zakończona czynność | ID porównywanej reakcji | Promień z info.dat w jednostkach mapy |
|---|---:|---:|
| Żywność na ziemi | 7 | 35 |
| Drewno na ziemi lub po ułożeniu pnia | 12 | 35 |
| Podniesienie osoby | 16 | 35 |
| Faktycznie przyjęta dostawa ręką | 22 | 35 |
| Udane odłożenie osoby | 24 | 10 |
| Rzut korzystnego cudu | 21 | 60 |
| Posiłek chowańca | 6 | 55 |

To przypisania do porównań. Wpisy 21 (`LOOK_AT_NICE_SPELL`) i 6 (`REACT_TO_CREATURE`) mają w danych włączoną możliwość wzbudzania podziwu. Przypisanie ich akurat do rzutu i posiłku jest interpretacją. Obszar obserwacji cudu jest niezależny od promienia leczenia. Test sprawdza punkt leżący na granicy każdego obszaru i punkt wysunięty o 1 cm. W Eden jedna jednostka planu mapy odpowiada metrowi. Rzut pniem rejestrujemy dopiero po przyjęciu drewna przez osadę. Dostawa pracownika, odrzucony ładunek i karmienie chowańca nie są dostawą ręką. Nie naliczamy wiary ani nie zmieniamy właściciela na podstawie liczby osób w promieniu. Niepotwierdzone pozostają wybór świadków, moment reakcji, wkład jednostkowy, sumowanie, przeliczenie na wynik interfejsu i wpływ samouczka.

## Weryfikacja

Po zmianie źródeł lokalnych uruchom najpierw testy Python, potem `python Tools/village.py`. Do odczytu mapy i zasięgów nie potrzeba archiwum kodu. [Audyt](Belief.md#odtworzenie-audytu) jest osobnym narzędziem badawczym. W pakiecie trzeba odświeżyć również Village.json.

Próba `-EdenBeliefTest -UseFixedTimeStep -FPS=60` sprawdza widoczną powierzchnię, stan przed i w chwili upływu dwóch sekund, przerwanie wskazywania i test granicy zasięgu. Przeprowadź ją także przy 30 oraz 120 FPS. Flagi `-EdenVillagerHandTest` i `-EdenSupplyTest` sprawdzają zdarzenia przy rzeczywistych interakcjach. W logach szukaj EDEN_AGORA, EDEN_BELIEF, EDEN_OBSERVATION, EDEN_SUPPLY i EDEN_VILLAGER_HAND.
