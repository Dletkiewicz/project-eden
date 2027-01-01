# Pierwsza wyspa · dane świątyni, modlitwy i cudów

Stan z 1 stycznia 2027. [Importer](../Tools/miracle_data.py) odczytuje parametry z kampanii podstawowej Complete Collection, ze ścieżek `Scripts/Land1.txt` i `Scripts/info.dat`. Dla balansu wymaga [sprawdzonego skrótu SHA-256 i układu danych](BeliefInfo.md). Dane dodatku Creature Isle mają inny układ.

Numeracja wierszy tekstu zaczyna się od 1. Pozycje w pliku binarnym, indeksy i przesunięcia w rekordach zaczynają się od 0. Zapis +N wskazuje bajt w rekordzie na dysku. [Układ tabel](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/include/black/InfoDatLayout.gen.h#L119-L222) rozróżnia ich szerokość w pliku i pamięci. Rekonstrukcja opisuje przeważnie pola w pamięci, z 16-bajtowym nagłówkiem. Szczególnym przypadkiem jest pole wielkości zrzutu, opisane poniżej.

## Gdzie stoi świątynia

- Wiersz 9 skryptu pierwszej wyspy wyznacza osadę 0 dla gracza PLAYER_ONE i plemię NORSE o numerze 7. Wiersz 95 wskazuje plan cytadeli tego gracza w punkcie **(1915,05 m, 2508,89 m)**. Parametr `yaw` zachowuje surową liczbę 36000. Nie należy traktować jej wprost jako stopni. Przeliczenie współrzędnych na świat UE powinno przejść przez FIslandGrid.
- [Opis budowy](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/docs/players.md#L51-L82) wiąże plan z zadaniem otwierającym samouczek. [Miejsce kultu plemienia](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/docs/players.md#L98-L141) pozostaje powiązane z ukończoną cytadelą. Punkt planu wskazuje serce budowli. Dokładne położenie miejsca kultu zależy też od jej geometrii.
- [Lista dostępnych cudów](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/docs/players.md#L193-L208) dla tej mapy przy wczytaniu jest pusta. Wiersze 4531–4542 lokalnego `Scripts/InfoScript2.txt` opisują lekcję jedzenia, drewna i wody. Osobno wiersze 4036–4038 mówią o jednorazowym cudzie jedzenia. Gotowa świątynia oraz wybór jedzenia i leczenia od początku są założeniami tego etapu Eden. Wagi losowania nagrody w wierszach 504 i 508 mapy nie są kosztem cudów.

## Parametry miejsca kultu

[Przebieg modlitwy](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/docs/players.md#L143-L190) łączy produkcję z osobami faktycznie tańczącymi na miejscu. [Opis stanów](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/docs/villager-states.md#L61-L71) rozdziela drogę, przybycie, taniec i powrót. Osoby dopiero idące zajmują miejsce w przydziale. Kryterium przybycia w rekonstrukcji to 10 m. Samo naliczanie mocy zaczyna się po dotarciu. Chram dla Nordów to rekord 7 w WORSHIP_SITE_INFO, od 72972 po 336 bajtów. Jego początek wypada w pozycji 75324.

| Pole w Eden | Pozycja na dysku | Wartość | Interpretacja |
|---|---|---:|---|
| prayerRate | +308 f32 | 3 | Moc na tancerza i turę przed korektami |
| maxDancers | +316 u32 | 20 | Liczba miejsc tańca |
| manaBase | +320 f32 | 9000 | Podstawa pojemności |
| manaPerDancer | +324 f32 | 300 | Dodatkowa pojemność na tancerza |
| chantLifeRate | VILLAGER_INFO +636 f32 | 0,000005 | [Współczynnik zużywania życia](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/include/black/GVillagerInfo.h#L74) wspólny dla wszystkich 84 rekordów |

Dla przykładu siedem tańczących osób wyznacza pojemność 11 100 i produkcję brutto 21 jednostek na turę przy mnożniku gracza 1. W opisie rekonstrukcji sprawność bez poboru przez ikony startuje od 0,5 przy pustej puli. Spada o połowę zapełnionej części, z dolnym progiem 0,2 dla dodatnich wyników. Pobór ikon wpływa też na sprawność, a maksymalna sprawność to 1. Nie należy obniżać zgromadzonej puli wyłącznie dlatego, że ludzie wrócili do domów. Trwające ładowanie ikony to osobny stan. Zależność opisują [pola miejsca kultu](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/include/black/WorshipSite.h#L121-L131) i [ładowanie ikon](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/docs/players.md#L214-L241).

Krok 0,1 s pasuje do zegara symulacji Eden. [Opis czasu](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/docs/gestures.md#L193-L212) kwalifikuje go jako przyjęte założenie. Dla modlitwy jest to szczególnie istotne przy porównywaniu kosztów na turę i na sekundę.

## Koszty i działanie

W MAGIC_EFFECT_INFO od 4400 po 268 bajtów bazowe HEAL ma ID 10 i zaczyna się od 7080. FOOD ma ID 14 i zaczyna się od 8152. Nazwy pod +36 oraz powiązania z rekordami SPELL_SEEDS są kontrolowane w importerze. [Opis nazw i kosztów](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/docs/players.md#L205-L213) wskazuje pola w pamięci. Po przeliczeniu koszt jest pod +104 f32.

| Pole w Eden | Miejsce | Wartość | Znaczenie |
|---|---|---:|---|
| healCost | HEAL +104 | 6000 | Pełne ładowanie podstawowego leczenia |
| foodCost | FOOD +104 | 7000 | Pełne ładowanie podstawowego jedzenia |
| healAmount | HEAL +12 | 1 | Czwarta składowa efektu przy sile 1 |
| healRadius | HEAL +28 | 2 m | Promień efektu przy sile 1, do którego dochodzi promień celu |
| healDuration | HEAL +88 | 20 s | Czas życia zaklęcia przy sile 1. Nie określa liczby trafień. |
| healVillagerMultiplier | VILLAGER_INFO +136 i +140 | 1 | Oba pola mają tę wartość u wszystkich 84 typów mieszkańca. |
| foodAmount | MAGIC_FOOD_INFO, rekord 0 +76 u32 | 200 | Pierwszy zrzut przy sile 1 |
| foodLater | Ten sam rekord +80 u32 | 18 | Dalszy zrzut dla wersji podstawowej |
| foodManaPerUnit | Ten sam rekord +84 u32 | 7 | Przypuszczalny koszt jednostki zrzutu w obrębie ładunku |

[Zasięg leczenia](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/docs/gestures.md#L157-L176) dotyczy żywych celów. Dla chowańca jest rozbieżność źródeł. Dokumentacja wskazuje trzeci mnożnik, a [nazwy pól](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/include/black/ObjectInfo.h#L65-L72) wskazują czwarty. W CREATURE_INFO zawierają odpowiednio 0,1 i 1. Nie przenosimy mnożnika mieszkańca na chowańca jako potwierdzonej wartości.

**Wielkość zrzutu wymaga osobnego sprawdzenia.** W [opisie zrzutów](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/docs/gestures.md#L126-L155) przykład jedzenia dotyczy ID 15, czyli ulepszenia. Różnica w danych jest istotna. Sekcja MAGIC_FOOD_INFO zaczyna się od 1092, szerokość to 92 bajty. Pod +80 w rekordzie bazowym ID 14 jest 18, a w rekordzie ID 15 jest 20. [Komentarz do przesunięć](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/include/black/SpellCast.h#L24-L37) wyjaśnia hipotezę o dodatkowych czterech bajtach różnicy względem odczytu v1.0, oprócz zwykłego nagłówka. Odczyt liczb jest sprawdzony bajtowo, ich rola pozostaje hipotezą. Nie znamy tempa trafiania cząsteczek. Koszt ikony i koszt zrzutu nie powinny pobierać z tej samej puli dwa razy.

## Ile zboża daje róg

Wiersz 50 Land1 ustawia w osadzie 0 zapas 20 000 jednostek żywności i 30 000 drewna. Od 0.15.0 jedna jednostka zrzutu powiększa stan magazynu o jeden. Bilans nie traci reszty przy podziale czaru między kilka miejsc.

| Źródło | Wniosek |
|---|---|
| [Computer Gaming World 203, s. 117](https://www.cgwmuseum.org/galleries/issues/cgw_203.pdf#page=117) | Opis zwykłego rogu podaje około 710 jednostek. |
| [Poradnik do pierwszej części](https://cheatgamelib.wordpress.com/2008/10/19/black-white-game-cheats-for-platform-pc/) | Około 700. |
| [GameStar 7/2001, wskazówka 9](https://download.gamestar.de/public/31800/31870/07_2001_tipps_blackandwhite.pdf#page=2) | Autor podaje 1500 przed wykorzystaniem błędu wielokrotnych kliknięć nad przegrodą. Pokazuje to też, że zrzut można wstrzymywać. |
| Data.zip, `Data/HandDemo/castfood.hnd` | 358 próbek po 124 bajty. Krótkie wybranie, następnie ok. 4,45 s wciśniętego przycisku działania w demonstracji. Brak licznika wydanego zboża. |
| Data.zip, `SF_Food` | Parametr `TotalTime` w `UR_HandSprinkle` to 4 s, wysokość 10 m, kąt ok. 1,07257 rad, grawitacja 15. Do 36 cząstek, klatki 0–31 arkusza S_SpriteSheet1, 20 kl./s. Liczba wyświetlanych cząstek nie wyznacza masy zboża. |

W Eden bazowy róg ma **704 jednostki**. To najbliższa 710 suma pierwszego zrzutu 200 i 28 pełnych dawek po 18. Dawne 1000 było wynikiem podzielenia kosztu ikony przez pole +84 o niepotwierdzonej funkcji. Żaden z tych rachunków nie jest pomiarem w Complete Collection. Rozstrzygający będzie odczyt stanu przed i po spokojnym opróżnieniu podstawowego rogu przy wykluczeniu posiłków i dostaw mieszkańców.

Czas trzymania PPM kumuluje się w obrębie jednego czaru. Kontrola całej ścieżki wejścia rozdziela 326 jednostek na spichlerz i 378 na plac po odpowiednio 1 i 3 sekundach. Sprawdza też przerwę, chybienie, zmianę celu, pełny spichlerz, jednorazowy koszt i zwrot reszty.

## Modele i zachowanie w dłoni

W `SPELL_SEEDS` pole +304 wskazuje w rekordzie 3 model 534 (róg), w rekordzie 7 model 310 (serce). Jabłko 307 pozostaje na uchwycie. `Tools/citadel.py` weryfikuje identyfikatory w Data.zip i używa tekstur z AllMeshes.g3d. Kopiec na ziemi to model 533. Na placu pozostaje dostępny do jedzenia i przenoszenia. Dla efektu leczenia użyto 532 i parametrów `SF_HealChakra` oraz `SF_HealChakraInHand`. Dobór rozmiaru powłoki, trajektorii ziaren i chwytu jest przybliżony. Błysk trwa 3 s, ze szczytem po 1,5 s. Zmiana zdrowia zachodzi raz podczas kliknięcia.

## Wybór i obsługa

W `Scripts/InfoScript2.txt` wiersze 2831–2833 i 2851–2852 łączą położenie totemu z odsetkiem modlących się. Dolny skraj oznacza nikogo, górny obejmuje wszystkich. Wiersze 4153 i 4221 opisują możliwość wymiany wyczerpanych ludzi na wypoczętych oraz potrzebę dostaw żywności. Wiersze 2752–2753 i 2762–2763 wskazują odpowiednio przytrzymanie przycisku działania w miejscu zrzutu oraz wybranie osoby do leczenia.

W [zestawach gestów](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/docs/gestures.md#L77-L103) podstawowym początkiem jest spirala o ID 1. SPELL_SEEDS od 15656 ma rekordy po 384 bajty. Pole +276 wskazuje bazową moc. Pola +240 i +244 dają sekwencje **1, 3** dla jedzenia, rekord 3, oraz **1, 13** dla leczenia, rekord 7. Pole +12 f32 w SPELL_SYSTEM_INFO od 559200 wskazuje 30 sekund oczekiwania na postęp. Eden sprawdza identyfikatory przy wczytaniu i stosuje ten czas na drugi znak. [Instrukcja, strony 34–38](https://www.mogelpower.de/manuals/Black_and_White_Handbuch.pdf#page=34) pokazuje spiralę zgodną z ruchem wskazówek zegara, S i serce oraz wybór smyczy przez spiralę kwadratową. W Data.zip potwierdzono kształty w Data/Gestures.jty oraz kolejność spirali i S w Data/HandDemo/Gestures.hnd. Własny algorytm Eden sprawdza kierunek obrotu, zwężanie spirali i podobieństwo kształtów po przeliczeniu do 48 punktów. Od wersji 0.16.1 pierwszy postój trwający co najmniej 80 ms uruchamia próbę rozpoznania. Jeśli znak jest niepełny, można go kontynuować przez 0,55 s. Po przerwie wewnątrz śladu gra próbuje też rozpoznać samą końcówkę. Krótszy wymiar znaku musi osiągnąć 2,8% wysokości obrazu, a po spirali 2%. To ustawienia Eden.

## Odwołanie cudu

[Instrukcja, strona 38](https://www.mogelpower.de/manuals/Black_and_White_Handbuch.pdf#page=38) opisuje potrząśnięcie dłonią w celu przerwania ładowania i zachowania mocy. W Eden odwołanie częściowo opróżnionego rogu zwraca jedynie pozostałą część kosztu. Użyliśmy [dźwięku potrząśnięcia](Audio.md) i sekundowego wygaszenia według fazy CloseDown w SF_HealChakraInHand z Data.zip. Błyski korzystają z klatek 48–55 efektu SF_SpellSelection. Ruch nadgarstka, kurczenie modelu, zastosowanie tej samej animacji dla obu cudów i przypisanie nagrania do odwołania są przybliżeniami.

## Weryfikacja

Uruchom `python -m unittest discover -s Tools -p test_miracle_data.py -v`. [Próby](../Tools/test_miracle_data.py) sprawdzają przypisanie świątyni do gracza, nieprawidłowe dane, pomylenie wariantów cudów i dokładność pól po przejściu przez JSON. Próba porównania z niezależnym wyliczeniem pozycji sekcji korzysta z lokalnego archiwum rewizji eb48ae2. Sam importer działa bez niego.
