# Attempt Stats

Geode-Mod für Geometry Dash 2.2091 (Geode 6.1.0): durchschnittliche Attempts pro Schwierigkeit, Sternzahl und Demon-Typ, mit Diagrammen. Was sie im Spiel zeigt, steht in [about.md](about.md).

## Was gezählt wird

- Geschaffte (100 %), bewertete Level: Main-, Online-, Daily/Weekly/Event- und Gauntlet-Level.
- Ist dasselbe Level mehrfach gespeichert (z. B. normal und als Daily), zählt der Eintrag mit den meisten Attempts.
- GD speichert nur die Gesamtzahl der Attempts. Versuche nach dem ersten Schaffen sind also enthalten.
- Gelöschte Level stehen nicht mehr im Spielstand und fehlen deshalb.
- RobTops eigene Demons haben keinen Demon-Typ und zählen wie im Spiel als Hard Demon.

## Bauen

Mit installierter [Geode CLI und SDK](https://docs.geode-sdk.org/getting-started/):

```sh
geode build
```

Alternativ das Projekt zu GitHub pushen: Der Workflow in `.github/workflows` baut die Mod für alle Plattformen und legt die `.geode`-Datei als Artefakt ab. Die Datei kommt in den Ordner `geode/mods` im Spielverzeichnis.

## Aufbau

- `src/stats`: Statistik-Logik ohne Geode-Abhängigkeit
- `src/game`: liest die geschafften Level aus dem Spielstand
- `src/ui`: Popup und Diagramme
- `tests`: Tests der Statistik-Logik

```sh
g++ -std=c++20 tests/stats_test.cpp src/stats/Stats.cpp -o /tmp/stats_test && /tmp/stats_test
```
