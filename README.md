# Expression Evaluator (x86 Assembly, MASM + Irvine32)

COAL Lab Semester Project – CEL324, Bahria University Islamabad, Fall 2026

The program reads a maths expression written the normal way (infix), for example
`3 + 4 * (2 - 1) ^ 2`, converts it to postfix (`3 4 2 1 - 2 ^ * +`) with the
**Shunting-Yard algorithm** using a stack, and evaluates the postfix form with a second stack.

## Features
1. Evaluate expressions in **integer mode** (result also shown in hex, binary and its count of 1-bits)
2. Evaluate expressions in **decimal mode** using the FPU (`7/2 = 3.5`)
3. **Step-by-step trace** that shows the operator stack, output and value stack at every step
4. **Variables** A–Z (`A = 5 * 3`, then `A * 2 + 1`)
5. Operators `+ - * / % ^`, brackets, unary minus, operator precedence and associativity
6. Error detection with a `^` marker under the wrong character: invalid characters, mismatched
   brackets, missing operands, division by zero, overflow, undefined variables
7. **History**: view, sort by result (bubble sort), search (binary search), save to and load from `history.txt`
8. **Math quiz game**: random expressions from our own LCG generator, timed answers, high score saved in `highscore.dat`

## Modules
| File | Purpose |
|---|---|
| `main.asm` | Entry point, main menu (jump table), menu handlers |
| `console.asm` | Input (ReadFile), screen helpers, number ↔ text, error table |
| `tokenizer.asm` | Splits the text into tokens and validates it |
| `converter.asm` | Infix → postfix (Shunting-Yard), operator table |
| `evaluator.asm` | Postfix evaluation (integer + FPU), recursive power, variables |
| `history.asm` | Array of structures, bubble sort, binary search, file I/O |
| `quiz.asm` | Quiz game, LCG random numbers, timing, high-score file |
| `evaluator.inc` | Shared constants, STRUCT/UNION, macros, PROTOs |

## Where each required concept is used
| Concept | Where |
|---|---|
| STRUCT, UNION, array of structures | `Token`, `ResultValue`, `HistEntry` (evaluator.inc), `historyTable` (history.asm) |
| 2-D arrays (numbers / strings), base-index addressing | `opTable`, `opNames` (converter.asm), `errMessages` (console.asm) |
| Scaled index `[base + index*scale]` | Token arrays `[edi+ebx*8]`, value stacks `[edi+ebx*4]`, `[edi+ebx*8]` |
| Stack algorithm, PUSH/POP | Shunting-Yard and postfix evaluation, `IntToString` |
| Recursion (divide and conquer) | `IntPower` (evaluator.asm) |
| ENTER / LEAVE, stack parameters | `IntPower` |
| PROTO / INVOKE / ADDR, LOCAL, USES | Every module |
| Register parameters | `GetOpInfo` (AL in, DH/DL out), `EntryAddress` |
| Macros, conditional assembly | `mPrint`, `mColor`, `mFixedStr`, `mCopyToken`…; `IF DEBUG_MODE`, `IF USE_TEMPERING … ELSE`, `IF QUIZ_FIXED_SEED` |
| Multiple modules, PUBLIC / EXTERN, .inc file | All 7 `.asm` files + `evaluator.inc` |
| SHL, SHR, ROL, ROR, RCL, RCR, AND, OR | `PrintBases`, `IntPower`, `LcgRandom`, `mIsZeroReal` |
| String primitives with REP | LODSB (tokenizer), STOSB (`IntToString`), MOVSB (`mCopyToken`), SCASB (find `=`), CMPSB (duplicate history) |
| TEST, XOR, BT, BTS, XCHG | Variable bitmask (BT/BTS), `SwapEntries` (XCHG) |
| SETcc, CMOVcc | `InitConsole` (SETNZ), `SearchHistory` and power (CMOVL/CMOVG) |
| FPU | `EvalPostfixReal`, `RealToString`, quiz timer (FLD, FILD, FADD, FSUB, FMUL, FDIV, FPREM, FSTP) |
| Sorting and searching | Bubble sort + binary search (history.asm) |
| Own LCG beside Randomize / RandomRange | `LcgRandom` (quiz.asm) |
| Win32 API | GetStdHandle, ReadFile, WriteFile, CreateFile, CloseHandle, ReadConsoleInput, SetConsoleCursorPosition, GetTickCount, GetAsyncKeyState, Sleep |
| Non-blocking keyboard, timing | `Countdown` (GetAsyncKeyState + ReadKey), `Delay` in trace mode |

## Build
Open `Expression evaluator.slnx` in Visual Studio, select **x86 / Debug**, press **Ctrl+F5**.
The Irvine32 library is expected in `C:\Irvine` (change the `IrvineDir` property in the
`.vcxproj` if yours is elsewhere).

## Limitations / future work
- Only whole numbers can be typed (decimal mode gives decimal *results*, e.g. `7/2`, but `2.5` cannot be typed)
- Integer mode is limited to 32-bit signed values (overflow is detected and reported)
- Variables store integer values only
- Future: decimal number input, expression tree display, more functions (sqrt, sin)
