
#include <QObject>

class TestQMuParser : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void evaluate_data();
    void evaluate();

    void evaluateSingleRegister_data();
    void evaluateSingleRegister();

    void evaluateMultipleRegisters();
    void evaluateSubsequentRegister();

    void evaluateInvalidExpr();
    void evaluateInvalidDecimal();
    void evaluateDivByZero();
    void evaluateModuloByZero_data();
    void evaluateModuloByZero();

    void evaluateEmpty();
    void evaluateFail();
    void evaluateMuParserException();
    void evaluateInvalidHexExpr();
    void evaluateHexPrefixWithoutDigits_data();
    void evaluateHexPrefixWithoutDigits();
    void evaluateInvalidBinExpr();
    void evaluateInvalidBinExpr_2();
    void errorMessageUsesDisplayExpression();
    void errorMessageIgnoresMismatchedDisplayExpression();
    void errorMessageKeepsTokenReportedAfterItsPosition();
    void errorMessageShowsCompleteDataPoint();

    void evaluateDecimalSeparatorCombination();
    void evaluateDifferentDecimalSeparators();
    void evaluateNaNInf();
    void expressionUpdate();

    void copyConstructor();
    void copyConstructorSyntaxError();
    void assignmentOperator();
    void assignmentOperatorSyntaxError();

private:
};
