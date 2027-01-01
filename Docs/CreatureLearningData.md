# Nauka cudów przez krowę w Black & White

Poniższe wartości dotyczą ustawienia `-EdenClassicLearning`. Od 0.18.0 domyślnie działa [szybki wariant do testów](CreatureLearning.md).

## Jak sprawdzić dane

W katalogu projektu uruchom `python -m unittest discover -s Tools -p test_creature_research.py -v`. Przy lokalnej instalacji podstawki `python Tools/creature_research.py` odświeża `Saved/CreatureResearch.json`. Sekcja `cowLearning` podaje progi, identyfikatory i adresy rekordów. [Odczyt](../Tools/creature_research.py) weryfikuje sumę pliku oraz nazwy rekordów. [Test](../Tools/test_creature_research.py) sprawdza m.in. oba warianty podstawowe i dokładność obliczeń.

## Wartości odczytane w Complete Collection PL

Adresy w `Scripts/info.dat` obejmują 44 bajty nagłówka pliku. Wszystkie przesunięcia w tej sekcji dotyczą danych na dysku, po pominięciu 16 bajtów nagłówka obiektu w pamięci. [Opis układu tabel](../Tools/belief_audit.py) uwzględnia inną długość wierszy akcji w tym wydaniu.

| Cud | ID typu | Początek rekordu | Baza +68, u32 | Etap +80, u32 | Obliczony próg krowy | Pokazy na smyczy nauki |
|---|---:|---:|---:|---:|---:|---:|
| Jedzenie | 14 | 451388 | 12 | 8 | 26,4 | 9 |
| Leczenie | 10 | 451004 | 15 | 8 | 33 | 11 |

Wiersz w `CREATURE_MAGIC_ACTION_KNOWN_ABOUT_TABLE` zaczyna się pod adresem `450044 + 96 × ID`. Współczynnik uczenia w `CREATURE_BALANCE` to f32 spod `64176 + 92 × gatunek + 84`. Dla krowy, gatunku 1, jest to 2,2 pod adresem 64352. W starszym polu `CREATURE_INFO` znajduje się 1,7. Przyjęcie 2,2 uzasadnia porównanie z wynikami graczy poniżej.

W `MIMIC_PLAYER_ACTION_TABLE` naśladowanie rzutu jedzenia na plac modlitw (wiersz 1) i do spichlerza (3) oraz leczenia (42) wymaga smyczy nauki. Wiersz zaczyna się pod `454076 + 176 × numer`. Flaga +132 wynosi 1, akcja zauważenia +136 to 242, pierwsze akcje kopiowania +140 to odpowiednio 246, 48 i 101. Polska lekcja w `Scripts/InfoScript2.txt` w wierszach 4040–4046 opisuje pokaz przy spichlerzu. Wiersze 934–935 sygnalizują brak doświadczenia, a 6459 brak energii.

## Co wynika z porównania źródeł

- [Instrukcja, strony 18–19](https://www.mogelpower.de/manuals/Black_and_White_Handbuch.pdf#page=18) opisuje wpływ smyczy nauki na uwagę i tempo przyswajania cudów. [Poradnik gracza](https://www.supercheats.com/pc/walkthroughs/blackandwhite-walkthrough01.txt) opisuje żarówkę z procentem nad głową i zaleca 10–15 s między pokazami. W Eden odstęp wynika z licznika tur opisanego poniżej.

- [Analiza obserwacji](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/core/CreatureBrain.cpp#L181-L224) odróżnia pierwszy kontakt z cudem od jego opanowania. Kolejne zauważenie tego samego cudu zalicza się po przerwie dłuższej niż 50 tur. W komentarzu opisano premię dwóch punktów na smyczy nauki. Ta rekonstrukcja nie realizuje jeszcze premii i używa starszego pola gatunku.
- Szacunek dla samych pokazów to zaokrąglony w górę iloraz progu i trzech punktów za pokaz. Iloczyn bazy i współczynnika trzeba policzyć w f32. Dla leczenia wynik wynosi wtedy dokładnie 33. Pozostawienie pośredniego wyniku w podwójnej precyzji dodaje błędnie dwunastą lekcję.
- [Pomiary gracza Vir](https://www.bwgame.net/threads/creature-data.6846/) dla jedzenia zgadzają się z tym modelem dla 15 z 17 gatunków, w tym małpy (5), krowy (9) i tygrysa (18). U ogra i goryla gracz uzyskał 14 zamiast obliczonych 13. Brakuje niezależnego pomiaru dla leczenia.
- [Warunki próby](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/src/core/CreatureActionValidity.cpp#L19-L26) obejmują co najmniej połowę postępu, zgodę i możliwość poniesienia kosztu. [Opis naśladowania](https://github.com/sp00nznet/bw/blob/eb48ae2773c016723778957ff19665a9beb72e52/docs/creature-chooser.md#L916-L987) opisuje nieudaną próbę wartą jeden punkt oraz osobisty koszt cudu równy kosztowi efektu podzielonemu przez 10 000. Dla [danych wyspy](MiracleData.md) oznacza to 0,7 i 0,6. Rekonstrukcja demonstruje wykonanie na przykładzie wody.

Nie ustalono dokładnego zasięgu wzroku młodej krowy. Wartość 225 m z analizy dotyczy rozmiaru 1. Nie znamy tempa samoczynnego odzyskiwania energii na cuda. [Poradnik](https://www.cheatbook.de/wfiles/blackw.htm) zaleca karmienie po wyczerpaniu. Brakuje pomiaru, jak energia ciała przekłada się na zapas do rzucania cudów.
