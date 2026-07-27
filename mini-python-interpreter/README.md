Mini Python Interpreter
A small Python-subset interpreter that reads a single .txt source file given on the command line, checks its syntax, and runs it if valid. Only standard C++ libraries are used.
BUILD
g++ -std=c++20 *.cpp -o interpreter
or
make
RUN
./interpreter program.txt
FILE STRUCTURE
token.h — Token types and the Token struct
lexer.h / lexer.cpp — Lexical analyzer (generates INDENT/DEDENT using an indentation stack)
ast.h — Abstract syntax tree nodes
parser.h / parser.cpp — Recursive-descent parser
value.h / value.cpp — Runtime value type (int / bool / list)
interpreter.h / interpreter.cpp — Tree-walking evaluator
error.h — Error exception
main.cpp — Entry point: file reading and pipeline
SUPPORTED LANGUAGE

Data types: signed 64-bit integer and boolean (True, False)
Lists: list = list(), list.append(x), list[i], list[i] = x, len(list); lists are dynamic and heterogeneous (can hold int and bool at the same time)
Assignment: x = 5, list[i] = 5
Arithmetic: +, -, *, /, //, % (all results are integers; division by zero raises an error)
Comparison: ==, !=, <, >, <=, >= (chained: 0 < x < 10)
Logical: and, or, not — and and or short-circuit
Conditional: if / elif / else
Loop: while, break, continue
Indentation: blocks are determined by indentation (tabs or spaces), stack-based
print() and # line comments

ERROR FORMAT
On a compile (syntax) or runtime error, the interpreter stops at the first error and prints a single line:
Error: <description>
DESIGN NOTES

Since the language has no floating-point numbers, the / operator performs integer (floor) division; it behaves the same as //. // and % round toward negative infinity, as in Python.
The entire source file is parsed first (syntax check); it is only executed if there are no errors.
