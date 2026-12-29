# Plan: ukończone kopalnie na karcie SD i ich przeglądarka

Status: etapy 1–5 zrobione i sprawdzone na obrazach kart oraz w emulatorze. **Do zrobienia przed wydaniem: próby na
konsoli** (patrz [Testy](#testy)).

Zmiany względem planu:

- Lista pokazuje najnowsze kopalnie na górze, a nie w kolejności folderu.
- Numer nowego pliku ustalany jest przy każdym zapisie, bo kartę można w każdej chwili podmienić.
- exFAT nie ma osobnego komunikatu: przy każdej karcie bez FAT16/FAT32 gra prosi o sformatowanie w FAT32.
- Nieudany zapis pokazuje podsumowanie jako „SD failed” lub „SD full”. Przy braku karty nie pokazuje nic.
- Każdy zapisany blok jest odczytywany i porównywany, a blok do zmiany czytany dwa razy, bo sumy kontrolne karty nie są sprawdzane.
- Koszt: ok. 7,7 KB flasha zamiast 5 KB (obraz 49 448 B, zapas 984 B do granicy) i ok. 130 B RAM-u.

## Cel

Każda ukończona kopalnia zapisuje się na karcie SD jako osobny plik z układem maszyn i wynikiem. Liczbę zapisów
ogranicza wtedy karta, a nie 244 bajty zapisu w konsoli. Zapisane kopalnie ogląda się w grze.

Dotyczy gry `games/DiamondMineChallenges/`; ścieżki bez pełnego adresu są w jej `src/` albo w `lib/MineCore/src/mine/`.

## Punkt wyjścia

| | Stan |
|---|---|
| Slot microSD | Rev0 i Rev1; dzieli SPI1 z ekranem |
| Biblioteka CHSd (pakiet CHGame) | tylko odczyt FAT16/FAT32; ok. 1,7 KB flasha i 24 B RAM-u |
| Biblioteka SD z Arduino | raczej odpada: trzyma w RAM-ie bufor 512 B |
| Emulator | karta z odczytem i zapisem; w przeglądarce także menedżer plików (`sdcard.html`) |
| Wolny flash | ok. 8,5 KB do granicy 50 432 B, przy której działają obie strony zapisu |
| Wolny RAM | ok. 520 B |

Szacowany koszt całości: ok. 5 KB flasha. To szacunek, do sprawdzenia po etapie 2.

## Założenia

- **Karta jest dodatkiem.** Rekordy, ustawienia i bieżący układ zostają w pamięci konsoli. Bez karty gra działa jak teraz.
- **Zapis jest automatyczny** po każdym ukończeniu. Pomijany jest tylko układ taki sam jak ostatnio zapisany lub
  wczytany; porównywanie ze wszystkimi plikami trwałoby za długo.
- **Karta musi być w FAT16 lub FAT32.** Karty od 64 GB są zwykle w exFAT: gra pokazuje wtedy prośbę o sformatowanie.
- **Gra niczego nie kasuje** i nie zmienia istniejących plików. Usuwa się je na komputerze.

## Format pliku

`DMINE/WW-NNNNN.TXT`: numer wyzwania i kolejny numer kopalni, np. `DMINE/02-00014.TXT`. Zwykły tekst, najwyżej 512 B,
czyli jeden blok karty:

```
DMINE 1
02 Coal rush
cost 31
time 2022
. . . . . b^. .
. . . . . b^. .
. . . . . D^. .
```

- Pierwszy wiersz to wersja formatu, czas jest w dziesiątych sekundy.
- Pole planszy to dwa znaki: maszyna (`b` taśma, `D` wiertło, `S` piec, `C` kruszarka, `Y` rozdzielacz) i kierunek
  (`^ > v <`). Puste pole to `. `.
- Największa plansza (22 wiersze) zajmuje 374 B, więc na nagłówek zostaje 138 B.
- Terenu nie ma w pliku: wynika z numeru wyzwania. Dlatego map opublikowanych wyzwań nie wolno już zmieniać.
- Plik mógł być edytowany ręcznie. Przy wczytywaniu trzeba sprawdzić numer, rozmiar i każde pole, a koszt policzyć na nowo.

## Przeglądarka w grze

1. Wejście z listy wyzwań: SELECT na wybranym wyzwaniu otwiera listę jego kopalni.
2. Lista: numer, koszt, czas i gwiazdki, po 5 na ekranie. W RAM-ie są tylko widoczne wiersze, więc kolejność jest taka jak
   w folderze, bez sortowania.
3. Podgląd: plansza z układem, bez możliwości edycji.
   - START odtwarza przebieg. Odtworzenie nie zmienia rekordów i nie tworzy pliku.
   - B wczytuje kopalnię do edycji. Zastępuje ona bieżący układ, więc gra prosi o potwierdzenie.
   - A wraca do listy.
4. Osobne komunikaty: brak karty, exFAT, brak zapisanych kopalni, uszkodzony plik.

## Etapy

### 1. Powtarzalny wynik

Maszyny są aktualizowane w kolejności miejsc w tablicy `entities`, a ta zależy od kolejności budowania. Po wczytaniu układu
może być inna, więc czas mógłby się nieznacznie różnić. Przed startem trzeba ułożyć maszyny według pól planszy
(`resetEntities` w `entities/Entity.cpp`). Test: ten sam układ zbudowany w różnej kolejności daje ten sam czas.

### 2. Zapis na kartę

Nowy moduł `games/DiamondMineChallenges/src/card/`, z CHSd do odczytu.

- `sd::init()` i odczyt zostają z CHSd. Do dopisania jest zapis bloku (CMD24) z czekaniem na koniec zapisu.
- CHSd nie udostępnia adresu bloku ani stanu karty potrzebnych do zapisu. Trzeba zrobić własną, zmienioną kopię w `src/card/`,
  z zachowaniem jej licencji (`LICENSE`, `NOTICE`).
- Tworzenie pliku zajmuje jeden klaster. Kolejność: dane, obie kopie FAT, na końcu wpis w katalogu. Zanik zasilania zostawia
  wtedy najwyżej zgubiony klaster, a inne pliki są bezpieczne.
- Do obsłużenia: utworzenie folderu `DMINE`, powiększenie pełnego folderu, pełna karta, licznik wolnych klastrów FAT32 (FSInfo),
  karta tylko do odczytu.
- Karta działa tylko między `gfx_wait()` a następnym wysłaniem obrazu, na buforze `gfx_chunkScratch()`. Tak samo robi `updateSave()`.
- Każdy błąd kończy się komunikatem „Card: not saved”. Gra toczy się dalej, a rekord i tak jest w konsoli.

### 3. Kopalnia jako plik

Zapis i odczyt formatu w `game/MineFile.*`, bez zależności od karty, żeby dało się go testować na komputerze.
Podpięcie pod ukończenie wyzwania (`finish()` w `game/Game.cpp`) przez żądanie obsługiwane przy rysowaniu.

### 4. Przeglądarka

`ui/MineList.*` na elementach z `ui/Widgets.*` oraz tryb podglądu w `Phase`. Folder trzeba przechodzić przez `fat::list`:
`fat::match` pomija najwyżej 255 plików.

### 5. Dokumentacja

`README.md` (karta, format FAT32, przeglądarka) i `CONTRIBUTING.md` (format pliku, zakaz zmiany opublikowanych map).

Później, przy forku: przeglądarka plików na stronie w `web/`.

## Testy

- **Na komputerze, w `scripts/test.sh`:**
  - zapis na obrazach FAT16 i FAT32, z różną wielkością klastra, z tablicą partycji i bez niej;
  - po każdym zapisie kontrola obrazu przez `fsck_msdos -n` i porównanie pozostałych plików;
  - przerwanie po każdym kolejnym zapisanym bloku: pozostałe pliki muszą zostać nienaruszone;
  - pełny folder, pełna karta, więcej niż 255 plików;
  - zapis i odczyt kopalni daje ten sam układ, a zepsute pliki są odrzucane.
- **W emulatorze:** ukończenie, plik na karcie, podgląd, odtworzenie z tym samym czasem, wczytanie do edycji, gra bez karty.
- **Na konsoli, przed wydaniem:** kilka kart różnych producentów, wyjęcie karty w trakcie gry, muzyka podczas zapisu.
  Najpierw karty bez ważnych danych.
- **Rozmiar:** obraz najwyżej 50 432 B na obu płytkach.

## Ryzyka

| Ryzyko | Co z nim |
|---|---|
| Błąd zapisu uszkadza dane na karcie gracza | bezpieczna kolejność zapisu i testy na obrazach przed pierwszą próbą na konsoli |
| Zabraknie flasha | pomiar po etapie 2; w razie potrzeby okrojenie przeglądarki do listy i wczytania do edycji |
| Zapis zatrzymuje obraz | karta może odpowiadać nawet setki ms; zapis tylko na ekranie podsumowania |
| Tysiące plików spowalniają listę | numer nowego pliku ustalany raz na wejście do wyzwania, nie przy każdym zapisie |
