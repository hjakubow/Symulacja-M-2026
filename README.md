# Symulator Mistrzostw Świata 2026 (C++)

Aplikacja konsolowa w standardzie C++17 symulująca przebieg Mistrzostw Świata w Piłce Nożnej 2026 (48 reprezentacji w 12 grupach oraz faza pucharowa od 1/16 finału do finału) na podstawie rzeczywistych kadr, rankingów Elo oraz ocen umiejętności zawodników.

## Struktura repozytorium

| Plik / Katalog | Opis |
| :--- | :--- |
| `main.cpp` | Punkt startowy programu, obsługa parametrów wiersza poleceń oraz trybu Monte Carlo. |
| `world_cup.hpp` | Deklaracje struktur danych (`Team`, `Match`, `GroupStanding`) i funkcji symulatora. |
| `world_cup.cpp` | Implementacja parsera CSV, wyliczania siły drużyn oraz rozgrywania fazy grupowej i pucharowej. |

## Konwencja nazewnictwa (Coding Guidelines)

1. Struktury i typy danych zapisywane są w stylu `PascalCase` (np. `Team`, `Match`, `GroupStanding`).
2. Funkcje oraz zmienne zapisywane są w stylu `camelCase` z użyciem pełnych, opisowych nazw (np. `loadWorldCupTeams`, `expectedHomeGoals`, `thirdPlaceCandidates`).

## Pliki wejściowe

Program korzysta z czterech plików CSV umieszczonych domyślnie w folderze `FIFA/`:

| Plik | Zawartość |
| :--- | :--- |
| `teams.csv` | Lista 48 reprezentacji, przypisanie do grup (A–L) oraz ranking Elo. |
| `squads_and_players.csv` | Składy kadr narodowych powołanych na turniej. |
| `overall.csv` | Oceny umiejętności poszczególnych zawodników (`overall` w skali 1–99). |
| `matches_detailed.csv` | Terminarz spotkań fazy grupowej turnieju. |

## Budowanie i uruchamianie lokalnie (`g++`)

1. Skompiluj pliki źródłowe w głównym katalogu projektu:
   ```bash
   g++ -std=c++17 -O2 main.cpp world_cup.cpp -o world_cup_sim