# Write an expression

This guide shows how to write an expression that calculates or combines data point values.

## Steps

1. Click **Signals** in the toolbar.
2. In the row you want to edit, click the `...` button in the **Expression** column to open the **Compose expression** window.

   ![Compose expression dialog](<../_static/user_manual/expression_dialog.png>)

3. Type your expression in the input field. You can reference data points with `${ADDRESS}` and combine them using operators.

   Examples with Modbus data points:
   - Convert a raw value to amps: `${40001: s16b} * 0.1`
   - Combine voltage and current into power: `${40001} * ${40002@2}`
   - Extract the high byte of a data point: `(${40001} >> 8) & 0xFF`

   To add a data point without typing its syntax, expand the **Insert data point** section. Choose the device and fill in the address fields; the form shows the reference it will insert. Click **Insert at cursor** or press **Enter** to put it at the cursor in the expression, replacing any selected text.

   For the expression syntax and the address syntax of your device's adapter, expand the **Expression help** section. Long help scrolls within the section.

4. In the **Test values** section, which is open by default, type a value for each data point in the **Input value** column. These are test values only, not live readings. **Calculated result** shows the outcome and updates as you type. Values can be decimal, with a point or a comma as decimal separator (`1.5` or `1,5`), hexadecimal (`0x10`) or binary (`0b101`); every data point starts at `1`. The table lists every data point reference in the order of the expression. A reference that appears more than once gets a row for each occurrence; they share one value.
5. Click **Accept** or press **Enter** to apply.

**Accept** is unavailable while the expression has a syntax error, refers to a device that does not exist, or contains a data point the adapter rejects. The message below the expression says what is wrong, and the part of the expression where a syntax error was found is marked in red. A rejected data point is shown in red in the table; hover over it to see why.

**Result:** The signal uses the expression. The graph shows the calculated value instead of the raw data point value.

## Error handling

If a test input produces an invalid result (such as a division by zero), **Calculated result** shows `-` and the error is shown below the expression. This depends only on the test values, so you can still apply the expression.

## See also

- [Reference: Data point syntax](../reference/register-syntax.md)
- [Reference: Expression operators](../reference/expression-operators.md)
- [Explanation: How expressions work](../explanation/expressions.md)
