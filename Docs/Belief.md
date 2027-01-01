# Wiara mieszkańców · od czego zacząć

**Aktualizacja 0.15.0, 1 stycznia 2027.** [Wiara i świadkowie](BeliefWitnesses.md) opisuje odczyt początkowego wyniku i limitu, pomiary zasięgu także dla cudów i chowańca i kolejne ustalenia z oryginalnego folderu gry. Poniżej zachowano ustalenia z audytu przed wdrożeniem.

Stan z 31 grudnia 2026. **Wiarę trzeba śledzić dla każdej pary osada–gracz.** Pierwsza osada ma w skrypcie `9.238012` dla gracza. U Azteków `0.300000` dotyczy strony neutralnej. Na pierwszej wyspie dochodzi skrypt mogący zerować wynik gracza. Samo odtworzenie warunków startowych nie pozwala obliczyć, ile dostaw wystarczy do przejęcia miasta.

## Mapa materiałów

| Gdy potrzebujesz… | Zacznij tutaj |
|---|---|
| Odczytać pierwszą wyspę, właścicieli, limity i przypadki szczególne z pozostałych map | [BeliefLand.md](BeliefLand.md) |
| Sprawdzić offset, typ, dokładność i wydanie danych | [BeliefInfo.md](BeliefInfo.md) i [czytnik](../Tools/belief_audit.py) |
| Ustalić, co dzieje się w turze i dlaczego kod C++ daje inny wynik | [Belief141.md](Belief141.md) – limity, neutralność, znudzenie, spadek wiary i wybór strony |
| Ustalić wpływ samouczka i numery skryptów | [Kampania](#kampania) poniżej |
| Powiązać zdarzenia z istniejącą symulacją UE | [BeliefIntegration.md](BeliefIntegration.md) – identyfikatory, dostawy, drewno, jednostki, czas i testy |
| Wrócić do innych systemów | [BWSystems.md](BWSystems.md) – mapa kodu, danych i prób dla pozostałych modułów, w tym gestów, chowańca, fizyki i audio |

## Wiarygodność liczb

Punktem odniesienia jest [sp00nznet/bw, pełna rewizja eb48ae2773c016723778957ff19665a9beb72e52](https://github.com/sp00nznet/bw/tree/eb48ae2773c016723778957ff19665a9beb72e52). [Opis projektu](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/README.md) dotyczy rekonstrukcji. W archiwum są m.in. kod C++ dla v1.0, materiały z odwołaniami do win1.41 i testy demonstratora. [Licencja](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/LICENSE) oraz [wykaz komponentów](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/THIRD-PARTY-NOTICES.md) mają osobne zakresy. Archiwum pozostaje poza Git i pakietem gry. Do dokumentacji trafiły odnośniki i wyniki analizy. Nie włączamy implementacji zależności do Eden.

| Status | Co można przyjąć | Czego nadal trzeba dowieść |
|---|---|---|
| Odczyt lokalny | Dosłowny argument mapy, położenie w pliku, bity pola, identyfikator wywołania w skrypcie | Jak wywołanie zmienia świat i w jakiej jednostce działa parametr |
| Ślad win1.41 | Operacje na określonych polach i kolejność w danym wydaniu | Zgodność z wydaniem uruchamianym przez użytkownika |
| Rekonstrukcja | Kandydaci na nazwy pól i reguły, miejsca do porównania, przykłady testów | Czy dana ścieżka jest wywoływana i czy daje wynik gry źródłowej |
| Nieustalone | Zapisać brak i pomiar potrzebny do rozstrzygnięcia | Nie wstawiać arbitralnej stałej, wartości z demonstratora ani wygodnego procentu |

Dla każdej wartości docelowej zapisać wydanie, plik i położenie, typ, jednostkę, moment użycia i test. Zachować tekst liczb z map do etapu interpretacji. Dla danych binarnych zachować precyzję f32 i rozróżnić zapis do pamięci od obliczeń pośrednich. Dokładność danych wejściowych i zgodność wyników całej symulacji sprawdzać oddzielnie. Porównanie wyniku ma uwzględniać tę samą fazę scenariusza, kolejność zdarzeń i liczbę tur. Poniższe ułamki to skrócony zapis dziesiętny odpowiadających im liczb f32.

## Gdzie kończy się C++

| Miejsce w rewizji | Wniosek do weryfikacji |
|---|---|
| [GBelief.h](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/include/black/GBelief.h#L13-L38), [Town.h](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/include/black/Town.h#L234-L264), [inicjalizacja](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/core/Town.cpp#L695-L719) | Struktura o rozmiarze 0x1D0 obejmuje 8 wyników od +0x08, 8 limitów od +0x68, 41 mnożników znudzenia od +0xE8 i 17 progów od +0x18C. Limity startują od 10, mnożniki od 1. Próg początkowy pochodzi z +0x3C rekordu potrzeby w pamięci, czyli +44 na dysku. Neutralność ma też osobne pole w mieście. |
| [Gracze i plemiona](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/core/LevelLoader.cpp#L101-L113), [players.md](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/docs/players.md#L27-L44) | W czytniku PLAYER_ONE…SEVEN mają indeksy 0…6, NEUTRAL 7. Numer strony w skrypcie, jej typ, indeks i właściciel to różne dane. Rekonstrukcja traktuje nieznaną nazwę jak stronę neutralną. W imporcie zachować oryginalną nazwę i zgłosić niezgodność. |
| [Odczyt mapy](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/core/LevelLoader.cpp#L145-L166), [limit](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/core/LevelLoader.cpp#L483-L490), [test wyspy 3](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/viewer/test_level.cpp#L1345-L1370) | Test uwzględnia limit 2. Osobna metoda klasy zawęża go do jedności. Sprawdzić rzeczywiste wywołanie przed przyjęciem funkcji za wzorzec. |
| [Town::Process](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/core/Town.cpp#L589-L605), [opis ekonomii](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/docs/town-economy.md#L26) | Kod przelicza wpływ i potrzeby. Aktualizacja wiary oznaczona jako `sub_4310A0` oraz część mnożników interakcji są na liście braków. [Odpowiednik dla 1.41](Belief141.md) zawiera więcej informacji. |
| [Living](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/core/Living.cpp#L286-L294), [Villager.h](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/vendor/bw1-decomp/black/Villager.h#L1736-L1739), [Town](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/core/Town.cpp#L649-L652) | Metody dotyczące kwalifikacji obserwatora i wrażenia są puste lub zwracają stałe. Sygnatura funkcji mieszkańca nie mówi, jak wielka jest zmiana. |
| [GameThingWithPos](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/core/GameThingWithPos.cpp#L185-L199), [Spell](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/core/Spell.cpp#L74-L92), [TownDesire](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/core/TownDesire.cpp#L149-L151) | Wrażenie, znudzenie i potrzeba budowy cudu zawierają zastępcze wyniki. Nie używać ich jako wartości balansu. |
| [Procent kultu](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/core/Town.cpp#L400-L431), [CreatureBeliefs](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/core/CreatureBeliefs.cpp) | Przydział ludności do kultu, wpływ terytorialny, przekonania chowańca i wiara osady w gracza są odrębnymi wielkościami. |

## Pierwszy eksperyment z dostawą

[Lista reakcji](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/vendor/bw1-decomp/libs/chlasm/Enum.h#L861-L904) i [lista rodzajów imponowania](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/vendor/bw1-decomp/libs/chlasm/Enum.h#L912-L941) mają osobne numeracje. Przykładowo 22 w drugiej liście oznacza dostarczanie jedzenia mieszkańcom. W pierwszej to umieszczenie zapasów ręką w magazynie. Nie wolno łączyć obu tabel po samym numerze.

W lokalnym `REACTION` flaga `whetherItImpresses` jest ustawiona w 23 z 41 wierszy. „Tury” to pole dla zwykłej reakcji, bez przeliczenia na sekundy. Jednostka zasięgu wymaga porównania ze światem UE.

| ID i reakcja | Flaga | Priorytet | Tury | Maks. odległość | Mnożnik wrażenia | Potrzeba |
|---|---:|---:|---:|---:|---:|---|
| 6 · chowaniec | 1 | 60 | 300 | 55 | 1 | brak |
| 7 · żywność | 1 | 60 | 2000 | 35 | 1 | 0 |
| 12 · drewno | 1 | 55 | 2000 | 35 | 1 | 1 |
| 16 · podniesienie ręką | 0 | 20 | 100 | 35 | 0,25 | brak |
| 22 · włożenie zapasów ręką | 0 | 20 | 100 | 35 | 1 | brak |
| 24 · upuszczenie z dłoni | 1 | 65 | 50 | 10 | 0,25 | brak |

Każdy z tych sześciu rekordów ma `additionToTownBoredomMultipliers` równe f32(0,00056). Flaga 0 w wierszu 22 pozostawia otwartą możliwość oddzielnej reakcji na żywność, zmiany zapotrzebowania lub działania scenariusza. Dlatego nie należy przyznawać stałego bonusu za samo wywołanie `PutStock`.

[Potrzeby](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/vendor/bw1-decomp/libs/chlasm/Enum.h#L1479-L1498) 0 i 1 mają lokalnie `desireToBeliefScale` równe odpowiednio 0,000060 i 0,000050. Dla żywności mnożnik Azteków wynosi 0,9, a Nordów 1,1. Te wartości dotyczą potrzeb. W [analizie 1.41](Belief141.md) znajduje się ślad ich powiązania ze spadkiem wiary.

W [TownDesire.cpp](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/core/TownDesire.cpp#L45-L86) stan zasobów obejmuje magazyn i niesione zapasy. Dla jedzenia zapotrzebowanie korzysta z sumy potrzeb mieszkańców i skali miasta. W obu częściach ilorazu występuje 0,0001, a wynik potrzeby ogranicza się do 0–1. Dla drewna ważna jest liczba domów. Lokalny `TOWN_INFO` na dysku pod +204, +208, +212 i +216 daje kolejno 5, 500, 5000 i 10. [Osobna ocena zapasów w drodze](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/core/TownDesire.cpp#L172-L184) uwzględnia stan pracowników. Sprawdzić jednostki, ponieważ obecny importer Eden upraszcza ilości i zaokrągla dostawy.

## Kampania

Zbadano podstawowe `Scripts/Quests/Challenge.chl` o długości 3 234 236 bajtów. Wersja LHVM 7, 398 zmiennych globalnych, 157 160 instrukcji, 514 skryptów, start od ID 53. [Opis formatu](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/docs/chl-format.md#L7-L45) dotyczy innego pliku o tym samym numerze wersji. Nie przenosić pozycji między wydaniami. PC oznacza numer instrukcji od zera. Numery wierszy w JSON pochodzą z metadanych skryptu. Identyfikację oparto na [numerach funkcji](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/include/black/LHVM.h#L324-L328), [zapisie](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/include/black/LHVM.h#L402) i [skali](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/include/black/LHVM.h#L505). Zliczono miejsca w kodzie, bez uruchamiania scenariusza.

| Funkcja | ID | Liczba miejsc | Zachowanie w odtworzonym C++ |
|---|---:|---:|---|
| BELIEF_FOR_PLAYER | 247 | 21 | [Zawsze zwraca 0,5](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/core/LHVMObjects.cpp#L696-L700) |
| OBJECT_RELATIVE_BELIEF | 251 | 1 | [Zawsze zwraca 0,5](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/core/LHVMObjects.cpp#L1109-L1112) |
| SET_PLAYER_BELIEF | 325 | 5 | [Pobiera argumenty bez zapisu](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/core/LHVMObjects.cpp#L1612-L1623). Podobna luka dotyczy wymuszenia potrzeby. |
| SET_OBJECT_BELIEF_SCALE | 428 | 0 | [Zapisuje parametr pomocniczy](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/core/LHVMObjects.cpp#L1477-L1480). Brak zweryfikowanego użycia w aktualizacji wiary. |

### Dlaczego test Azteków wymaga kontroli samouczka

- **SetupLand1, ID 113.** PC 22862–22873 wiąże globalną zmienną 119 `AztecTown` z wyszukaniem w pobliżu (2450, 2580) w promieniu 50. To pozycja osady 4 z wiersza 117 mapy. PC 22913 wskazuje skrypt 115.
- **SetAztecTownBeliefToZero, ID 115.** W `setupland1.txt`, wiersze 179–187, występują zmienna 118 `GuideNotImpressing`, odczyt dla strony 1 w PC 23109, porównanie z 0,1 i zapis z 0 w PC 23116. To mocna przesłanka zerowania wyniku przez samouczek. Warunek wykonania i moment zakończenia wymagają pomiaru. Liczba 0,1 nie uzasadnia ustawienia globalnego progu konwersji.
- **GuideImpressTownLesson, ID 126.** PC 27948 odczytuje wiarę. PC 27991 wskazuje zmianę zmiennej 118 na 1. Porównać dostawę przed i po lekcji przy takim samym stanie spichlerza.
- **TakeOverVillagesL1, ID 220.** PC 54580–54585 używa właściwości 21 `SP_PLAYER` osady ze zmiennej 119 i porównania z 1. Wartość 200 w PC 54484 następuje po wywołaniu dotyczącym odległości. Nie jest udokumentowanym celem wiary. [Obsługa właściwości](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/core/LHVMObjects.cpp#L334-L372) w tej rekonstrukcji nie rozstrzyga odczytu właściciela.
- **Pozostałe scenariusze.** `WolfAttack`, ID 395, PC 106265 i 106269 łączy odczyt względny z późniejszym zapisem. Inne zapisy są w `SetUndeadTownBeliefToZero` i w dwóch miejscach `LandControl5`. Wynik zmieniony przez kampanię należy rozliczać osobno.

## Odtworzenie audytu

Z katalogu projektu w PowerShell, Python 3.12, bez sieci i bez uruchamiania kodu z archiwum.

```powershell
python Tools/belief_audit.py
python -m unittest discover -s Tools
```

Domyślne wejścia to `Saved/BWReference/bw-eb48ae2.zip` i `C:/Games/Black and White Complete Collection`. Parametry `--archive` i `--game` pozwalają wskazać inne położenie tych samych materiałów. Narzędzie sprawdza SHA-256 archiwum, info.dat i Challenge.chl oraz komentarz ZIP z rewizją. Dla każdej mapy zapisuje skrót bieżącego pliku. Zmiana skryptu mapy wymaga ponownego porównania z [wykazem](BeliefLand.md). Audyt nie czyta zapisów gry ani plików wykonywalnych.

| Wynik w ignorowanym `Saved/BWReference` | Zawartość |
|---|---|
| `Index.tsv` | Wszystkie 2375 ścieżek, rozmiary, liczby wierszy wybranych typów tekstowych i trafienia w postaci `temat@wiersz`. Wyszukiwanie tekstowe obejmuje również komentarze. |
| `BeliefAudit.json` | Wersje i skróty, 82 deklaracje miast, 68 wpisów wiary i 99 limitów w 9 mapach, wybrane pola typów obiektów, pełne rekordy potrzeb i reakcji, 27 miejsc wywołań LHVM. |
| `TOWN_DESIRE_INFO.csv` i `REACTION.csv` | Tabele do filtrowania po ID, nazwie, adresie rekordu, fladze, dystansie i parametrach. Przecinek rozdziela kolumny, kropka jest separatorem dziesiętnym. |

[Test zgodności](../Tools/test_belief_audit.py) przelicza pola odczytane z JSON z powrotem do formatu dyskowego. Dla wszystkich 58 rekordów porównuje każdy bajt z lokalnym plikiem. Dla pozostałych tabel porównuje wszystkie wybrane pola f32. Na komputerze bez danych lokalnych ta część testów jest pomijana. Syntetyczne próby obejmują zapis ujemny, powtarzające się strony, limity, błędne wersje, rozmiar rekordu i przypisanie wywołań do skryptów.

## Kolejność dalszych prac

1. W 0.9.0 zachowano pełne wpisy i ich kolejność, z rozróżnieniem wartości brakującej od jawnego zera. Osady są wiązane po `MapId`, również przy nieciągłej numeracji.
2. Zweryfikować inicjalizację, stan po pierwszej turze i po uruchomieniu samouczka. Zmierzyć różnicę między wskazaniem interfejsu a stanem przypisanym konkretnej stronie, jeśli oba są dostępne.
3. Porównać dostawę własną, dostawę pracownika oraz brak dostawy. Ustalić, jakie reakcje faktycznie występują, kogo gra uznaje za świadka, jak liczy zasięg, kiedy aktualizuje znudzenie i jak sumuje wkład mieszkańców.
4. Sprawdzić spadek wiary bez działania, remisy, zmianę właściciela i skutki w innych osadach. Do czasu potwierdzenia nie przypisywać stałych nagród ani progu przejęcia.
