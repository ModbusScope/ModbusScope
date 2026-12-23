# Improvement Issues

Goal: make the code base easier to test and maintain, and improve the architecture.

- **Confirmed**: follows directly from the code. Found by reading, not by running the app.
- **Potential**: needs a reproduction, a measurement or a design decision first.

Reviewed in depth so far: `ScopeController` and the code it calls directly.
Related: `architecture_review.md` (AR), `multi-device-coherence-audit.md` (MD), `test-audit.md`.

## Confirmed

### Architecture and testability

| ID | Issue | Where | Direction |
|---|---|---|---|
| A1 | `GraphView::plotResults()` timestamps samples and stores them in the model. Its `dataAddedToPlot` signal also drives the log file, so nothing is recorded without the UI. | `graphview.cpp:527`, `mainwindow.cpp` | Timestamp, store and log in the session layer. `GraphView` only plots. |
| A2 | `GraphView::addData()` stores imported data. `GraphDataModel::setAllData()` only emits a signal. | `graphview.cpp:446`, `graphdatamodel.cpp:578` | Store in the model, then notify the view. |
| A3 | `ScopeController` creates its own `AdapterPoll` and file handlers, so tests cannot inject a mock. | `scopecontroller.cpp:46` | Inject `AdapterPoll`, or an `AdapterHub` through its existing test constructor. |
| A4 | Import/export code opens dialogs and message boxes, which block tests. `GraphDataModel` also calls `Util::showError()`. | `datafilehandler.cpp`, `projectfilehandler.cpp`, `datafileexporter.cpp`, `projectfilejsonexporter.cpp`, `graphdatamodel.cpp:237` | Report errors by result or signal. Move file selection and dialogs to `dialogs/`. |
| A5 | Expression values are passed through static state in `QMuParser` (AR 1.2). | `qmuparser.h:56` | Pass the values to `evaluate()`. |
| A6 | `FileSelectionHelper` holds a static `GuiModel` pointer (AR 2.5). | `fileselectionhelper.h:42` | Pass the model or directory in. |
| A7 | Non-UI folders depend on UI folders: models include `customwidgets/centeredbox.h` for role constants, `importexport` includes a dialog. | `graphdatamodel.cpp:4`, `mbcregistermodel.cpp:3`, `datafilehandler.cpp:3` | Move the role constants to a neutral header. A4 solves the dialog. |
| A8 | `util/` depends on `models/` and `datahandling/`. | `expressionchecker.h`, `expressionstatus.cpp`, `scopelogging.cpp`, `fileselectionhelper.cpp`, `expressionreferences.h` | Move the expression classes to `datahandling/`. Keep `util/` free of upward includes. |
| A9 | All sources build into one library, so the build cannot enforce layering. | `src/CMakeLists.txt` | Split into core and UI libraries once A4, A7 and A8 are done. |
| A10 | `SettingsModel::deviceSettings()` returns a mutable pointer, so changes can bypass signals (AR 2.3). | `settingsmodel.cpp:169` | Return const access. Make `Device::name()` const. |
| A11 | `SettingsModel::adapterData()` inserts an entry when reading an unknown adapter. `ScopeController` has a workaround for this. | `settingsmodel.cpp:182` | Make the lookup const, without side effects. |
| A12 | The system clock is read directly in the poll, stats, plot and export code, so timing tests need real delays. | `adapterpoll.cpp`, `communicationstats.cpp`, `graphview.cpp`, `datafileexporter.cpp` | Inject a clock. |

### Behaviour

| ID | Issue | Where | Direction |
|---|---|---|---|
| B1 | **[DONE]** The log file is rewritten even when logging to file is off. Start, Clear, a colour change and graph list changes all trigger it. | `datafileexporter.cpp` | `rewriteDataFile()` only acts during a session with logging to file enabled. |
| B2 | **[DONE]** Opening a data file rewrites the configured log file with headers but no samples. If the opened file is that log, its data on disk is lost. | `datafilehandler.cpp`, `graphview.cpp:314`, `mainwindow.cpp:262` | Same fix as B1. |
| B3 | Start after loading a data file removes all signals, then fails because there are none. A test expects this. | `scopecontroller.cpp:130` | Disable Start in `DATA_LOADED`, or define what it should do. |
| B4 | `readData` has no timeout. An adapter that never answers stops logging without an error (MD F14). | `adapterclient.cpp:140`, `adapterpoll.cpp` | Add a timeout and mark its data points Invalid. |
| B5 | **[DONE]** The recent projects menu stays enabled during a session. Opening one replaces the signals and log settings and sets the state to `STOPPED`, while polling continues. It can also overwrite the log file configured in that project. | `guistatecontroller.cpp:66`, `mainwindow.cpp:599`, `projectfilehandler.cpp:74` | The menu is disabled while `STARTED`. Guards in the open functions themselves: see P1. |
| B6 | Help > Quick Start can load the demo data file during a session. That replaces the signals and sets the state to `DATA_LOADED`, which disables Stop while polling continues. | `mainwindow.cpp:433`, `scopecontroller.cpp:323` | Refuse in `ScopeController::openFile()` during a session, with an error message. |
| B7 | `MostRecentMenu` creates its actions without a parent, so they leak each time the menu is rebuilt. | `mostrecentmenu.cpp:24` | Pass the menu as parent. |

### Tests and documentation

| ID | Issue | Where | Direction |
|---|---|---|---|
| T1 | `ScopeController` has no tests for a successful start, incoming data or communication errors. | `tst_scopecontroller.cpp` | Add them after A3. |
| D1 | `CLAUDE.md` omits `controllers/` and `AdapterHub`. | `CLAUDE.md` | Update structure and architecture sections. |

## Potential

| ID | Concern | Where | To decide or check |
|---|---|---|---|
| P1 | `start()` and `openFile()` do not check for a running session. They rely on their callers. | `scopecontroller.cpp` | B5 was one UI path that got past them, B6 is another. Should `openFile()` and `openProjectFile()` refuse during a session? |
| P2 | Session state lives in both `GuiModel::guiState` and `AdapterPoll`'s poll state, and could diverge. | `guimodel.h`, `adapterpoll.h` | Should the session layer own the state? |
| P3 | `onRegisterDataReady()` relies on direct signal connections for its order (plot, legend, stats). | `scopecontroller.cpp` | Likely solved by A1. |
| P4 | One failing adapter stops the session for all adapters (MD F15). | `adapterhub.cpp`, `adapterpoll.cpp` | Intended policy, or continue with the others? |
| P5 | `ScopeController` exposes four of its collaborators through getters. | `scopecontroller.h` | Narrow the interface after A1 and A4. |
| P6 | Several classes take most of the models as raw pointers. | `ScopeController`, `DataFileHandler` | Would narrower dependencies simplify the tests? |
| P7 | Large files may combine responsibilities. | `adapterclient.cpp`, `graphview.cpp`, `graphdatamodel.cpp`, `expressionsdialog.cpp` | Review each before planning a split. |

## Suggested order

1. B1 and B2: they can destroy user data. [DONE]
2. A3 and T1: a safety net for the session layer.
3. A1 and A2: move data recording out of the view.
4. B4 and B6: read timeout, and no file loading during a session.
5. A4, A7 and A8, then A9: separate core from UI and let the build enforce it.
6. The rest, when working in the affected code.
