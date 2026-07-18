# colossal-numbers

An arbitrary-precision calculator in C for **colossal numbers**, a recursive
number representation in which a number is a list of digits, and every digit is
itself a colossal number. The value of a colossal number is the sum of powers of
two whose exponents are the values of its digits. An equivalent representation,
described in a different way, was considered by Donald Knuth.

It was written for the Introduction to Programming (WDP) course at the University
of Warsaw (MIMUW).

## Why the representation is interesting

Because exponents are themselves colossal numbers, the notation compresses
towers of powers into almost nothing. Some values and their normalised forms:

| value | colossal number |
|-------|-----------------|
| 0 | `0` |
| 1 | `100` |
| 3 | `1100100` |
| 5 | `111000100` |
| 10 | `1110010011000` |
| 100 | `11110001100011110001001110000` |
| 256 | `11110010000` |
| 65536 | `11111000000` |
| 2^65536 | `1111110000000` |
| 2^(2^(2^65536)) | `11111111000000000` |
| 5 + 2^(2^(2^65536)) | `1111111100000000111000100` |

Written in positional binary, the bottom two values would need more bits than
there are atoms on Earth. Here `2^(2^(2^65536))` is seventeen characters, three
bytes once packed, and adding five to it costs one more byte. This is what makes
the representation worth implementing: arithmetic stays tractable on numbers that
could never be stored positionally.

## The calculator

The program reads commands, one per line, and maintains a stack (it is a
reverse-Polish calculator). The stack starts empty.

| command | action |
|---------|--------|
| a colossal number | push it onto the stack |
| `.` | pop a number and print it, normalised |
| `:` | duplicate the number on top of the stack |
| `^` | pop `n`, push 2^`n` |
| `+` | pop two numbers, push their sum |
| `*` | pop two numbers, push their product |

Numbers on the input may be written in any form, normalised or not. Whatever the
program prints is always normalised.

## Notation

The textual form follows this grammar:

```
<colossal> ::= { "1" <digit> } "0"
<digit>    ::= <colossal>
```

In other words, it is a balanced bracket expression with `1` as the opening
bracket and `0` as the closing one, with a final `0` appended.

The same value can be written in many ways, because the digits may repeat or
appear in any order. A number is **normalised** when its digits are themselves
normalised and strictly decreasing in value, and every non-negative integer has
exactly one such form. For instance all of these denote ten, and the last one is
the normalised form the program would print:

```
101010101010101010100
110010110011001010100
1100101110001010100
1110010011000
```

## Example

Input:

```
11000
1100100
+
.
```

Output:

```
111000100
```

This pushes 2 and 3, adds them, and prints 5. A more striking one, adding 5 to
2^(2^(2^65536)):

```
11111111000000000
111000100
+
.
```

```
1111111100000000111000100
```

## How it works

A number is a linked list of digits, each digit being a pointer to another
colossal number, so the whole structure is a tree that bottoms out at zero.
Everything is heap-allocated and freed recursively.

**Comparison** walks two normalised numbers digit by digit from the largest,
recursing into the digits themselves, since digits are numbers too.

**Addition** merges the two digit lists. Both operands are normalised, so their
digits are strictly decreasing, and merging is a single pass. When the same digit
appears in both numbers the two equal powers combine into one of the next size up,
which is the carry, and the carry may cascade. This is binary addition, except the
positions are colossal numbers rather than integers.

**Exponentiation** is the cheap operation: 2^n is the number whose only digit is
`n`, so it is one allocation, no matter how astronomically large the result is.

**Multiplication** uses the distributive law over the sums of powers,

$$\left(\sum_{i} 2^{a_i}\right)\left(\sum_{j} 2^{b_j}\right) = \sum_{i}\sum_{j} 2^{a_i + b_j}$$

so every pair of digits contributes a term whose exponent is the sum of the two
digits, and those terms are accumulated with the addition routine. The exponent
sums are themselves colossal additions, handled by the same routine.

Normalisation, needed after any operation that can produce repeated or unsorted
digits, sorts the digits and folds duplicates together by carrying.

## What the representation costs

**The compression only works for sparse numbers.** A value that is a sum of few
powers of two encodes tightly, but one that is dense in binary needs a digit per
set bit. Compare two neighbours: 128 is a single power and takes 15 characters,
while 127 is seven consecutive powers and takes 51.

**Nothing about a number is readable at a glance.** Positional notation lets you
see a value's size immediately and compare two numbers by scanning left to right.
Here the value has to be decoded recursively, converting to decimal is hopeless
past a certain size, and comparing two numbers means descending into digits that
are themselves numbers.

**Subtraction and division do not fit.** Sums of powers of two suit addition and
multiplication, where exponents merge or add. Borrowing would mean splitting a
power into smaller ones and cascading downwards, which the structure does not
support cheaply. That is why this calculator stops at addition, multiplication,
and exponentiation.

## Building

```sh
gcc -std=c23 -O2 -Wall -Wextra LiczbyKolosalne.c -o colossal
./colossal < input.txt
```

The code compiles cleanly under the course's full flag set (`-pedantic`,
`-Wconversion`, `-Wshadow`, `-Wnull-dereference`, `-Werror`,
`-fsanitize=undefined`, and others). It uses dynamic memory throughout and is
free of leaks and memory errors under Valgrind and AddressSanitizer.
