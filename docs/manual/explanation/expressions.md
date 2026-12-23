# How expressions work

ModbusScope lets you attach an expression to each signal. Instead of displaying a raw data point value directly, the application evaluates the expression and plots the result. This page explains what the expression engine can and cannot do.

## Two-stage evaluation

When ModbusScope reads a data point, the process has two stages.

In the first stage, the application resolves all `${...}` references in the expression. Each reference is replaced with the numeric value the adapter read for that data point. If a data point the expression needs has no usable value, the expression has no result for that cycle. The graph then repeats the previous value of the signal, or zero if there is none, and marks the sample:

- **No value** (grey square): none of the referenced data points has received a value yet, for example directly after logging starts.
- **Invalid** (red diamond with a cross): a read failed, for example because of a timeout or a protocol error, or only some of the data points have a value.

In the second stage, the resulting arithmetic string is passed to the expression parser, which evaluates it to a single number. This value is what appears on the graph.

## What the parser can do

The parser supports the operators listed in [Expression operators reference](../reference/expression-operators.md): arithmetic, bitwise operations, shifts, and comparison/logical operators. It understands decimal, hexadecimal, and binary number literals, and it accepts either `.` or `,` as decimal separator, as long as one expression uses only one of them.

An expression can reference multiple data points, also on devices of different protocols. With Modbus devices, `${40001} * ${40002@2}` reads one data point from device 1 and one from device 2, then multiplies them. All referenced data points are read in the same poll cycle.

## What the parser cannot do

There are no math functions (`sin`, `cos`, `sqrt`, and so on).

There is no state between samples. Each poll cycle evaluates the expression from scratch. You cannot compute a running average, accumulate a counter, or compare the current value to the previous one.

There are no string operations. All values are floating-point numbers.

## The compose expression dialog

The compose expression window evaluates the expression in real time as you type. An expression with a syntax error, or one that refers to a device that does not exist, cannot be accepted. The **Test values** table lets you set hypothetical data point values to verify that the expression produces the expected output before you commit it. This is useful for catching arithmetic mistakes without having to connect to a live device.

## See also

- [Write expressions (how-to)](../how-to/write-expressions.md)
- [Reference: Expression operators](../reference/expression-operators.md)
- [Reference: Data point syntax](../reference/register-syntax.md)
