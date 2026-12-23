
#include "dialogs/mainwindow.h"
#include "ProtocolAdapter/adapterhub.h"
#include "communication/communicationstats.h"
#include "controllers/scopecontroller.h"
#include "customwidgets/markerinfo.h"
#include "customwidgets/mostrecentmenu.h"
#include "customwidgets/notesdock.h"
#include "customwidgets/overlaylabel.h"
#include "customwidgets/statusbar.h"
#include "dialogs/aboutdialog.h"
#include "dialogs/diagnosticdialog.h"
#include "dialogs/graphmenucontroller.h"
#include "dialogs/guistatecontroller.h"
#include "dialogs/importmbcdialog.h"
#include "dialogs/quickstartdialog.h"
#include "dialogs/screenshothandler.h"
#include "dialogs/settingsdialog.h"
#include "dialogs/signalsdialog.h"
#include "dialogs/ui_mainwindow.h"
#include "graphview/graphview.h"
#include "importexport/datafilehandler.h"
#include "importexport/projectfilehandler.h"
#include "models/communicationstatsmodel.h"
#include "models/dataparsermodel.h"
#include "models/diagnosticmodel.h"
#include "models/graphdatamodel.h"
#include "models/guimodel.h"
#include "models/notemodel.h"
#include "models/settingsmodel.h"
#include "util/scopelogging.h"
#include "util/updatenotify.h"
#include "util/util.h"
#include "util/versiondownloader.h"

#include <QActionGroup>
#include <QCoreApplication>
#include <QDateTime>
#include <QSettings>
#include <QTimer>
#include <QToolButton>

using GuiState = GuiModel::GuiState;

static const QString cHideQuickStartKey = QStringLiteral("general/hideQuickStart");
constexpr int cScreenshotFeedbackMs = 2000;

MainWindow::MainWindow(ScopeController* pScopeController,
                       GuiModel* pGuiModel,
                       SettingsModel* pSettingsModel,
                       GraphDataModel* pGraphDataModel,
                       CommunicationStatsModel* pCommunicationStatsModel,
                       NoteModel* pNoteModel,
                       DiagnosticModel* pDiagnosticModel,
                       DataParserModel* pDataParserModel,
                       QWidget* parent)
    : QMainWindow(parent),
      _pUi(new Ui::MainWindow),
      _pScopeController(pScopeController),
      _pGuiModel(pGuiModel),
      _pSettingsModel(pSettingsModel),
      _pGraphDataModel(pGraphDataModel),
      _pCommunicationStatsModel(pCommunicationStatsModel),
      _pNoteModel(pNoteModel),
      _pDiagnosticModel(pDiagnosticModel),
      _pDataParserModel(pDataParserModel)
{
    _pUi->setupUi(this);

    QApplication::setStyle(QStyleFactory::create("Fusion"));

    _pOverlayLabel = new OverlayLabel(tr("No signals configured — click Signals to add one"), _pUi->customPlot);

    _pDiagnosticDialog = new DiagnosticDialog(_pDiagnosticModel, this);

    _pNotesDock = new NotesDock(_pNoteModel, _pGuiModel, this);

    _pGraphView = new GraphView(_pGuiModel, _pSettingsModel, _pGraphDataModel, _pCommunicationStatsModel, _pNoteModel,
                                _pUi->customPlot, this);

    _pLegend = _pUi->legend;
    _pLegend->setModels(_pGuiModel, _pGraphDataModel);
    _pLegend->setGraphview(_pGraphView);

    _pStatusBar = new StatusBar(_pGuiModel, _pCommunicationStatsModel, this);
    setStatusBar(_pStatusBar);

    _pMarkerInfo = _pUi->markerInfo;
    _pMarkerInfo->setModel(_pGuiModel, _pGraphDataModel);

    _pUi->scaleOptions->setModels(_pGuiModel);

    _pScreenshotHandler = new ScreenshotHandler(this);
    setupMenuActions();
    setupScreenshotMenu();
    setupScreenshotFeedback();
    setupConnections();

    const GuiStateActions guiStateActions{
        .pStart = _pUi->actionStart,
        .pStop = _pUi->actionStop,
        .pSettings = _pUi->actionSettings,
        .pSignals = _pUi->actionSignals,
        .pOpenDataFile = _pUi->actionOpenDataFile,
        .pImportFromMbcFile = _pUi->actionImportFromMbcFile,
        .pOpenProjectFile = _pUi->actionOpenProjectFile,
        .pRecentProjects = _pUi->menuMostRecentProject->menuAction(),
        .pSaveDataFile = _pUi->actionSaveDataFile,
        .pExportImage = _pUi->actionExportImage,
        .pSaveProjectFileAs = _pUi->actionSaveProjectFileAs,
        .pSaveProjectFile = _pUi->actionSaveProjectFile,
        .pReloadProjectFile = _pUi->actionReloadProjectFile,
        .pClearData = _pUi->actionClearData,
    };
    _pGuiStateController =
      new GuiStateController(_pGuiModel, _pSettingsModel, _pDataParserModel, guiStateActions, this);

    _pGraphMenuController = new GraphMenuController(_pGraphDataModel, _pUi->menuShowHide, _pOverlayLabel, this);
    connect(_pGraphMenuController, &GraphMenuController::activeGraphsChanged, this,
            &MainWindow::handleActiveGraphsChanged);

    this->setAcceptDrops(true);

    /* Trigger update check */
    _pUi->actionUpdateAvailable->setVisible(false);
    auto* pVersionDownloader = new VersionDownloader(this);
    _pUpdateNotify = new UpdateNotify(pVersionDownloader, Util::currentVersion(), this);
    connect(_pUpdateNotify, &UpdateNotify::updateCheckResult, this, &MainWindow::showVersionUpdate);

#ifndef DEBUG
    /* Don't check for updates in debug mode */
    _pUpdateNotify->checkForUpdate();
#endif

    // Default to full auto scaling
    setAxisToAuto();

    _pGraphMenuController->handleGraphsCountChanged();

#ifndef DEBUG
    /* Don't show the quick start dialog in debug builds */
    /* Defer until after the main window is shown, avoids a modal dialog blocking constructor completion */
    QTimer::singleShot(0, this, &MainWindow::showQuickStartIfNeeded);
#endif

#if 0
    //Debugging
    _pGraphDataModel->add();
    _pGraphDataModel->setExpression(0, "${40001}");
    _pGraphDataModel->setLabel(0, "Data xx");

    _pGraphDataModel->add();
    _pGraphDataModel->setExpression(1, "${40003}");
    _pGraphDataModel->setLabel(1, "Data 02");

    //_pGraphDataModel->setActive(2, false);

#endif
}

MainWindow::~MainWindow()
{
    delete _pUi;
}

/*!
 * \brief Wire up menu actions, the right-click context menu and the recent-projects menu
 */
void MainWindow::setupMenuActions()
{
    connect(_pUi->actionStart, &QAction::triggered, _pScopeController, &ScopeController::start);
    connect(_pUi->actionStop, &QAction::triggered, _pScopeController, &ScopeController::stop);
    connect(_pUi->actionDiagnostic, &QAction::triggered, this, &MainWindow::showDiagnostic);
    connect(_pUi->actionManageNotes, &QAction::triggered, this, &MainWindow::showNotesDialog);
    connect(_pUi->actionExit, &QAction::triggered, this, &MainWindow::exitApplication);
    connect(_pUi->actionSaveDataFile, &QAction::triggered, _pScopeController->dataFileHandler(),
            &DataFileHandler::selectDataExportFile);
    connect(_pUi->actionOpenProjectFile, &QAction::triggered, _pScopeController->projectFileHandler(),
            &ProjectFileHandler::selectProjectOpenFile);
    connect(_pUi->actionReloadProjectFile, &QAction::triggered, _pScopeController->projectFileHandler(),
            &ProjectFileHandler::reloadProjectFile);
    connect(_pUi->actionOpenDataFile, &QAction::triggered, _pScopeController->dataFileHandler(),
            &DataFileHandler::selectDataImportFile);
    connect(_pUi->actionImportFromMbcFile, &QAction::triggered, this, &MainWindow::showMbcImportDialog);
    connect(_pUi->actionExportImage, &QAction::triggered, this, &MainWindow::captureScreenshot);
    connect(_pUi->actionSaveProjectFileAs, &QAction::triggered, _pScopeController->projectFileHandler(),
            &ProjectFileHandler::selectProjectSaveFile);
    connect(_pUi->actionSaveProjectFile, &QAction::triggered, _pScopeController->projectFileHandler(),
            &ProjectFileHandler::saveProjectFile);
    connect(_pUi->actionAbout, &QAction::triggered, this, &MainWindow::showAbout);
    connect(_pUi->actionQuickStart, &QAction::triggered, this, &MainWindow::showQuickStartDialog);
    connect(_pUi->actionOnlineDocumentation, &QAction::triggered, this, &MainWindow::openOnlineDoc);
    connect(_pUi->actionUpdateAvailable, &QAction::triggered, this, &MainWindow::openUpdateUrl);
    connect(_pUi->actionHighlightSamplePoints, &QAction::toggled, _pGuiModel, &GuiModel::setHighlightSamples);
    connect(_pUi->actionClearData, &QAction::triggered, _pScopeController, &ScopeController::clear);
    connect(_pUi->actionToggleMarkers, &QAction::triggered, this, &MainWindow::toggleMarkersState);
    connect(_pUi->actionSettings, &QAction::triggered, this, &MainWindow::showSettingsDialog);
    connect(_pUi->actionSignals, &QAction::triggered, this, &MainWindow::handleShowSignalsDialog);
    connect(_pUi->actionAddNote, &QAction::triggered, this, &MainWindow::addNoteToGraph);
    connect(_pUi->actionZoom, &QAction::triggered, this,
            &MainWindow::toggleZoom); /* Only called on GUI click, not on setChecked */

    // Compose rightclick menu
    _menuRightClick.addMenu(_pUi->menuShowHide);
    _menuRightClick.addSeparator();
    _menuRightClick.addAction(_pUi->actionHighlightSamplePoints);
    _menuRightClick.addAction(_pUi->actionClearData);
    _menuRightClick.addAction(_pUi->actionToggleMarkers);
    _menuRightClick.addSeparator();
    _menuRightClick.addAction(_pUi->actionAddNote);
    _menuRightClick.addAction(_pUi->actionManageNotes);

    _pMostRecentMenu = new MostRecentMenu(_pUi->menuMostRecentProject, &_recentFileModule);
    connect(_pMostRecentMenu, &MostRecentMenu::openRecentProject, this, &MainWindow::handleOpenRecentProject);
}

/*!
 * \brief Wire up model-to-view/controller signals and window-level event connections
 */
void MainWindow::setupConnections()
{
    connect(_pScopeController, &ScopeController::dataProcessed, this, &MainWindow::handleDataProcessed);
    connect(_pScopeController, &ScopeController::dataCleared, this, &MainWindow::handleDataCleared);
    connect(_pScopeController, &ScopeController::errorOccurred, this, &MainWindow::handleScopeError);
    connect(_pScopeController, &ScopeController::mbcImportRequested, this, &MainWindow::showMbcImportDialog);

    connect(_pGuiModel, &GuiModel::highlightSamplesChanged, this, &MainWindow::updateHighlightSampleMenu);
    connect(_pGuiModel, &GuiModel::highlightSamplesChanged, _pGraphView, &GraphView::enableSamplePoints);
    connect(_pGuiModel, &GuiModel::cursorValuesChanged, _pGraphView, &GraphView::updateTooltip);
    connect(_pGuiModel, &GuiModel::cursorValuesChanged, _pLegend, &Legend::updateDataInLegend);

    connect(_pGuiModel, &GuiModel::windowTitleChanged, this, &MainWindow::updateWindowTitle);
    connect(_pGuiModel, &GuiModel::projectFilePathChanged, this, &MainWindow::handleProjectFilePathChanged);
    connect(_pGuiModel, &GuiModel::xAxisScalingChanged, _pGraphView, &GraphView::rescalePlot);
    connect(_pGuiModel, &GuiModel::xAxisSlidingIntervalChanged, _pGraphView, &GraphView::rescalePlot);
    connect(_pGuiModel, &GuiModel::yAxisScalingChanged, _pGraphView, &GraphView::rescalePlot);
    connect(_pGuiModel, &GuiModel::y2AxisScalingChanged, _pGraphView, &GraphView::rescalePlot);
    connect(_pGuiModel, &GuiModel::yAxisMinMaxchanged, _pGraphView, &GraphView::rescalePlot);
    connect(_pGuiModel, &GuiModel::y2AxisMinMaxchanged, _pGraphView, &GraphView::rescalePlot);
    connect(_pGuiModel, &GuiModel::markerStateChanged, this, &MainWindow::updateMarkerDockVisibility);
    connect(_pGuiModel, &GuiModel::zoomStateChanged, this, &MainWindow::handleZoomStateChanged);

    connect(_pGraphDataModel, &GraphDataModel::visibilityChanged, _pGraphView, &GraphView::handleGraphVisibilityChange);

    connect(_pGraphDataModel, &GraphDataModel::graphsAddData, _pGraphView, &GraphView::addData);
    connect(_pGraphDataModel, &GraphDataModel::graphsAddData, this, &MainWindow::setAxisToAuto);

    connect(_pGraphDataModel, &GraphDataModel::activeChanged, _pGraphView, &GraphView::updateGraphs);

    connect(_pGraphDataModel, &GraphDataModel::colorChanged, _pGraphView, &GraphView::changeGraphColor);

    connect(_pGraphDataModel, &GraphDataModel::valueAxisChanged, _pGraphView, &GraphView::changeGraphAxis);
    connect(_pGraphDataModel, &GraphDataModel::selectedGraphChanged, _pGraphView, &GraphView::changeSelectedGraph);

    connect(_pGraphDataModel, &GraphDataModel::added, _pGraphView, &GraphView::updateGraphs);

    connect(_pGraphDataModel, &GraphDataModel::moved, _pGraphView, &GraphView::updateGraphs);

    connect(_pGraphDataModel, &GraphDataModel::removed, _pGraphView, &GraphView::updateGraphs);

    connect(_pGraphDataModel, &GraphDataModel::expressionChanged, _pGraphView, &GraphView::clearGraph);

    connect(_pGraphView, &GraphView::afterGraphUpdate, _pScopeController->dataFileHandler(),
            &DataFileHandler::rewriteDataFile);

    connect(_pGraphView, &GraphView::cursorValueUpdate, _pLegend, &Legend::updateDataInLegend);
    connect(_pGraphView, &GraphView::dataAddedToPlot, _pScopeController->dataFileHandler(),
            &DataFileHandler::exportDataLine);
    connect(_pGraphView, &GraphView::dataAddedToPlot, _pScopeController->communicationStats(),
            &CommunicationStats::updateTimingInfo);

    connect(_pStatusBar, &StatusBar::openDiagnostics, this, &MainWindow::showDiagnostic);

    connect(_pUi->scaleOptionsDock, &QDockWidget::topLevelChanged, this, &MainWindow::scaleWidgetUndocked);
    connect(_pUi->legendDock, &QDockWidget::topLevelChanged, this, &MainWindow::legendWidgetUndocked);

    _pUi->customPlot->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(_pUi->customPlot, &QWidget::customContextMenuRequested, this, &MainWindow::showContextMenu);

    connect(dynamic_cast<QApplication*>(QApplication::instance()), &QApplication::focusChanged, this,
            &MainWindow::appFocusChanged);
}

void MainWindow::keyPressEvent(QKeyEvent* event)
{
    if (event->modifiers() & Qt::ControlModifier)
    {
        _pGuiModel->setCursorValues(true);
    }

    QMainWindow::keyPressEvent(event);
}

void MainWindow::keyReleaseEvent(QKeyEvent* event)
{
    if (!(event->modifiers() & Qt::ControlModifier))
    {
        _pGuiModel->setCursorValues(false);
    }

    QMainWindow::keyReleaseEvent(event);
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    if ((_pGuiModel->guiState() == GuiState::DATA_LOADED) && (_pNoteModel->isNotesDataUpdated()))
    {
        QMessageBox::StandardButton resBtn = QMessageBox::question(
          this, windowTitle(),
          tr("The notes are changed.\nDo you want discard the changes or update (save) the data file?\n"),
          QMessageBox::Cancel | QMessageBox::Discard | QMessageBox::Save, QMessageBox::Cancel);
        if (resBtn == QMessageBox::Cancel)
        {
            event->ignore();
        }
        else if (resBtn == QMessageBox::Discard)
        {
            event->accept();
        }
        else if (resBtn == QMessageBox::Save)
        {
            if (_pScopeController->dataFileHandler()->updateNoteLines())
            {
                event->accept();
            }
            else
            {
                event->ignore();
            }
        }
    }
    else
    {
        event->accept();
    }
}

void MainWindow::exitApplication()
{
    QApplication::quit();
}

void MainWindow::captureScreenshot()
{
    _pScreenshotHandler->capture(this, _pUi->legendDock->isFloating());
}

//! \brief Briefly show a confirmation icon on the screenshot button.
void MainWindow::showScreenshotCopied()
{
    _pUi->actionExportImage->setIcon(_screenshotCopiedIcon);
    _pScreenshotFeedbackTimer->start();
}

//! \brief Restore the default screenshot button icon.
void MainWindow::restoreScreenshotIcon()
{
    _pUi->actionExportImage->setIcon(_screenshotDefaultIcon);
}

void MainWindow::setupScreenshotFeedback()
{
    _screenshotDefaultIcon = _pUi->actionExportImage->icon();
    _screenshotCopiedIcon = QIcon(":/menu_icon/icons/clipboard-check.svg");

    _pScreenshotFeedbackTimer = new QTimer(this);
    _pScreenshotFeedbackTimer->setSingleShot(true);
    _pScreenshotFeedbackTimer->setInterval(cScreenshotFeedbackMs);
    connect(_pScreenshotFeedbackTimer, &QTimer::timeout, this, &MainWindow::restoreScreenshotIcon);
    connect(_pScreenshotHandler, &ScreenshotHandler::copiedToClipboard, this, &MainWindow::showScreenshotCopied);
}

void MainWindow::setupScreenshotMenu()
{
    auto* pModeGroup = new QActionGroup(this);

    auto* pFileAction = new QAction(tr("Save to file..."), pModeGroup);
    pFileAction->setCheckable(true);

    auto* pClipboardAction = new QAction(tr("Copy to clipboard"), pModeGroup);
    pClipboardAction->setCheckable(true);

    auto* pRememberAction = new QAction(tr("Remember last selection"), this);
    pRememberAction->setCheckable(true);

    const bool bClipboard = (_pScreenshotHandler->outputMode() == ScreenshotHandler::OutputMode::Clipboard);
    pFileAction->setChecked(!bClipboard);
    pClipboardAction->setChecked(bClipboard);
    pRememberAction->setChecked(_pScreenshotHandler->rememberMode());

    connect(pFileAction, &QAction::triggered, this,
            [this]() { _pScreenshotHandler->setOutputMode(ScreenshotHandler::OutputMode::File); });
    connect(pClipboardAction, &QAction::triggered, this,
            [this]() { _pScreenshotHandler->setOutputMode(ScreenshotHandler::OutputMode::Clipboard); });
    connect(pRememberAction, &QAction::toggled, _pScreenshotHandler, &ScreenshotHandler::setRememberMode);

    auto* pMenu = new QMenu(this);
    pMenu->addAction(pFileAction);
    pMenu->addAction(pClipboardAction);
    pMenu->addSeparator();
    pMenu->addAction(pRememberAction);

    auto* pButton = qobject_cast<QToolButton*>(_pUi->toolBar->widgetForAction(_pUi->actionExportImage));
    if (pButton != nullptr)
    {
        pButton->setMenu(pMenu);
        pButton->setPopupMode(QToolButton::MenuButtonPopup);
    }
}

void MainWindow::showAbout()
{
    AboutDialog aboutDialog(_pUpdateNotify, _pSettingsModel, _pScopeController->adapterHub(), this);

    aboutDialog.exec();
}

void MainWindow::showQuickStartDialog()
{
    QSettings settings;

    QuickStartDialog dialog(this);
    dialog.setDontShowAgain(settings.value(cHideQuickStartKey, false).toBool());
    connect(&dialog, &QuickStartDialog::showDocsRequested, this, &MainWindow::openOnlineDoc);
    connect(&dialog, &QuickStartDialog::loadDemoRequested, this, &MainWindow::handleLoadDemoRequested);
    _demoFileToLoad.clear();
    dialog.exec();

    settings.setValue(cHideQuickStartKey, dialog.dontShowAgain());
    settings.sync();

    if (!_demoFileToLoad.isEmpty())
    {
        _pScopeController->openFile(_demoFileToLoad);
        _demoFileToLoad.clear();
    }
}

//! \brief Close the quick start dialog and queue the demo file for loading, or show an error if it is missing.
void MainWindow::handleLoadDemoRequested()
{
    const QString demoFile = Util::findDemoFile(QCoreApplication::applicationDirPath());
    if (demoFile.isEmpty())
    {
        Util::showError(
          tr("Demo file not found in the installation folder: %1").arg(QCoreApplication::applicationDirPath()));
        return;
    }

    _demoFileToLoad = demoFile;
    auto* pDialog = qobject_cast<QDialog*>(sender());
    if (pDialog != nullptr)
    {
        pDialog->accept();
    }
}

void MainWindow::showQuickStartIfNeeded()
{
    QSettings settings;
    if (!settings.value(cHideQuickStartKey, false).toBool())
    {
        showQuickStartDialog();
    }
}

void MainWindow::openOnlineDoc()
{
    QDesktopServices::openUrl(QUrl("https://modbusscope.readthedocs.io/en/stable"));
}

void MainWindow::openUpdateUrl()
{
    if (_pUpdateNotify->link().isValid())
    {
        QDesktopServices::openUrl(_pUpdateNotify->link());
    }
}

void MainWindow::showSettingsDialog()
{
    SettingsDialog dialog(_pSettingsModel);
    dialog.exec();
}

void MainWindow::handleShowSignalsDialog(bool checked)
{
    Q_UNUSED(checked);
    showSignalsDialog();
}

void MainWindow::setAxisToAuto()
{
    _pGuiModel->setxAxisScale(AxisMode::SCALE_AUTO);
    _pGuiModel->setyAxisScale(AxisMode::SCALE_AUTO);
    _pGuiModel->sety2AxisScale(AxisMode::SCALE_AUTO);
}

void MainWindow::showSignalsDialog()
{
    if (_pGuiModel->guiState() == GuiState::DATA_LOADED)
    {
        QMessageBox::StandardButton reply;
        reply = QMessageBox::question(
          this, "Clear data?",
          "An imported data file is loaded. Do you want to clear the data and start adding signals for a new log?",
          QMessageBox::Yes | QMessageBox::No);
        if (reply != QMessageBox::Yes)
        {
            return;
        }

        _pGraphDataModel->clear();
        _pNoteModel->clear();

        _pGuiModel->setGuiState(GuiState::INIT);
    }

    AdapterHub* pAdapterHub = _pScopeController->adapterHub();
    if (pAdapterHub->adapterIds().isEmpty())
    {
        qCWarning(scopeComm) << "MainWindow: no adapters available — cannot open signals dialog";
        return;
    }
    SignalsDialog signalsDialog(_pGraphDataModel, _pSettingsModel, pAdapterHub, this);
    signalsDialog.exec();
}

void MainWindow::addNoteToGraph()
{
    bool ok;
    QString text = QInputDialog::getText(this, tr("Add note"), tr("Note text:"), QLineEdit::Normal, "", &ok);
    if (ok)
    {
        Note newNote(text, _lastRightClickPos);
        _pNoteModel->add(newNote);
    }
}

void MainWindow::toggleZoom(bool checked)
{
    /*
    Handler of triggered signal => only called when user clicks zoom button,
    Not when setChecked function is called
    */
    if (_pGraphDataModel->size() > 0)
    {
        if (checked)
        {
            /* Activate */
            _pGuiModel->setZoomState(GuiModel::ZOOM_TRIGGERED);
        }
        else
        {
            /* Deactivate */
            _pGuiModel->setZoomState(GuiModel::ZOOM_IDLE);
        }
    }
    else
    {
        _pGuiModel->setZoomState(GuiModel::ZOOM_IDLE);
        _pUi->actionZoom->setChecked(false);
    }
}

void MainWindow::showDiagnostic()
{
    _pDiagnosticDialog->show();
}

void MainWindow::showNotesDialog()
{
    _pNotesDock->show();
}

void MainWindow::showMbcImportDialog()
{
    ImportMbcDialog importMbcDialog(_pGuiModel, _pGraphDataModel, this);

    importMbcDialog.exec();
}

void MainWindow::toggleMarkersState()
{
    if (_pGuiModel->markerState())
    {
        /* One or more markers are visible, hide them */
        _pGuiModel->clearMarkersState();
    }
    else
    {
        /* No markers are visible, show them */
        if (_pGraphDataModel->size() > 0)
        {
            _pGraphView->showMarkers();
        }
    }
}

void MainWindow::handleOpenRecentProject(QString projectFile)
{
    _pScopeController->projectFileHandler()->openProjectFile(projectFile);
}

void MainWindow::updateHighlightSampleMenu()
{
    /* set menu to checked */
    _pUi->actionHighlightSamplePoints->setChecked(_pGuiModel->highlightSamples());
}

void MainWindow::handleZoomStateChanged()
{
    if (_pGuiModel->zoomState() == GuiModel::ZOOM_IDLE)
    {
        _pUi->actionZoom->setChecked(false);
    }
    else
    {
        _pUi->actionZoom->setChecked(true);
    }
}

void MainWindow::handleActiveGraphsChanged(bool bActiveGraphs)
{
    _pUi->actionZoom->setEnabled(bActiveGraphs);
    _pUi->actionToggleMarkers->setEnabled(bActiveGraphs);
}

void MainWindow::updateWindowTitle()
{
    setWindowTitle(_pGuiModel->windowTitle());
}

void MainWindow::handleProjectFilePathChanged()
{
    if (!_pGuiModel->projectFilePath().isEmpty())
    {
        _recentFileModule.updateRecentProjectFiles(_pGuiModel->projectFilePath());
    }
}

void MainWindow::updateMarkerDockVisibility()
{
    if (_pGuiModel->markerState())
    {
        splitDockWidget(_pUi->legendDock, _pUi->markerInfoDock, Qt::Vertical);
    }

    _pUi->markerInfoDock->setVisible(_pGuiModel->markerState());
}

void MainWindow::scaleWidgetUndocked(bool bFloat)
{
    if (bFloat)
    {
        _pUi->scaleOptionsDock->adjustSize();
    }
}

void MainWindow::legendWidgetUndocked(bool bFloat)
{
    if (bFloat)
    {
        // TODO: fix scaling to minimum
        //_pUi->legendDock->adjustSize();
    }
}

void MainWindow::showContextMenu(const QPoint& pos)
{
    /* Don't show context menu when control key is pressed */
    if (!(QApplication::keyboardModifiers() & Qt::ControlModifier))
    {
        _lastRightClickPos = _pGraphView->pixelToPointF(pos);
        _menuRightClick.popup(_pUi->customPlot->mapToGlobal(pos));
    }
}

void MainWindow::dragEnterEvent(QDragEnterEvent* e)
{
    if (e->mimeData()->hasUrls())
    {
        e->acceptProposedAction();
    }
}

void MainWindow::dropEvent(QDropEvent* e)
{
    if (!_pScopeController->isPolling())
    {
        const QList<QUrl> urls = e->mimeData()->urls();
        if (urls.isEmpty())
        {
            return;
        }
        _pScopeController->openFile(urls.constLast().toLocalFile());
    }
}

void MainWindow::appFocusChanged(QWidget* old, QWidget* now)
{
    Q_UNUSED(now);
    if (old != nullptr)
    {
        _pGuiModel->setCursorValues(false);
    }
}

void MainWindow::handleDataProcessed(const ResultDoubleList& results)
{
    _pGraphView->plotResults(results);
    _pLegend->addLastReceivedDataToLegend(results);
}

void MainWindow::handleDataCleared()
{
    _pGraphView->clearResults();
    _pLegend->clearLegendData();
}

void MainWindow::handleScopeError(QString message)
{
    Util::showError(message);
}

void MainWindow::showVersionUpdate(UpdateNotify::UpdateState result)
{
    if (result == UpdateNotify::VERSION_LATEST)
    {
        _pUi->actionUpdateAvailable->setVisible(false);
    }
    else
    {
        QString strUpdate = QString("v%1 available...").arg(_pUpdateNotify->version());

        _pUi->menuHelp->setIcon(_pUi->actionUpdateAvailable->icon());

        _pUi->actionUpdateAvailable->setText(strUpdate);
        _pUi->actionUpdateAvailable->setVisible(true);
    }
}
