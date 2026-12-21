# The converter's memory plan

The small classifier in [Neural networks](../guide/neural-networks.md) has
three hidden tensors of 32, 16 and 4 bytes. They add up to 52 bytes, and the
model runs in a 48-byte arena. `fnn_tflite.py` plans where each tensor lives,
and checks the plan before it writes the C.

## Lifetimes

The model's input and output stay in your `in` and `out` buffers. A tensor
between two layers lives from the layer that writes it to the last layer
that reads it.

Two tensors whose lifetimes do not overlap can share bytes. In the
classifier, the first hidden tensor is dead once the second layer has read
it, and the third moves into its bytes. That reuse is the difference between
52 and 48.

## Writing over an input

Some layers can write their output straight over an input that no later
layer reads. Max and average pools with no padding above or to the left,
lookup tables and adds work this way. The report marks their rows
"in place".

A concatenation of single rows needs no copy at all. The converter lays its
inputs side by side in the output's bytes, and the report marks the row
"no copy".

## Choosing a plan

The converter builds four plans, with in-place writes and concatenation
slices each on or off, and keeps the one with the smallest arena.

A fused layer pair runs slower than its two layers run separately. The
converter fuses a pair when that shrinks the arena, and leaves the layers
apart otherwise.

## Checking the plan

Before it writes the C, the converter replays the plan byte by byte. Each byte
of the arena carries a tag for the value it holds, and each layer must find
its inputs where the plan put them.

A plan fails the check when a tensor is overwritten before its last read,
when an output overlaps an input outside an in-place write, or when scratch
space overlaps a live tensor. The output buffer must hold the model's output
at the end. A failed check stops the conversion with an error that names the
layer, before a wrong byte can reach your firmware.

The generated C checks `FNN_LAYOUT_VERSION` too, when it compiles. A model
converted for another release of flexnn stops building, with a message to
convert it again. The layer descriptors use designated initializers, which
lets a later release add a field without a new layout version.
