# Budowanie i kontrola na Windows

## Sprawdzone stanowisko

Windows 11, i5-14500, RTX 4070 SUPER (sterownik 621.47), 32 GB RAM. Unreal Engine 5.9.0, CL 61469031, Visual Studio Community 2026 18.13.2, MSVC 14.52.37032, SDK 10.0.26100.0. UnrealBuildTool preferuje MSVC 14.50.35717 i ostrzega o nowszej wersji. Użyto narzędzi x64, dołączonego .NET 10 i D3D12. Python 3.13.14 do importu, PythonScriptPlugin do automatyzacji UE, Git 2.56, Git LFS 3.8.1 i gh 2.103.3.

Blender 5.2.5 LTS uruchamia skrypty w tle. Działa walidacja przez bpy i render Cycles. MCP Blendera nie nawiązał połączenia na 9876, zgłosił również nieaktualny dodatek. UE zawiera eksperymentalny ModelContextProtocol. Przy równoczesnej pracy edytorów port 8000 był zajęty. W tym projekcie automatyzację realizują CLI, Python i UAT. Nie ma zależności od usługi MCP.

## Pliki wymagane do odtworzenia

| Źródło lokalne | Użycie |
|---|---|
| `C:\Games\Black and White Complete Collection` | Zgodna rewizja gry, odczyt danych. Parametr `-Game`. |

UE_59_ROOT lub parametr -EngineRoot wskazuje katalog UE_5.9 nad Engine. Domyślnie używany jest wpis użytkownika Unreal Engine Builds 5.9, następnie katalog Epic Games pod profilem użytkownika. Skrypt przetestowano z PowerShell 7 w ścieżce projektu bez spacji. Python zewnętrzny wymaga wersji 3.12+ i biblioteki standardowej.

## Zadania Tools/Eden.ps1

| Zadanie | Wynik |
|---|---|
| Prepare | Import, Build i Assets. Zamknij wcześniej edytor tego projektu. |
| Import | Inwentaryzacja, EDN1, modele, atlas TGA, roślinność i kontrola zgodności z Land1. Wyniki w Content/Local i Saved. |
| Build | ProjectEdenEditor Win64 Development. |
| Assets | Kompilacja materiałów przez commandlet z -AllowCommandletRendering i utworzenie FirstIsland przez -nullrhi. Ponownie generuje materiały. Zachowuje istniejący poziom i sprawdza jego aktora. |
| Test | Testy Python. Bez domyślnej instalacji testy integracyjne mogą zostać pominięte. |
| Editor | Otwiera projekt z mapą FirstIsland. Kamera gry jest aktywna po Play. |
| Package | BuildCookRun Win64 Development, wynik w Builds/Windows. Wymaga przygotowanych danych i aktualnego modułu edytora. |
| Play | Uruchamia lokalny build w oknie. |
| Tour | Test spakowanego EXE bez widocznego okna w 1920 × 1080 z D3D12. Raport w Saved/win64-tour.log, pięć ujęć wyspy oraz HandGrip, HandThrow i OpeningGrip w Builds/Windows/ProjectEden/Saved/Screenshots/Windows. |
| Living | Trzy oddzielne uruchomienia pakietu Win64 z symulacją 30, 60 i 120 Hz. Logi Saved/living-win64-*.log. |
| Rock | Test stuknięcia, chwytu, zamachu, zderzenia, chwytu fragmentu, kolejnych podziałów i przywracania obiektów. Log Saved/rock-win64.log. |

Z 0.2.4 wystarczą Test, Build, Package, Tour, Living i Rock. Nie trzeba generować zasobów ponownie.

Po przejściu z 0.2.3 uruchom `python Tools/hand.py`, następnie Test, Build, Package, Tour i Living. Dla nowego stanowiska pozostaje pełne Prepare. Zaktualizowany kod wymaga pola rig.

`Tools/Eden.ps1 Living` powtarza sześć sekund ruchu w widoku samouczka. Sprawdza palce, kąt korekty nadgarstka na piasku, wygaszanie ruchu, najazd na kamień, chwyt, odłożenie i przeciąganie. EDEN_LIVING mierzy błąd projekcji wierzchołka 75 względem kursora bez chwytu i fazy zmiany kotwicy. avgDrawUs obejmuje CPU w DrawHand, bez czasu GPU. Częstotliwość symulacji jest zadana. Nie opisuje wydajności renderowania. Ostatni przebieg pozostawia sześć obrazów Living*.png obok ujęć Tour. Do rejestracji wszystkich klatek uruchom pakiet z `-EdenLiving -EdenHz=30 -UseFixedTimeStep -FPS=30 -EdenFilm -windowed -ResX=1920 -ResY=1080 -ForceRes -RenderOffscreen -unattended -NoSound`. Sekwencja trafi do Builds/Windows/ProjectEden/Saved/LivingFilm.

Tour sprawdza EDEN_POINTER, EDEN_DRAG i EDEN_NAVIGATION. W teście kontroler UE dostaje zdarzenia myszy, skrypt przesuwa wskazanie i wywołuje zoom o trzy kroki. Błąd kierunku po ustaleniu widoku musi być mniejszy niż 0,6°. EDEN_SCALE mierzy obwiednię wierzchołków dłoni w pikselach. Ze względu na obrót dłoni sprawdzamy dłuższy bok obwiedni. Przy 1080p test akceptuje 45–115 px na starcie oraz 18–32 px w czterech dalszych ujęciach. Zakres uwzględnia zmianę pozy dłoni i kąta obserwacji. EDEN_CONTACT mierzy wysokość punktu wskazania względem siatki gruntu. EDEN_DEMO mierzy różnicę między przebiegami z Data/HandDemo a odpowiedzią kamery w Eden. Podaj -Game ze ścieżką instalacji, jeżeli jest inna niż domyślna. Dla próby w edytorze dodaj do -EdenTour argument "-EdenReference=ścieżka do katalogu HandDemo". Tour wymaga wysokości punktu wskazania 0–30 cm w pięciu kadrach i co najmniej 300 próbek w każdym porównaniu. Dopuszczalny błąd średniokwadratowy po pierwiastkowaniu wynosi 2° i 2 m. Są to kryteria regresji Eden. Dodatkowo sprawdź ręcznie fizyczne wejście w Play.

Po zmianach w importowanych teksturach ponów Import i Assets. Po zmianach C++ ponów Build. Następnie Package i Tour. Nie uruchamiaj dwóch kompilacji równocześnie. Kod 10 przy ConflictingInstance oznacza zajęty mutex UnrealBuildTool. Sprawdź wcześniejsze komunikaty przed zmianami SDK.

## Kontrola rozłupywania

`Tools/Eden.ps1 Rock` uruchamia pakiet 1080p z `-EdenRock -UseFixedTimeStep -FPS=60`. Te same parametry z `-game` działają w UnrealEditor. Sprawdź EDEN_ROCK PASS i obrazy RockTap, RockCarry, RockSwing, RockSplit, RockPieces oraz RockPickup obok ujęć Tour. W wyznaczonym ruchu przez pusty teren sprawdzamy maksymalną różnicę położenia chwytu i kursora do 1 px, a przy szybkim zamachu od 10 px do 20% wysokości okna. Próba wymaga dwóch fragmentów po stuknięciu i po uderzeniu, braku rozpadu po zwykłym odłożeniu i odzyskania pierwotnej liczby instancji oraz ciał po resecie.

## Widoczność dłoni przez przeszkodę

Po aktualizacji wykonaj Build i Package. Uruchom pakiet z `-EdenLiving -EdenOcclusion -EdenHz=60 -UseFixedTimeStep -FPS=60 -windowed -ResX=1920 -ResY=1080 -ForceRes -RenderOffscreen -unattended -NoSound`. Test ustawia przed dłonią bryłę bez kolizji. HandOccluded.png pokazuje ujęcie z wyłączoną nakładką. HandVisible.png powinien pokazać dłoń przed bryłą. Oba obrazy są w katalogu zrzutów pakietu.

## Kontrola widoku edytora

Uruchom z katalogu projektu. Skrypt zamyka tę instancję po sprawdzeniu grup obiektów i zleceniu zrzutu.

```powershell
$ue = Get-ItemPropertyValue 'HKCU:\Software\Epic Games\Unreal Engine\Builds' -Name '5.9'
& "$ue\Engine\Binaries\Win64\UnrealEditor.exe" "$PWD\ProjectEden.uproject" "-ExecutePythonScript=$PWD/Tools/editor_check.py" -NoLiveCoding -culture=en -RenderOffscreen -unattended -NoSound -nop4 -nosplash "-abslog=$PWD/Saved/editor_check.log" "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False"
```

Oczekiwane są EDEN_EDITOR_READY i świeży Saved/EditorView.png. Do próby gry w edytorze zamiast -ExecutePythonScript użyj -game -EdenTour -windowed -ResX=1920 -ResY=1080 -ForceRes i zmień nazwę logu. Zrzuty trafią do Saved/Screenshots/WindowsEditor. Pierwsza kompilacja shaderów może potrwać kilka minut.
