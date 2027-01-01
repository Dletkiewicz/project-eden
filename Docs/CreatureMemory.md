# Co pamięta krowa po ponownym uruchomieniu

[Mapa projektu](Index.md) · [Zachowanie bez smyczy](CreatureMind.md) · [Nauka cudów](CreatureLearning.md) · [Kod zapisu](../Source/ProjectEden/CalfMemory.cpp) · [Narzędzie do prób](../Tools/MindLab.ps1)

Po ponownym uruchomieniu tego samego wariantu Eden krowa pamięta więź z graczem, stosunek do zboża, ocenione zachowania i skutki własnych działań. Jeżeli widziała, jak opiekun uzupełnia zapasy w głodnej wiosce, może później sama zanieść zboże do spichlerza. Nawet przy tej samej wiedzy jej decyzja zależy od widocznych zapasów, głodu, zmęczenia i dostępności drogi.

To profil wiedzy jednego chowańca na pierwszej wyspie. Nowa rozgrywka ma własny stan wioski i ciała. Pozycja, niesiony przedmiot, trasa, smycz, głód, obrażenia, rozpoczęty rzut i otwarte okno oceny pozostają częścią bieżącej sesji. Zakończenie gry w trakcie czynności nie uruchamia jej od nowa po wczytaniu.

## Rozwój i rejestr demonstracji

| Obszar | Co zachowuje wersja 2 |
|---|---|
| Wychowanie | Więź, temperament, inicjatywę, samodzielność, skłonność do ryzyka i wyuczone wagi pobudek. Chwilowe emocje wygasają. Wiek i rozmiar ciała zaczynają się od ustawień wyspy. |
| Oceny | Kontekst, znane cechy, oceny i siłę przykładów. Odczyt odbudowuje drzewa ocen. Identyfikator ostatniej lekcji chroni przed ponownym przypisaniem tej samej oceny. |
| Czynności | Dla każdej pary rodzaju obiektu i czynności osobne liczniki prób, udanych działań, nagród, skarceń i demonstracji. Oceniony zamiar może mieć ocenę bez wykonanego działania. |
| Pokazy | Oddzielne liczniki rozpoznania przenoszenia, rogu i leczenia oraz własnych prób i powodzeń. Przy sześciu rodzajach skutku zapis obejmuje przesłanki pomocy i pokazu, aprobatę oraz przykłady gracza i pracowników. To podsumowania doświadczeń. Gra nie odtwarza kolejnych klatek pokazu. |
| Cuda | Punkty jedzenia i leczenia, preferencje, ostatni rodzaj celu i miejsce pokazu jedzenia, osobisty zapas mocy, możliwość ćwiczenia i pozostały czas do ponownego użycia. Czas przy zamkniętej grze nie odnawia mocy. |
| Pamięć otoczenia | Obserwacje miejsc, spichlerzy i ludzi z wiekiem informacji oraz pewnością, relacje i ważne epizody. Po wczytaniu krowa ponownie sprawdza widoczność. Osada jest wiązana z identyfikatorem mapy. Pamięć o osobach spoza początkowej populacji wygasa przy rejestracji świeżej wyspy, żeby uniknąć pomylenia nowo narodzonych mieszkańców. |
| Niedokończona dostawa | Rodzaj zapasu, osadę i pozostały czas zainteresowania celem. Podjęcie go na nowo wymaga ponownego znalezienia zasobu i drogi. |

## Gdzie leży profil

| Uruchomienie | Katalog względem katalogu projektu |
|---|---|
| Pakiet przez Play.cmd | `Builds/Windows/ProjectEden/Saved/SaveGames` |
| Gra z edytora | `Saved/SaveGames` |
| Pakiet Development z `-EdenMindSlot=Lekcja` | `Builds/Windows/ProjectEden/Saved/MindLab/Lekcja` |
| Gra z edytora z `-EdenMindSlot=Lekcja` | `Saved/MindLab/Lekcja` |
| Eksport i archiwum prób | `Saved/MindArchive` wspólny dla obu uruchomień |
| Automatyczna próba zapisu | `MemoryQA` zamiast `SaveGames` w katalogu Saved danego uruchomienia |

Domyślna nauka korzysta z `Calf.mind`. Przełącznik `-EdenClassicLearning` wybiera osobny `CalfClassic.mind`, żeby szybkie lekcje nie zmieniały postępu przy wyższych progach. Przy wymianie całego katalogu Builds zachowaj katalog SaveGames i wybrane profile prób. Do jednorazowej gry bez odczytu ani zapisu pamięci użyj `Play.cmd -EdenNoMemory`.

## Jak sprawdzić wychowanie w osobnym profilu

Użyj pakietu **Development**. W Shipping przełącznik `-EdenMindSlot` jest wyłączony, więc nie izoluje próby od zwykłego zapisu. Wykonuj operacje na profilu przy zamkniętej grze. Poniższe polecenia uruchamiaj z katalogu projektu w PowerShell.

1. Uruchom `.\Play.cmd -EdenMindSlot=Lekcja -EdenSeed=17001`. Pokaż krowie dostawę lub oceń wybraną czynność. Zamknij grę po zapisaniu lekcji.
2. Sprawdź pliki i zachowaj stan początkowy do porównania.

   ```powershell
   .\Tools\MindLab.ps1 Inspect Lekcja
   .\Tools\MindLab.ps1 Copy Lekcja Proba
   .\Tools\MindLab.ps1 Export Lekcja PoPierwszymPokazie
   ```

3. Uruchom `.\Play.cmd -EdenMindSlot=Proba -EdenSeed=17001 -EdenFreezeMind -EdenTrace`. Porównaj wybór w podobnych warunkach i sprawdź wpisy `EDEN_MEMORY loaded` oraz `EDEN_TRACE`. Zamrożenie blokuje dalsze uczenie i zwykły zapis profilu. Usunięcie przełącznika przy kolejnym uruchomieniu pozwala kontynuować wychowanie.
4. Po zamknięciu gry możesz zresetować profil próbny i wczytać wcześniejszy eksport.

   ```powershell
   .\Tools\MindLab.ps1 Reset Proba
   .\Tools\MindLab.ps1 Import Proba PoPierwszymPokazie
   ```

`Reset` przenosi cały katalog do archiwum pod nową nazwą z datą UTC i losowym przyrostkiem. Wpis `EDEN_MINDLAB destination` podaje pełną ścieżkę. Do odzyskania tej wersji użyj ostatniego członu ścieżki jako trzeciego argumentu `Import`. Bez importu następne uruchomienie na tej nazwie rozpocznie wychowanie od zera. Żadna operacja nie zastąpi istniejącego katalogu docelowego. Dopisz `-Editor`, żeby wybrać katalog prób edytora.

[MindLab.ps1](../Tools/MindLab.ps1) przyjmuje nazwy do 32 znaków złożone z liter, cyfr, `_` lub `-`. Pracuje na całym profilu próbnym, łącznie z obecnymi wariantami lekcji i kopiami `.bak`. Odrzuca ścieżki, nazwy urządzeń, dowiązania, nietypowe pliki, osierocone kopie, błędne nagłówki, nieznane wersje, niezgodność wariantu i błędne CRC. Kontrolę wartości wewnątrz modelu przeprowadza gra. W razie błędu skrypt kończy działanie przed opublikowaniem profilu. Narzędzie nie przyjmuje ścieżki zwykłego zapisu.

## Zapis i odzyskiwanie

Gra sprawdza potrzebę zapisu po geście, co 8 sekund symulacji i przy zamykaniu rozgrywki. Pierwsza zmiana wiedzy tworzy plik główny i identyczną kopię. Późniejsze zapisy zostawiają poprzedni poprawny stan w pliku z przyrostkiem `.bak`. Przy niezmienionej wiedzy zapis pomija operacje dyskowe. Wyjątkiem jest odbudowa profilu po wczytaniu kopii. Każdy nowy plik przed podmianą jest odczytywany z pliku tymczasowego i porównywany z oczekiwaną zawartością.

Gdy plik główny zniknie albo nie przejdzie kontroli sumy lub wartości, Eden próbuje użyć kopii. Wpis `EDEN_MEMORY loaded` z `backup=1` oznacza powodzenie. Następny zapis odtwarza główny plik z zachowaniem sprawnej kopii. Obca wersja, brak dostępu, dwa uszkodzone pliki lub zmiana profilu przez drugi proces po odczycie powodują wstrzymanie zapisu. W takim przypadku sprawdź w logu powód przy `EDEN_MEMORY disabled`. Przed kolejną próbą zachowaj oba pliki.

## Format Eden

[FCalfMemory](../Source/ProjectEden/CalfMemory.h) korzysta z własnego formatu Eden, niezależnego od zapisów Complete Collection. Wersje 1 i 2 mają nagłówek `CALM`, dwa pola uint16 określające wersję i wariant lekcji, jawnie wybrane pola wiedzy i sumę CRC32 poprzedzających bajtów. Odczyt sprawdza dane w osobnej kopii przed zastosowaniem. Przy migracji v1 gra zachowuje wcześniejsze liczniki, wiedzę o cudach i oceny oraz uczy nowy model z dawnych przykładów. Brakujące pola zaczynają z wartościami domyślnymi. Log `EDEN_MIGRATION read=1 write=2` potwierdza odczyt. Kolejny zapis tworzy v2 i zachowuje poprzedni poprawny stan jako kopię.

Limit rozmiaru wynosi 65 536 bajtów. Odczyt [doświadczeń](../Source/ProjectEden/CalfExperience.h) dopuszcza do 96 przykładów ocen przedmiotów i do miliona zdarzeń w każdym liczniku nawyku. [Model ocen](../Source/ProjectEden/CalfOpinion.cpp) przechowuje do 14 ważonych przykładów na metodę oraz 8 na cel. [Pamięć otoczenia](../Source/ProjectEden/CalfPerception.h) ma miejsce na 32 obiekty i miejsca, 8 spichlerzy, 18 osób, 32 relacje i 32 epizody. [Model opiekuna](../Source/ProjectEden/CalfMentor.cpp) zajmuje 324 bajty, [rozszerzenie stanu cudów](../Source/ProjectEden/CalfLearning.cpp) kolejne 26 bajtów.

[TestBrain.ps1](../Tools/TestBrain.ps1) uruchamia oddzielne procesy treningu, odczytu, odzyskiwania i ochrony nowszej wersji. Porównuje prognozę przed i po restarcie także dla nieznanej sytuacji i kolejnej lekcji. Próba `EDEN_MENTOR_MODEL` sprawdza oddzielnie odtworzenie wiedzy o celu pokazu, mocy i oczekiwania na cud po zmianie zegara symulacji. Uruchamianie prób opisuje [procedura budowania i testów](Build.md).
