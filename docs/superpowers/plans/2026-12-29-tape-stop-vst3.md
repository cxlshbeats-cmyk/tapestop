# Tape Stop VST3 Implementation Plan (etap 1)

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Wtyczka VST3 (Windows 64-bit) z siatką, na której układa się tape stopy na gotowej melodii w FL Studio.

**Architecture:** Silnik dźwięku w czystym C++17 (`core/`), bez JUCE, testowany lokalnie. Cienka warstwa JUCE (`plugin/`) podaje mu tempo i pozycję, trzyma stan i rysuje okno. Plik dla Windows buduje GitHub Actions.

**Tech Stack:** C++17, CMake 3.22+, JUCE 8.0.9 (FetchContent), GitHub Actions `windows-latest`.

**Spec:** https://claude.ai/artifact/FKKX5rQHMfwv6N5sJmbdcV

## Global Constraints

- Zero opóźnienia; poza blokami wyjście = wejście, próbka w próbkę.
- 4 patterny po 1, 2 lub 4 takty (4/4); siatka 1/8, 1/16, 1/32. Każdy pattern ma własne bloki, gałki i nośnik.
- Rzędy Tape Stop A i B; przy nakładaniu gra A. Shimmer to etap 2 (poza planem).
- Długość: płynnie 1/32 do 1 taktu (`lengthBeatsFromKnob` w `core/Presets.h`), skrajne prawe = cały blok (domyślnie). Dłuższa niż blok jest ucinana, krzywa bez ściskania.
- Rozpęd: końcówka bloku, `min(blok/4, takt/8)`.
- Zmiana patternu działa od razu, z krótkim przejściem.
- Szum i trzaski tylko w blokach; ten sam render przy każdym eksporcie.
- Gdy FL nie gra, sygnał przechodzi bez zmian.

## Review Focus

1. Pętla w playliście wraca w środku bloku: blok startuje od nowa, bez trzasku (test w T3).
2. Stop transportu w środku stopu: powrót do czystego sygnału, bez starego audio przy wznowieniu (T3).
3. Inne próbkowanie lub rozmiar bufora: ten sam wynik (T3, T5).
4. Bardzo wolne tempo lub automatyzacja tempa: bufor 30 s nie jest przekraczany (T3).
5. Zmiana patternu w środku stopu: płynne przejście (T5).

## Pliki

```
core/Grid.h          czas: PPQ -> takt, krok, blok
core/Curve.h         krzywe hamowania i rozpędu
core/TapeVoice.*     bufor i odtwarzanie ze zmienną prędkością
core/Medium.*        wygładzenie i nośniki
core/Engine.*        patterny, rzędy, priorytet
plugin/Processor.*   JUCE: audio, transport, parametry
plugin/State.*       zapis stanu i presety
plugin/Editor.*      okno
tests/test_*.cpp     testy rdzenia (assert, ctest)
.github/workflows/build.yml
```

Lokalnie: `cmake -B build -DBUILD_PLUGIN=OFF && cmake --build build && ctest --test-dir build --output-on-failure`. Każde zadanie: test, porażka, kod, sukces, commit.

---

### Task 1: Siatka czasu
**Files:** `CMakeLists.txt`, `core/Grid.h`, `tests/test_grid.cpp`

**Produces:**
```cpp
struct Block { int startStep; int lengthSteps; };
double stepPpq(int stepsPerBar);                       // 4.0 / stepsPerBar
double patternPpq(int bars);                           // 4.0 * bars
const Block* blockAt(const std::vector<Block>&, double ppq, int stepsPerBar, int bars);
```
- [ ] Testy: `assert(stepPpq(16)==0.25)`; blok `{4,2}` obejmuje ppq `1.0` i `1.49`, nie obejmuje `1.5`; to samo dla `ppq+patternPpq(bars)`; ujemne ppq nie zwraca błędnego bloku (`blockAt(..., -0.1, 16, 1)` = `nullptr` dla `{4,2}`).
- [ ] Implementacja, `ctest`, commit.

### Task 2: Krzywe
**Files:** `core/Curve.h`, `tests/test_curve.cpp`

**Produces:**
```cpp
enum class CurveType { Even, Lazy, Sharp, Custom };
double brakeSpeed(CurveType, double x, double strength, double bend); // x,strength 0..1; bend -1..1
double spinSpeed(double x, double fromSpeed);                          // fromSpeed -> 1
```
`speed = 1 - strength*c(x)`; `c`: Even `x`, Lazy `x^3`, Sharp `1-(1-x)^3`, Custom `x^(2^(2*bend))`.
- [ ] Testy: dla każdej krzywej `brakeSpeed(t,0,1,0)==1`, `brakeSpeed(t,1,1,0)==0`; `brakeSpeed(Even,1,0.5,0)==0.5`; prędkość nie rośnie z `x`; `spinSpeed(0,0)==0`, `spinSpeed(1,0)==1`.
- [ ] Implementacja, `ctest`, commit.

### Task 3: Głos tape stopu
**Files:** `core/TapeVoice.h`, `core/TapeVoice.cpp`, `tests/test_voice.cpp`

**Consumes:** `brakeSpeed`, `spinSpeed`.

**Produces:**
```cpp
enum class Return { Jump, SpinUp };
struct StopSettings { double brakeSeconds; /* 0 = cały blok */ double strength; CurveType curve; double bend; Return ret; double mix; };
class TapeVoice {
public:
  void prepare(double sampleRate, int channels);   // bufor 30 s, alokacja tylko tu
  void start(const StopSettings&, double blockSeconds, double barSeconds, double offsetSeconds);
  void stop();                                     // przejście 10 ms do sygnału na żywo
  void reset();
  void process(float* const* io, int numSamples);  // zawsze zapisuje wejście do bufora
};
```
Odczyt z interpolacją Hermite'a; przejścia 10 ms; poniżej prędkości 0.05 wzmocnienie maleje liniowo do 0.
- [ ] Testy (sinus 440 Hz, 48 kHz): bez `start` wyjście == wejście; po pełnym zatrzymaniu przed końcem bloku `|out| < 1e-4`; dla każdej próbki `|out[n]-out[n-1]| < 0.1` na obu brzegach; `SpinUp` kończy z prędkością 1; bufory 32 i 1024 dają identyczny wynik; 44.1 i 96 kHz mają zatrzymanie w tym samym czasie ±1 ms; `start` z `offsetSeconds>0` (powrót pętli) nie klika; `reset` i ponowne granie nie odtwarzają starego audio; `blockSeconds=96` nie wychodzi poza bufor.
- [ ] Implementacja, `ctest`, commit.

### Task 4: Wygładzenie i nośniki
**Files:** `core/Medium.h`, `core/Medium.cpp`, `tests/test_medium.cpp`

**Produces:**
```cpp
enum class MediumType { Tape, Cassette, Vinyl, OldVinyl };
class Medium {
public:
  void prepare(double sampleRate);
  void startBlock(MediumType, uint64_t seed);
  double speedWobble(double tSeconds) const;                       // mnożnik prędkości
  void process(float* const* io, int ch, int n, double speed, double smoothing);
};
```
Tape: miękkie nasycenie. Cassette: falowanie, szum, filtr góry. Vinyl: trzaski. OldVinyl: mocne trzaski, nierówne obroty, wąskie pasmo. `smoothing`: zaokrągla zmiany prędkości i obniża filtr dolnoprzepustowy wraz ze spadkiem prędkości.
- [ ] Testy: ten sam `seed` daje identyczne próbki; `speedWobble` dla Tape == 1.0; OldVinyl odchyla się więcej niż Cassette; przy `speed=0.3, smoothing=1` energia 8 kHz mniejsza niż przy `smoothing=0`.
- [ ] Implementacja, `ctest`, commit.

### Task 5: Silnik z patternami
**Files:** `core/Engine.h`, `core/Engine.cpp`, `tests/test_engine.cpp`

**Consumes:** Task 1, 3, 4.

**Produces:**
```cpp
struct RowSettings { StopSettings stop; MediumType medium; double smoothing; };
struct Pattern { int bars=1; int stepsPerBar=16; std::array<std::vector<Block>,2> blocks; std::array<RowSettings,2> rows; };
struct Transport { bool playing; double bpm; double ppq; };
class Engine {
public:
  void prepare(double sampleRate, int channels);
  void setPattern(int index, const Pattern&);     // 0..3, bez blokowania wątku audio
  void select(int index);
  void process(float* const* io, int numSamples, const Transport&);
};
```
- [ ] Testy: start bloku co do próbki w środku bufora; przy nakładaniu A i B wynik == samo A; dwa patterny z różnymi nośnikami brzmią różnie; `select` w środku stopu: `|różnica próbek| < 0.1`; `playing=false` daje wyjście == wejście; dwa przebiegi i różne bufory dają identyczny wynik; bpm 40 -> 200 w trakcie nie wychodzi poza bufor.
- [ ] Implementacja, `ctest`, commit.

### Task 6: Pierwsza wersja do odsłuchu
**Files:** `plugin/Processor.h/.cpp`, `.github/workflows/build.yml`, `CMakeLists.txt`

**Consumes:** `Engine`.

Stereo efekt VST3, ogólne okno JUCE z parametrami, na stałe wpisany pattern testowy (stop w 2. i 4. ćwierćnucie). CI: testy, build Release, artefakt z plikiem `.vst3`.
- [ ] Push na repozytorium GitHub użytkownika (za jego zgodą); workflow zielony.
- [ ] Użytkownik kopiuje `.vst3` do `C:\Program Files\Common Files\VST3`, skanuje w FL i odsłuchuje. Poprawki brzmienia przed Task 7.

### Task 7: Stan i presety
**Files:** `plugin/State.h/.cpp`, `tests/test_state.cpp` (w CI)

**Produces:** `juce::ValueTree toTree(const std::array<Pattern,4>&, int selected);` `bool fromTree(const juce::ValueTree&, std::array<Pattern,4>&, int& selected);` Parametr `pattern` (1..4) automatyzowalny; gałki każdego patternu jako osobne parametry `p{1..4}_{a|b}_{nazwa}`.
- [ ] Testy: zapis i odczyt daje to samo; śmieci na wejściu zwracają `false` i nie zmieniają stanu.
- [ ] Presety fabryczne z `core/Presets.h` (`kFactoryPresets`, 8 sztuk) i zapis własnych; commit.

### Task 8: Okno
**Files:** `plugin/Editor.h/.cpp`, `plugin/GridView.h/.cpp`

Wybór patternu, długość, siatka, 2 rzędy (klik dodaje, przeciąganie rozciąga i przesuwa, prawy klik usuwa), kursor odtwarzania, gałki Długość, Siła, Wygładzenie, Mix, wybór krzywej i jej wygięcia, Powrót, Nośnik, lista presetów.
- [ ] Logika edycji bloków jako czyste funkcje w `core/GridEdit.h` z testami: bloki w rzędzie nie nachodzą i nie wychodzą poza pattern.
- [ ] CI zielone, użytkownik sprawdza listę w FL: automatyzacja, zapis projektu, dwa eksporty identyczne.
