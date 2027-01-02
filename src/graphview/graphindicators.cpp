
#include "graphindicators.h"

#include "graphview/graphview.h"
#include "models/graphdatamodel.h"

GraphIndicators::GraphIndicators(GraphDataModel* pGraphDataModel, ScopePlot* pPlot, QObject* parent)
    : QObject(parent), _pGraphDataModel(pGraphDataModel), _pPlot(pPlot)
{
    connect(_pPlot->xAxis, QOverload<const QCPRange&>::of(&QCPAxis::rangeChanged), this,
            &GraphIndicators::handleRangeChanged);
    connect(_pPlot->yAxis, QOverload<const QCPRange&>::of(&QCPAxis::rangeChanged), this,
            &GraphIndicators::handleRangeChanged);
    connect(_pPlot->yAxis2, QOverload<const QCPRange&>::of(&QCPAxis::rangeChanged), this,
            &GraphIndicators::handleRangeChanged);

    connect(_pGraphDataModel, &GraphDataModel::colorChanged, this, &GraphIndicators::updateColor);
    connect(_pGraphDataModel, &GraphDataModel::valueAxisChanged, this, &GraphIndicators::updateValueAxis);
}

GraphIndicators::~GraphIndicators()
{
    clear();
}

void GraphIndicators::clear()
{
    while (!_valueTracers.isEmpty())
    {
        _pPlot->removeItem(_valueTracers.last());
        _valueTracers.removeLast();

        _pPlot->removeItem(_axisValueTracers.last());
        _axisValueTracers.removeLast();
    }
}

/*!
 * \brief Adds a pair of tracers for the given signal to track its value on the axis.
 * \param graphIdx Graph index in the full graph list.
 * \param pGraph Pointer to the QCPGraph to attach the tracer to.
 */
void GraphIndicators::add(GraphIdx graphIdx, QCPGraph* pGraph)
{
    /* Hidden tracer to get correct interpolated value */
    auto valueTracer = new QCPItemTracer(_pPlot);
    valueTracer->setVisible(false);
    valueTracer->setInterpolating(true);
    valueTracer->setGraph(pGraph);
    valueTracer->setGraphKey(_pPlot->xAxis->range().lower);

    _valueTracers.append(valueTracer);

    /*
     * Actual tracer: required because the hidden tracer is connected to graph
     * When connected to a graph, the key will be limited to a valid range,
     * which might not the correct position.
     */
    auto axisValueTracer = new QCPItemTracer(_pPlot);
    _axisValueTracers.append(axisValueTracer);

    axisValueTracer->setStyle(QCPItemTracer::tsCircle);
    axisValueTracer->setSize(4u);

    auto pen = axisValueTracer->pen();
    pen.setWidth(axisValueTracer->size());
    pen.setColor(_pGraphDataModel->color(graphIdx));
    axisValueTracer->setPen(pen);

    axisValueTracer->setVisible(true);
    axisValueTracer->position->setTypeX(QCPItemPosition::ptAxisRectRatio);
    axisValueTracer->position->setTypeY(QCPItemPosition::ptPlotCoords);

    configureValueAxis(graphIdx);

    /* Make sure tracer is fully visible */
    axisValueTracer->setLayer(QLatin1String("axes"));
    axisValueTracer->setClipToAxisRect(false);

    updatePositions();
}

/*!
 * \brief Recalculates the position and visibility of all axis tracers.
 *
 * Call this after the data, the visibility or the axis range of a signal has changed. The plot is not replotted.
 */
void GraphIndicators::updatePositions()
{
    const QCPRange timeRange = _pPlot->xAxis->range();

    for (qint32 idx = 0; idx < _valueTracers.size(); idx++)
    {
        QCPItemTracer* pValueTracer = _valueTracers.at(idx);
        if (pValueTracer->graph()->data()->isEmpty())
        {
            continue;
        }

        const GraphIdx graphIdx = _pGraphDataModel->convertToGraphIndex(ActiveIdx(idx));
        const bool bPrimaryAxis = _pGraphDataModel->valueAxis(graphIdx) == GraphData::VALUE_AXIS_PRIMARY;
        const double key = bPrimaryAxis ? timeRange.lower : timeRange.upper;
        const double axisRectCoord = bPrimaryAxis ? 0 : 1;

        /* Use hidden tracer to get correct value */
        pValueTracer->setGraphKey(key);
        pValueTracer->updatePosition();

        /* Set key to Y-axis intersection and value to interpolated value */
        _axisValueTracers.at(idx)->position->setCoords(axisRectCoord, pValueTracer->position->value());
    }

    updateVisibility();
}

void GraphIndicators::updateVisibility()
{
    for (qint32 idx = 0; idx < _axisValueTracers.size(); idx++)
    {
        _axisValueTracers.at(idx)->setVisible(determineVisibility(ActiveIdx(idx)));
    }
}

/*!
 * \brief Returns whether the axis tracer for the given active signal should be visible.
 * \param activeIdx Sequential slot index of the active signal.
 * \return True if the tracer is in range and the signal is visible with data; false otherwise.
 */
bool GraphIndicators::determineVisibility(ActiveIdx activeIdx)
{
    const GraphIdx graphIdx = _pGraphDataModel->convertToGraphIndex(activeIdx);

    auto pPos = _axisValueTracers.at(activeIdx.v)->position;

    bool bVisibility = _pGraphDataModel->isVisible(graphIdx) && !_pGraphDataModel->dataSeries(graphIdx)->isEmpty() &&
                       (pPos->value() >= pPos->valueAxis()->range().lower) &&
                       (pPos->value() <= pPos->valueAxis()->range().upper);

    return bVisibility;
}

/*!
 * \brief Moves the tracer for the given signal to the top drawing layer.
 * \param graphIdx Graph index in the full graph list.
 */
void GraphIndicators::setFrontGraph(GraphIdx graphIdx)
{
    const ActiveIdx activeIdx = _pGraphDataModel->convertToActiveGraphIndex(graphIdx);

    if (activeIdx.isValid())
    {
        _axisValueTracers.at(activeIdx.v)->setLayer("topAxes");
        _pPlot->replot(QCustomPlot::rpRefreshHint);
    }
}

void GraphIndicators::handleRangeChanged()
{
    updatePositions();

    _pPlot->replot(QCustomPlot::rpRefreshHint);
}

/*!
 * \brief Updates the tracer pen color to match the current signal color.
 * \param graphIdx Graph index in the full graph list.
 */
void GraphIndicators::updateColor(GraphIdx graphIdx)
{
    const ActiveIdx activeIdx = _pGraphDataModel->convertToActiveGraphIndex(graphIdx);

    if (activeIdx.isValid())
    {
        auto pen = _axisValueTracers.at(activeIdx.v)->pen();
        pen.setColor(_pGraphDataModel->color(graphIdx));
        _axisValueTracers.at(activeIdx.v)->setPen(pen);
    }
}

/*!
 * \brief Re-configures the tracer axis and repositions it after a value-axis change.
 * \param graphIdx Graph index in the full graph list.
 */
void GraphIndicators::updateValueAxis(GraphIdx graphIdx)
{
    configureValueAxis(graphIdx);

    updatePositions();

    _pPlot->replot(QCustomPlot::rpRefreshHint);
}

/*!
 * \brief Binds the tracer position to the correct primary or secondary value axis.
 * \param graphIdx Graph index in the full graph list.
 */
void GraphIndicators::configureValueAxis(GraphIdx graphIdx)
{
    const ActiveIdx activeIdx = _pGraphDataModel->convertToActiveGraphIndex(graphIdx);

    if (activeIdx.isValid())
    {
        auto valueAxis =
          _pGraphDataModel->valueAxis(graphIdx) == GraphData::VALUE_AXIS_PRIMARY ? _pPlot->yAxis : _pPlot->yAxis2;
        _axisValueTracers.at(activeIdx.v)->position->setAxisRect(valueAxis->axisRect());
        _axisValueTracers.at(activeIdx.v)->position->setAxes(nullptr, valueAxis);
    }
}
