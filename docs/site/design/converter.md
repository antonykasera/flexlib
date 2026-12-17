# The converter's memory plan

A model's layers pass tensors to each other. The small classifier in
[Neural networks](../guide/neural-networks.md) has three hidden tensors of
32, 16 and 4 values, and its arena holds 48 bytes. The bytes come from a plan
that `fnn_tflite.py` makes for each model and checks before it writes the C.

## Lifetimes

The model's input and output stay in the caller's `in` and `out` buffers.
Each tensor between two layers lives from the layer that writes it to the
last layer that reads it.

Two tensors whose lifetimes do not overlap can share bytes. In the
classifier, the first hidden tensor dies once the second layer has read it.
The third tensor then reuses its bytes.

## Writing over an input

Some layers can write their output over an input that no later layer reads.
Max and average pools with no padding above or to the left, lookup tables
and adds work this way. The report marks their rows "in place".

A concatenation of single rows needs no copy. The converter places its
inputs side by side in the output's bytes, and the report marks the row
"no copy".

## Choosing a plan

The converter builds four plans, with in-place writes and concatenation
slices each turned on or off. It keeps the plan with the smallest arena.

Fused layer pairs run slower than the two layers apart. The converter keeps
a fused pair when it shrinks the arena, and runs the layers apart otherwise.

## Checking the plan

Before it writes the C, the converter replays the plan byte by byte. Each byte
of the arena is tagged with the value it holds, and each layer must find the
values it reads where the plan put them.

A plan fails the check when a tensor is overwritten before its last read,
when an output overlaps an input outside an in-place write, or when scratch
space overlaps a live tensor. The output buffer must hold the model's output
at the end. A failed check stops the conversion with an error naming
the layer.

The generated C also checks `FNN_LAYOUT_VERSION` when it compiles. A model
converted for another release of flexnn stops building, with a message to
convert it again. Each layer's descriptor names its fields, so a later release
can add a field without a new layout version.
