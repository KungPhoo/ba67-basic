# BASIC V2 Language

Return only valid BASIC code. Prefer simple, memory efficient code.

## Code style
- Maximum line length is 80 characters
- Line numbers 0-63999, unique, ascending, required
- No labels
- UPPERCASE everything
- Use only ASCII characters

## Variables
- TWO characters
- Letters and digits after the first letter
- Variables without suffix are floating point numbers
- Integer suffix %
- String suffix $
- TI returns the time in 1/60 second. Readonly
- TI$ gets/sets the time in HHMMSS format
- ST, EL, ER, DS and DS$ are reserved system variables

## Arrays
- Must be defined with DIM before use
- No reallocation possible

## Operators
- number operations + - * / ^
- comparisons = <> < > >= <=
- NO `MOD`. Use (INT(A/B)*B)

## Statements
- ABS AND ASC ATN CHR$ CLOSE CLR CMD CONT COS DATA DEF DIM END EXP FN FOR FRE GET GET# GOSUB GOTO IF INPUT INPUT# INT LEFT$ LEN LET LIST LOAD LOG MID$ NEW NEXT NOT ON OPEN OR PEEK POKE POS PRINT PRINT# READ REM RESTORE RETURN RIGHT$ RND RUN SAVE SGN SIN SPC SQR STATUS/ST STEP STOP STR$ SYS TAB TAN THEN TIME/TI TIME$/TI$ TO USR VAL VERIFY WAIT

## Control Flow
- IF...THEN only supports a SINGLE line of code
- No ELSE, ELSEIF, SELECT/CASE, WHILE/WEND, DO/LOOP, CONTINUE, BREAK from FOR loops
- Avoid unbalanced loops and invalid returns

## Input
- Get character without waiting `GET A$`
- Input with prompt `INPUT A$`

## Output
- Only use `PRINT`
- Position the cursor with control characters
    - Clear screen `CHR$(147)`
    - Cursor home `CHR$(19)`
    - Cursor down `CHR$(17)`
    - Cursor right `CHR$(29)`