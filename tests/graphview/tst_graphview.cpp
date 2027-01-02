#include "tst_graphview.h"

#include "graphview/graphview.h"
#include "graphview/scopeplot.h"
#include "models/communicationstatsmodel.h"
#include "models/graphdata.h"
#include "models/graphdatamodel.h"
#include "models/guimodel.h"
#include "models/notemodel.h"
#include "models/settingsmodel.h"
#include "util/graphindex.h"

#include <QDateTime>
#include <QSignalSpy>
#include <QTest>
#include <QWidget>

static DataQuality::Quality quality(DataQuality::State state, DataQuality::Flags flags = DataQuality::Flag::NoFlags)
{
    return DataQuality::Quality{ state, flags };
}

void TestGraphView::init()
{
    _pHost = new QWidget();
    _pPlot = new ScopePlot(_pHost);

    _pGuiModel = new GuiModel(this);
    _pSettingsModel = new SettingsModel(this);
    _pGraphDataModel = new GraphDataModel(this);
    _pCommunicationStatsModel = new CommunicationStatsModel(this);
    _pNoteModel = new NoteModel(this);

    _pGraphView = new GraphView(_pGuiModel, _pSettingsModel, _pGraphDataModel, _pCommunicationStatsModel, _pNoteModel,
                                _pPlot, this);
}

void TestGraphView::cleanup()
{
    delete _pGraphView;
    _pGraphView = nullptr;

    delete _pNoteModel;
    _pNoteModel = nullptr;
    delete _pCommunicationStatsModel;
    _pCommunicationStatsModel = nullptr;
    delete _pGraphDataModel;
    _pGraphDataModel = nullptr;
    delete _pSettingsModel;
    _pSettingsModel = nullptr;
    delete _pGuiModel;
    _pGuiModel = nullptr;

    delete _pHost;
    _pHost = nullptr;
    _pPlot = nullptr;
}

/*!
 * Reproduces a bug where clearGraph(), on its "keep timestamps, zero values" path (taken whenever
 * more than one graph is active), zeroed a sample's value but left its data quality untouched.
 * A sample that used to be Invalid/Degraded therefore kept reporting that stale quality after the
 * graph was cleared, even though its value is now a meaningless placeholder rather than a real
 * reading. The fix resets quality to NoValue alongside the value, matching the padding samples
 * GraphView::updateGraphs() already creates for the same "no measurement for this timestamp" case.
 */
void TestGraphView::clearGraphWithMultipleActiveGraphsResetsQualityToNoValue()
{
    _pGraphDataModel->add();
    _pGraphDataModel->add();
    _pGraphView->updateGraphs();

    const GraphIdx graphIdx(0);
    _pGraphDataModel->mutableDataSeries(graphIdx)->add(100.0, 42.0, quality(DataQuality::State::Invalid));

    _pGraphView->clearGraph(graphIdx);

    const QSharedPointer<const GraphDataSeries> pSeries = _pGraphDataModel->dataSeries(graphIdx);
    QCOMPARE(pSeries->size(), 1);

    const GraphSample& sample = *pSeries->constBegin();
    QCOMPARE(sample.value, 0.0);
    QCOMPARE(sample.quality.state, DataQuality::State::NoValue);
}

void TestGraphView::qualityMarkersBucketSamplesByState()
{
    _pGraphDataModel->add();

    const GraphIdx graphIdx(0);
    QSharedPointer<GraphDataSeries> pSeries = _pGraphDataModel->mutableDataSeries(graphIdx);
    pSeries->add(1.0, 10.0, quality(DataQuality::State::Good));
    pSeries->add(2.0, 20.0, quality(DataQuality::State::Degraded, DataQuality::Flag::Overflow));
    pSeries->add(3.0, 30.0, quality(DataQuality::State::Invalid));
    pSeries->add(4.0, 40.0, quality(DataQuality::State::NoValue));
    pSeries->add(5.0, 50.0, quality(DataQuality::State::Invalid));

    _pGraphView->updateGraphs();

    /* The overlays must not be QCPGraphs: the whole plot code addresses graph(i) positionally
       and assumes exactly one graph per active signal. */
    QCOMPARE(_pPlot->graphCount(), 1);
    QCOMPARE(markerCurves().size(), 3);

    QCOMPARE(markerCount(QCPScatterStyle::ssTriangle), 1);
    QCOMPARE(markerCount(QCPScatterStyle::ssCustom), 2);
    QCOMPARE(markerCount(QCPScatterStyle::ssSquare), 1);

    /* Markers carry the coordinates of the sample they mark */
    const QCPCurve* pInvalidCurve = markerCurve(QCPScatterStyle::ssCustom);
    QVERIFY(pInvalidCurve != nullptr);
    QCOMPARE(pInvalidCurve->data()->constBegin()->key, 3.0);
    QCOMPARE(pInvalidCurve->data()->constBegin()->value, 30.0);
}

void TestGraphView::qualityMarkersShowPaddedSamplesAsNoValue()
{
    _pGraphDataModel->add();
    _pGraphDataModel->add();

    _pGraphDataModel->mutableDataSeries(GraphIdx(0))->add(1.0, 10.0, quality(DataQuality::State::Good));
    _pGraphDataModel->mutableDataSeries(GraphIdx(0))->add(2.0, 20.0, quality(DataQuality::State::Good));

    /* The second graph has no samples, so updateGraphs() pads it to match the first one */
    _pGraphView->updateGraphs();

    QCOMPARE(markerCurves().size(), 6);
    QCOMPARE(markerCount(QCPScatterStyle::ssSquare), 2);
}

void TestGraphView::qualityMarkersAppendLiveSample()
{
    _pGraphDataModel->add();
    _pGraphView->updateGraphs();

    QCOMPARE(markerCount(QCPScatterStyle::ssCustom), 0);

    ResultDoubleList resultList;
    resultList.append(ResultDouble(0.0, DataQuality::State::Invalid));
    _pGraphView->plotResults(resultList);

    QCOMPARE(markerCount(QCPScatterStyle::ssCustom), 1);
    QCOMPARE(markerCount(QCPScatterStyle::ssTriangle), 0);
}

void TestGraphView::qualityMarkersFollowGraphVisibility()
{
    _pGraphDataModel->add();
    _pGraphDataModel->mutableDataSeries(GraphIdx(0))->add(1.0, 10.0, quality(DataQuality::State::Invalid));
    _pGraphView->updateGraphs();

    QVERIFY(markerCurve(QCPScatterStyle::ssCustom) != nullptr);
    QVERIFY(markerCurve(QCPScatterStyle::ssCustom)->visible());

    _pGraphDataModel->setVisible(GraphIdx(0), false);
    _pGraphView->handleGraphVisibilityChange(GraphIdx(0));

    QVERIFY(!markerCurve(QCPScatterStyle::ssCustom)->visible());
}

void TestGraphView::plotResultsHoldsLastValueWhenInvalid()
{
    _pGraphDataModel->add();
    _pGraphView->updateGraphs();

    plotResult(ResultDouble(5.0, DataQuality::State::Good));
    plotResult(ResultDouble(0.0, DataQuality::State::Invalid));

    QCOMPARE(seriesValues(), QList<double>() << 5.0 << 5.0);

    const QSharedPointer<const GraphDataSeries> pSeries = _pGraphDataModel->dataSeries(GraphIdx(0));
    QCOMPARE((pSeries->constEnd() - 1)->quality.state, DataQuality::State::Invalid);

    /* The marker sits on the held value */
    const QCPCurve* pInvalidCurve = markerCurve(QCPScatterStyle::ssCustom);
    QVERIFY(pInvalidCurve != nullptr);
    QCOMPARE(pInvalidCurve->data()->constBegin()->value, 5.0);

    /* The plotted graph holds the value as well */
    QCOMPARE((_pPlot->graph(0)->data()->constEnd() - 1)->value, 5.0);
}

void TestGraphView::plotResultsHoldsLastValueOverConsecutiveInvalid()
{
    _pGraphDataModel->add();
    _pGraphView->updateGraphs();

    plotResult(ResultDouble(5.0, DataQuality::State::Good));
    plotResult(ResultDouble(0.0, DataQuality::State::Invalid));
    plotResult(ResultDouble(0.0, DataQuality::State::Invalid));
    plotResult(ResultDouble(7.0, DataQuality::State::Good));

    QCOMPARE(seriesValues(), QList<double>() << 5.0 << 5.0 << 5.0 << 7.0);
}

void TestGraphView::plotResultsHoldsLastValueWhenNoValue()
{
    _pGraphDataModel->add();
    _pGraphView->updateGraphs();

    plotResult(ResultDouble(5.0, DataQuality::State::Degraded));
    plotResult(ResultDouble(0.0, DataQuality::State::NoValue));

    QCOMPARE(seriesValues(), QList<double>() << 5.0 << 5.0);
}

void TestGraphView::plotResultsUsesZeroWhenNoPreviousValue()
{
    _pGraphDataModel->add();
    _pGraphView->updateGraphs();

    plotResult(ResultDouble(0.0, DataQuality::State::Invalid));

    QCOMPARE(seriesValues(), QList<double>() << 0.0);
}

void TestGraphView::plotResultsEmitsHeldValue()
{
    _pGraphDataModel->add();
    _pGraphView->updateGraphs();

    QSignalSpy spyDataAdded(_pGraphView, &GraphView::dataAddedToPlot);

    plotResult(ResultDouble(5.0, DataQuality::State::Good));
    plotResult(ResultDouble(0.0, DataQuality::State::Invalid));

    QCOMPARE(spyDataAdded.count(), 2);

    const QList<QVariant> arguments = spyDataAdded.last();
    QCOMPARE(arguments.at(1).value<QList<double> >(), QList<double>() << 5.0);

    const QList<DataQuality::Quality> qualities = arguments.at(2).value<QList<DataQuality::Quality> >();
    QCOMPARE(qualities.size(), 1);
    QCOMPARE(qualities.first().state, DataQuality::State::Invalid);
}

/*!
 * Reproduces a bug where the point on the axis was only updated when an axis range changed, so it did not
 * follow new samples as long as the graph did not fill the time range.
 */
void TestGraphView::axisIndicatorFollowsLastValueOnSecondaryAxis()
{
    addSignalOnSecondaryAxis();
    _pGraphView->updateGraphs();

    /* All samples are in view and no axis range changes */
    _pPlot->xAxis->setRange(0, 2.0 * static_cast<double>(QDateTime::currentMSecsSinceEpoch()));

    const QCPItemTracer* pIndicator = axisIndicator();
    QVERIFY(pIndicator != nullptr);
    QVERIFY(!pIndicator->visible());

    plotResult(ResultDouble(5.0, DataQuality::State::Good));
    QVERIFY(pIndicator->visible());
    QCOMPARE(pIndicator->position->value(), 5.0);

    plotResult(ResultDouble(7.0, DataQuality::State::Good));
    QVERIFY(pIndicator->visible());
    QCOMPARE(pIndicator->position->value(), 7.0);
}

void TestGraphView::axisIndicatorShowsRightEdgeValueInHistory()
{
    addSignalOnSecondaryAxis();

    const QSharedPointer<GraphDataSeries> pSeries = _pGraphDataModel->mutableDataSeries(GraphIdx(0));
    pSeries->add(0.0, 10.0, quality(DataQuality::State::Good));
    pSeries->add(100.0, 20.0, quality(DataQuality::State::Good));
    pSeries->add(200.0, 30.0, quality(DataQuality::State::Good));
    _pGraphView->updateGraphs();

    _pPlot->xAxis->setRange(0, 100);

    const QCPItemTracer* pIndicator = axisIndicator();
    QVERIFY(pIndicator != nullptr);
    QCOMPARE(pIndicator->position->value(), 20.0);

    plotResult(ResultDouble(40.0, DataQuality::State::Good));
    QCOMPARE(pIndicator->position->value(), 20.0);
}

void TestGraphView::axisIndicatorHiddenAfterClear()
{
    addSignalOnSecondaryAxis();
    _pGraphView->updateGraphs();

    plotResult(ResultDouble(5.0, DataQuality::State::Good));

    const QCPItemTracer* pIndicator = axisIndicator();
    QVERIFY(pIndicator != nullptr);
    QVERIFY(pIndicator->visible());

    _pGraphView->clearResults();
    QVERIFY(!pIndicator->visible());
}

/*!
 * Returns the point on the value axis of the first signal
 */
QCPItemTracer* TestGraphView::axisIndicator() const
{
    for (int idx = 0; idx < _pPlot->itemCount(); idx++)
    {
        QCPItemTracer* pTracer = qobject_cast<QCPItemTracer*>(_pPlot->item(idx));
        if (pTracer != nullptr && pTracer->style() == QCPItemTracer::tsCircle)
        {
            return pTracer;
        }
    }

    return nullptr;
}

/*!
 * Adds a signal on the Y2 axis and keeps all axis ranges fixed when data is added
 */
void TestGraphView::addSignalOnSecondaryAxis()
{
    _pGuiModel->setxAxisScale(AxisMode::SCALE_MANUAL);
    _pGuiModel->setyAxisScale(AxisMode::SCALE_MANUAL);
    _pGuiModel->sety2AxisScale(AxisMode::SCALE_MANUAL);

    GraphData graphData;
    graphData.setValueAxis(GraphData::VALUE_AXIS_SECONDARY);
    _pGraphDataModel->add(graphData);
}

void TestGraphView::plotResult(const ResultDouble& result)
{
    ResultDoubleList resultList;
    resultList.append(result);
    _pGraphView->plotResults(resultList);
}

QList<double> TestGraphView::seriesValues() const
{
    QList<double> values;

    const QSharedPointer<const GraphDataSeries> pSeries = _pGraphDataModel->dataSeries(GraphIdx(0));
    for (auto it = pSeries->constBegin(); it != pSeries->constEnd(); ++it)
    {
        values.append(it->value);
    }

    return values;
}

QList<QCPCurve*> TestGraphView::markerCurves() const
{
    QList<QCPCurve*> curveList;

    for (int idx = 0; idx < _pPlot->plottableCount(); idx++)
    {
        QCPCurve* pCurve = qobject_cast<QCPCurve*>(_pPlot->plottable(idx));
        if (pCurve != nullptr)
        {
            curveList.append(pCurve);
        }
    }

    return curveList;
}

QCPCurve* TestGraphView::markerCurve(QCPScatterStyle::ScatterShape shape) const
{
    const QList<QCPCurve*> curveList = markerCurves();
    for (QCPCurve* pCurve : curveList)
    {
        if (pCurve->scatterStyle().shape() == shape)
        {
            return pCurve;
        }
    }

    return nullptr;
}

int TestGraphView::markerCount(QCPScatterStyle::ScatterShape shape) const
{
    int count = 0;

    const QList<QCPCurve*> curveList = markerCurves();
    for (const QCPCurve* pCurve : curveList)
    {
        if (pCurve->scatterStyle().shape() == shape)
        {
            count += pCurve->data()->size();
        }
    }

    return count;
}

QTEST_MAIN(TestGraphView)
