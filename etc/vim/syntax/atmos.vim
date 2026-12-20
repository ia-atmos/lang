" Vim syntax file
" Language:     Atmos
" Filenames:    *.atm, and the *.cfg of a build (see ../ftdetect/atmos.vim)
" Source:       the lexer of the compiler (src/compiler/lexer.c) and the
"               manual (doc/manual.md, LEXICON)
"
" Install: link etc/vim as a Vim package
"
"     mkdir -p ~/.vim/pack/atmos/start
"     ln -s /path/to/lang/etc/vim ~/.vim/pack/atmos/start/atmos
"
" with `filetype plugin on` and `syntax on` in ~/.vimrc.
"
" Options:
"     let g:atmos_no_c = 1      " no C highlighting inside native literals
"     let g:atmos_no_env = 1    " no highlighting of the API of environments
"     let g:atmos_env_dirs = [] " where to find environments (autoload/atmos/env.vim)

if exists("b:current_syntax")
    finish
endif

let s:cpo_save = &cpo
set cpo&vim

syn case match

" identifiers: [A-Za-z_][A-Za-z0-9_]*
syn iskeyword @,48-57,_

" C inside native literals, loaded first so that the groups below win
if !get(g:, 'atmos_no_c', 0)
    syn include @atmosC syntax/c.vim
    unlet! b:current_syntax
    syn sync clear
endif

"------------------------------------------------------------------------------
" keywords (KEYS in src/compiler/lexer.c)

syn keyword atmosConditional  if ifs else match
syn keyword atmosRepeat       loop while until break skip
syn keyword atmosException    catch throw
syn keyword atmosInclude      import
syn keyword atmosDecl         val var pin unpin func task tasks
syn keyword atmosDecl         move
syn keyword atmosStatement    abort await context defer do emit escape in
syn keyword atmosStatement    mute on par return set solo spawn stage test
syn keyword atmosStatement    thread lock monitor unmonitor goto watching where with
syn keyword atmosBoolean      true false
syn keyword atmosNil          nil

" implicit names: parameter of a lambda, the running task, parents
syn keyword atmosImplicit     it pub super Super

" name of a declared function or task: func f (...), task T.x :X (...)
syn match   atmosFuncName     '\%(\<\%(func\|task\)\s\+\)\@<=\h\w*\%(\.\h\w*\)*'

" fields: a name after a dot is never a keyword (t.set, is.in); before
" the library, whose fields take precedence
syn match   atmosDot          '\.\ze\h' nextgroup=atmosField
syn match   atmosField        '\h\w*' contained

"------------------------------------------------------------------------------
" library: basic functions and standard modules

syn keyword atmosBuiltin      print type tag assert _G

" the functions of each module (field and konst in src/runtime/*.c)
let s:std = {
    \ 'math':   'abs acos asin atan atan2 ceil clamp cos exp floor huge log max min pi pow random randomseed sin sqrt tan',
    \ 'string': 'lower upper',
    \ 'vector': 'clear find insert join remove repeat reverse slice slices sort',
    \ 'iter':   'all any chain count cycle dedup drop filter flatten fold group i index iv join k kv map max min mul n nth nv orbit partition random range run scan slices slide split sum table take unzip v vector zip',
    \ 'io':     'close lines open read write',
    \ 'os':     'clock date exit getenv remove time',
    \ 'to':     'bytes number string stringf table tag vector',
    \ 'is':     'deep in match order over tag type under void',
    \ 'data':   'at copy dump freeze load loadx status unfreeze',
    \ 'raw':    'equal print to.bytes to.number to.string to.stringf to.table to.tag to.vector',
    \ 'bit':    'and not or shl shr xor',
    \ }
for [s:m, s:fs] in items(s:std)
    call atmos#env#define(s:m, split(s:fs), 'atmosModule')
endfor
unlet s:std s:m s:fs
syn match   atmosModule       '\%(\<import\s\+\%(\h\w*\s*,\s*\)*\)\@<=\%(math\|string\|vector\|iter\|io\|os\|to\|is\|data\|bit\)\>'

"------------------------------------------------------------------------------
" tags: :x  :T.A.x

syn match   atmosTag          ':[A-Za-z0-9_.]\+'

"------------------------------------------------------------------------------
" numbers: 10  10.5  0xFF  1e-3  0x1p4
" clocks:  5s  300ms  1min30s  1.5day

syn match   atmosNumber       '\<\d\%([eEpP][-+]\d\|\w\|\.\d\)*'
syn match   atmosNumber       '\<0[xX]\x\+\%(\.\x\+\)\=\%([pP][-+]\=\d\+\)\='
syn match   atmosClock        '\<\%(\d\+\%(\.\d\+\)\=\%(day\|h\|min\|s\|ms\|us\)\)\+\>'

" bytes: 'a'  '\n'  '\x41'  (a number: one byte between single quotes)
syn match   atmosByte         +'\%(\\x\x\x\|\\\d\{1,3}\|\\.\|[^\\']\)'+ contains=atmosEscape

"------------------------------------------------------------------------------
" strings: "..." on one line, with escapes; """...""" (odd number of quotes)
" on many lines, verbatim

syn match   atmosEscape       +\\\%(x\x\x\|\d\{1,3}\|.\)+ contained
syn region  atmosString       start=+\z("""\%(""\)*\)+ end=+\z1+ contains=@Spell
syn region  atmosString       start=+"\%(""\)\@!+ skip=+\\\\\|\\"+ end=+"+ oneline contains=atmosEscape,@Spell
syn match   atmosString       +""\%("\)\@!+


"------------------------------------------------------------------------------
" natives: `...` on one line, ```...``` on many lines, with C inside;
" a tag at the start gives the kind (`:number e`, ```:prelude.c),
" and $x, $x:text, $x:int, $x:number refer to Atmos variables

syn match   atmosNatKind      '\%(`\)\@<=:[A-Za-z_][A-Za-z0-9_.]*' contained
syn match   atmosNatVar       '\$\h\w*\%(:\%(text\|int\|number\)\>\)\=' contained
if !get(g:, 'atmos_no_c', 0)
    " also inside the parentheses and brackets of the C
    syn match atmosNatVar     '\$\h\w*\%(:\%(text\|int\|number\)\>\)\=' contained containedin=cParen,cBracket,cBlock,cCppParen
endif
if !get(g:, 'atmos_no_c', 0)
    syn region atmosNative    matchgroup=atmosNatDelim start=+\z(```\%(``\)*\)+ end=+\z1+ keepend contains=atmosNatKind,atmosNatVar,@atmosC
    syn region atmosNative    matchgroup=atmosNatDelim start=+`\%(``\)\@!+ end=+`+ oneline keepend contains=atmosNatKind,atmosNatVar,@atmosC
else
    syn region atmosNative    matchgroup=atmosNatDelim start=+\z(```\%(``\)*\)+ end=+\z1+ keepend contains=atmosNatKind,atmosNatVar
    syn region atmosNative    matchgroup=atmosNatDelim start=+`\%(``\)\@!+ end=+`+ oneline keepend contains=atmosNatKind,atmosNatVar
endif
syn match   atmosNatDelim     +``\%(`\)\@!+

"------------------------------------------------------------------------------
" operators and symbols (OPS and SYMS in src/compiler/lexer.c)

syn match   atmosOperator     '[-+*/%<>=|&?!#~^]\+'
syn match   atmosPipe         '<--\|<-\|-->\|->'
syn match   atmosArrow        '=>'
syn match   atmosIndex        '@[+#]\='
syn match   atmosLambda       '\\'
syn match   atmosDelimiter    '[][{}(),;]\|\.\.\.'

" constants and frozen values: &[...]  &(e)  &e  (a lone &: no bitwise and)
syn match   atmosFrozen       '&\@<!&&\@!'

" labels: ::x:: (goto, await @t :x)
syn match   atmosLabel        '::\h\w*::'

"------------------------------------------------------------------------------
" comments: ;; to the end of the line; ;;; ... ;;; on many lines (three or
" more, closed by the same number)

syn keyword atmosTodo         TODO FIXME XXX NOTE contained
syn match   atmosComment      ';;.*$' contains=atmosTodo,@Spell
syn region  atmosComment      start=+\z(;;;\+\)+ end=+\z1+ contains=atmosTodo,@Spell

syn sync minlines=200

" the API of the environments of the program (see ../autoload/atmos/env.vim)
call atmos#env#syntax()

"------------------------------------------------------------------------------

hi def link atmosConditional  Conditional
hi def link atmosRepeat       Repeat
hi def link atmosException    Exception
hi def link atmosInclude      Include
hi def link atmosDecl         StorageClass
hi def link atmosStatement    Statement
hi def link atmosBoolean      Boolean
hi def link atmosNil          Constant
hi def link atmosImplicit     Special
hi def link atmosFuncName     Function
hi def link atmosBuiltin      Function
hi def link atmosModule       Identifier
hi def link atmosEnv          Identifier
hi def link atmosEnvApi       Function
hi def link atmosModuleApi    Function
hi def link atmosTag          Type
hi def link atmosNumber       Number
hi def link atmosClock        Number
hi def link atmosByte         Character
hi def link atmosEscape       SpecialChar
hi def link atmosString       String
hi def link atmosFrozen       Special
hi def link atmosLabel        atmosTag
hi def link atmosNatDelim     PreProc
hi def link atmosNatKind      PreProc
hi def link atmosNatVar       Identifier
hi def link atmosNative       Normal
hi def link atmosOperator     Operator
hi def link atmosPipe         Operator
hi def link atmosArrow        Operator
hi def link atmosIndex        Operator
hi def link atmosLambda       Special
hi def link atmosDelimiter    Delimiter
hi def link atmosComment      Comment
hi def link atmosTodo         Todo

let b:current_syntax = "atmos"

let &cpo = s:cpo_save
unlet s:cpo_save
