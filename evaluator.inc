; https://github.com/MuddasirAzam-065/COAL-LAB.git

INCLUDE Irvine32.inc
.686                        ; needed for CMOVcc / FCOMI instructions

;---------------------------------------------------------------------------
; Conditional assembly switches  (change to 1 and rebuild to enable)
;---------------------------------------------------------------------------
DEBUG_MODE      = 0         ; 1 = print internal debug info (token counts)
USE_TEMPERING   = 1         ; 1 = LCG output is scrambled with ROR/XOR
IFNDEF QUIZ_FIXED_SEED      ; can also be set on the command line: /DQUIZ_FIXED_SEED=1
QUIZ_FIXED_SEED = 0         ; 1 = quiz always asks the same questions (testing)
ENDIF

;---------------------------------------------------------------------------
; Size limits
;---------------------------------------------------------------------------
MAX_EXPR_LEN    = 80        ; max characters the user can type
MAX_TOKENS      = 64        ; max tokens in one expression
STACK_SIZE      = 64        ; size of evaluation stacks
MAX_HISTORY     = 20        ; entries kept in the history table
HIST_EXPR_SIZE  = 84        ; bytes reserved for expression text in history
NUM_VARS        = 26        ; variables A..Z
ERR_MSG_LEN     = 48        ; width of one row in the error message table
OP_NAME_LEN     = 20        ; width of one row in the operator name table
OP_COLS         = 3         ; columns in opTable: char, precedence, right-assoc
NUM_OPS         = 7         ; rows in opTable

;---------------------------------------------------------------------------
; Token types
;---------------------------------------------------------------------------
TOK_NUM         = 1         ; number literal
TOK_OP          = 2         ; operator  + - * / % ^ ~
TOK_LPAREN      = 3         ; (
TOK_RPAREN      = 4         ; )
TOK_VAR         = 5         ; variable A..Z

UNARY_MINUS     = '~'       ; internal symbol used for unary minus

;---------------------------------------------------------------------------
; Evaluation modes
;---------------------------------------------------------------------------
MODE_INT        = 0         ; 32-bit signed integer arithmetic
MODE_REAL       = 1         ; floating point arithmetic on the FPU

;---------------------------------------------------------------------------
; Error codes (index into the errMessages 2-D table)
;---------------------------------------------------------------------------
ERR_NONE        = 0
ERR_BAD_CHAR    = 1
ERR_PAREN       = 2
ERR_SYNTAX      = 3
ERR_DIV_ZERO    = 4
ERR_OVERFLOW    = 5
ERR_UNDEF_VAR   = 6
ERR_TOO_LONG    = 7
ERR_EMPTY       = 8
ERR_NEG_EXP     = 9
NUM_ERRORS      = 10

;---------------------------------------------------------------------------
; Structures and unions
;---------------------------------------------------------------------------

; One token of the expression (8 bytes, so arrays use [base + index*8])
Token STRUCT
    tType   BYTE ?          ; TOK_xxx
    tChar   BYTE ?          ; operator character or variable letter
    tPrec   BYTE ?          ; operator precedence (higher binds tighter)
    tRight  BYTE ?          ; 1 = right associative operator
    tValue  SDWORD ?        ; number value, or variable index 0..25
Token ENDS

; A result is either an integer or a real number - never both at once
ResultValue UNION
    iVal    SDWORD ?        ; used in MODE_INT
    rVal    REAL8  ?        ; used in MODE_REAL
ResultValue ENDS

; One history record (100 bytes)
HistEntry STRUCT
    hExpr   BYTE HIST_EXPR_SIZE DUP(0)  ; expression text
    hMode   BYTE ?                      ; MODE_INT or MODE_REAL
    hPad    BYTE 3 DUP(?)               ; keeps the next field aligned
    hKey    SDWORD ?                    ; integer sort/search key
    hValue  ResultValue <>              ; the actual result
HistEntry ENDS

;---------------------------------------------------------------------------
; Macros
;---------------------------------------------------------------------------

; mPrint "text"  - print a string literal (registers preserved)
mPrint MACRO text
    LOCAL str
    .data
    str BYTE text, 0
    .code
    push edx
    mov  edx, OFFSET str
    call WriteString
    pop  edx
ENDM

; mPrintLn "text" - print a string literal followed by a new line
mPrintLn MACRO text
    mPrint text
    call Crlf
ENDM

; mPrintStr addr - print a null-terminated string given its address
mPrintStr MACRO address
    push edx
    mov  edx, address
    call WriteString
    pop  edx
ENDM

; mColor c - change text colour (registers preserved)
mColor MACRO c
    push eax
    mov  eax, c
    call SetTextColor
    pop  eax
ENDM

; mFixedStr "text", width - one row of a 2-D string table (zero padded)
mFixedStr MACRO text, width
    LOCAL rowStart
    rowStart BYTE text
    BYTE width - ($ - rowStart) DUP(0)
ENDM

; mCopyToken dest, src - copy one Token using MOVSB with the REP prefix
; (dest and src are registers or memory holding addresses)
mCopyToken MACRO dest, src
    push esi
    push edi
    push ecx
    mov  esi, src
    mov  edi, dest
    mov  ecx, SIZEOF Token
    cld
    rep  movsb
    pop  ecx
    pop  edi
    pop  esi
ENDM

; Default colours
COLOR_NORMAL    = lightGray + (black * 16)
COLOR_TITLE     = yellow    + (black * 16)
COLOR_OK        = lightGreen+ (black * 16)
COLOR_ERR       = lightRed  + (black * 16)
COLOR_INFO      = lightCyan + (black * 16)

;---------------------------------------------------------------------------
; Win32 functions not declared in SmallWin.inc
;---------------------------------------------------------------------------
GetAsyncKeyState PROTO, vKey:DWORD

;---------------------------------------------------------------------------
; Procedure prototypes shared between modules
;---------------------------------------------------------------------------

; ----- console.asm (input / output helpers) -----
InitConsole     PROTO
ReadLine        PROTO, pBuf:PTR BYTE, maxLen:DWORD
ClearScreen     PROTO
WaitForKey      PROTO
GotoColumn      PROTO, col:DWORD
IntToString     PROTO, value:SDWORD, pBuf:PTR BYTE
RealToString    PROTO, pValue:PTR REAL8, pBuf:PTR BYTE
PrintReal       PROTO, pValue:PTR REAL8
PrintBases      PROTO, value:SDWORD
PrintError      PROTO, code:DWORD
ParseSignedInt  PROTO, pStr:PTR BYTE, pResult:PTR SDWORD
StrAppend       PROTO, pDest:PTR BYTE, pSrc:PTR BYTE
SkipSpaces      PROTO, pStr:PTR BYTE

; ----- tokenizer.asm -----
Tokenize        PROTO, pExpr:PTR BYTE, pTokens:PTR Token, pCount:PTR DWORD

; ----- converter.asm -----
GetOpInfo       PROTO               ; register parameters: AL = op char
InfixToPostfix  PROTO, pIn:PTR Token, inCount:DWORD, pOut:PTR Token, pOutCount:PTR DWORD
PrintToken      PROTO, pTok:PTR Token
PrintTokenList  PROTO, pTokens:PTR Token, count:DWORD
ShowOperatorTable PROTO

; ----- evaluator.asm -----
IntPower        PROTO               ; stack parameters, see evaluator.asm
EvalPostfixInt  PROTO, pTokens:PTR Token, count:DWORD, pResult:PTR SDWORD
EvalPostfixReal PROTO, pTokens:PTR Token, count:DWORD, pResult:PTR REAL8
EvaluateString  PROTO, pExpr:PTR BYTE, mode:DWORD, pResult:PTR ResultValue, verbose:DWORD
SetVariable     PROTO, index:DWORD, value:SDWORD
ShowVariables   PROTO

; ----- history.asm -----
AddHistory      PROTO, pExpr:PTR BYTE, mode:DWORD, pValue:PTR ResultValue
ShowHistory     PROTO
SortHistory     PROTO
SearchHistory   PROTO, key:SDWORD
SaveHistoryFile PROTO
LoadHistoryFile PROTO

; ----- quiz.asm -----
LcgSeed         PROTO, seed:DWORD
LcgRandom       PROTO, range:DWORD
RunQuiz         PROTO
