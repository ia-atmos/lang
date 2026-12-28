# The Programming Language Atmos

* DESIGN
    * Structured Deterministic Concurrency
    * Event Signaling Mechanisms
    * Hierarchical Tags
    * Lexical Memory Management
    * Integration with C
* EXECUTION
    * Environments
* LEXICON
    * Keywords
    * Symbols
    * Operators
        - `==` `!=` `??` `!?`
        - `>` `<` `>=` `<=`
        - `+` `-` `*` `/` `//` `%`
        - `!` `||` `&&`
        - `#` `++` `<++` `++>`
    * Identifiers
        - `[A-Za-z_][A-Za-z0-9_]*`
    * Literals
        - `nil` `true` `false`
        - `:X` `10` `"hello"`
        - `2h30min` `` `c` ``
    * Comments
        - `;; *` `;;; * ;;;`
* TYPES & VALUES
    * Table
        - `[]` `:X []`
    * Function
        - `func` `\{}`
    * Tasks
        - `task` `tasks` `t.x`
    * Native
* EXPRESSIONS
    * Chunks
        - `;` `import` `do` `escape` `defer` `test`
    * Declarations and Assignments
        - `val` `var` `pin` `where`
        - `func` `return`
        - `set` `+=`
    * Operations
        - `??` `!?`
        - `#` `++` `<++` `++>`
    * Indexing
        - `t.x` `t[0]` `t[i]` `t[#]` `t[+]`
    * Calls
        - `f(*)` `-->` `->` `<-` `<--`
    * Conditionals
        - `if` `ifs` `match`
    * Loop
        - `loop` `break` `skip` `until` `while`
    * Exceptions
        - `throw` `catch`
    * Task Operations
        - `spawn` `await` `emit` `mute`
        - `par` `watching`
* STANDARD LIBRARIES
    - `math` `bit` `string` `iter` `vector` `io` `os` `to` `data` `is`
* SYNTAX
    * Ambiguities

<!-- CONTENTS -->

# DESIGN

Atmos is a programming language that reconciles *[Structured Concurrency][sc]*
and *[Event-Driven Programming][events]*, extending classical structured
programming with two main functionalities:

- Structured Deterministic Concurrency:
    - A `task` primitive with deterministic scheduling provides predictable
      behavior and safe abortion.
    - A `tasks` container primitive holds attached tasks and controls their
      lifecycle.
    - A `pin` declaration attaches a task or tasks to its enclosing lexical
      scope.
    - Structured primitives (e.g., `par`) compose concurrent tasks with lexical
      scope.
- Event Signaling Mechanisms:
    - An `await` primitive suspends a task and waits for events.
    - An `emit` primitive signals events and awakes awaiting tasks.
- Lexical Memory Management:
    - A lexical policy to manage dynamic allocation automatically.
    - A set of strict escaping rules to preserve structured reasoning.
    - Reference counting underneath, for deterministic reclamation, with no
      tracing garbage collector.

Atmos is inspired by [synchronous programming languages][sync] like [Céu][ceu]
and [Esterel][esterel].

Follows an extended list of functionalities in Atmos:

- Dynamic typing
- Statements as expressions
- Dynamic collections (tables)
- Deferred statements for finalization
- Exception handling (throw & catch)
- Seamless integration with C

Atmos is inspired by [Lua][lua]:
It mimics most of the semantics of Lua with respect to values, types,
declarations, and expressions.
Nevertheless, this implementation does not depend on Lua: it compiles to C,
which links with a small runtime with no virtual machine and no tracing
garbage collector.

Atmos is in **experimental stage**.

In the rest of this section, we introduce key aspects of Atmos:
*Structured Deterministic Concurrency*, *Event Signaling Mechanisms*,
*Hierarchical Tags*, *Lexical Memory Management*, and *Integration with C*.

[sc]:           https://en.wikipedia.org/wiki/Structured_concurrency
[events]:       https://en.wikipedia.org/wiki/Event-driven_programming
[sync]:         https://fsantanna.github.io/sc.html
[ceu]:          http://www.ceu-lang.org/
[esterel]:      https://en.wikipedia.org/wiki/Esterel
[lua]:          https://www.lua.org/
[syms]:         https://en.wikipedia.org/wiki/Symbol_(programming)

## Structured Deterministic Concurrency

In structured concurrency, the life cycle of processes or tasks respect the
structure of the source code as hierarchical blocks.
In this sense, tasks in Atmos are treated in the same way as local variables of
structured programming:
When a [block](#blocks) of code terminates or goes out of scope, all of its
[local variables](#local-variables) become inaccessible to enclosing blocks.
In addition, all of its [pinned tasks](#pin) are aborted and
properly finalized by [deferred statements](#defer).

Tasks in Atmos are similar to [coroutines][lua-coroutines], and adhere to a
predictable "run-to-completion" semantics:
Unlike OS threads, tasks execute uninterruptedly up to explicit [await](#await)
operations.

The next example illustrates structured concurrency, abortion of tasks, and
deterministic scheduling.
The example uses a `par` to spawn two concurrent tasks and rejoin when `:any`
of them terminates:
    one task is just a 10-seconds timeout, and the other
    increments `n` every second, showing its value on termination:

<!-- exs/01-counter.atm -->

```
par :any {
    await 10s
} with {
    var n = 0
    defer {
        print("I counted ", n)    ;; invariably outputs 9
    }
    loop on 1s {
        set n = n + 1
    }
}
```

A [par](#parallel) is a structured mechanism that combines tasks in nested
blocks and rejoins as a whole when `:any` of them terminates (in this case),
automatically aborting the others.

The [loop on](#loop) in the second task iterates exactly 9 times before the
first task awakes and terminates the composition.
For this reason, the second task is aborted before it has the opportunity to
awake for the 10th time, but its `defer` statement still executes and outputs
`"I counted 9"`.

Since tasks only yield control explicitly, scheduling is entirely
deterministic.
In addition, tasks awake in the order they appear in the source code, which
makes the scheduling order predictable.
This rule allows us to infer that the example invariably outputs `9`, no matter
how many times we re-execute it.
Likewise, if the order of the two tasks inside the `par` were inverted, the
example would always output `10`.

[lua-coroutines]: https://www.lua.org/manual/5.4/manual.html#2.6

## Event Signaling Mechanisms

Tasks can communicate through events as follows:

- The [await](#await) statement suspends a task until it matches an event
  condition.
- The [emit](#emit) statement broadcasts an event to all awaiting
  tasks.

<img src="bcast.png" align="right"/>

Tasks form a dynamic tree representing the structure of the program, as
illustrated in the figure.
This tree is traversed on every `emit` in a predictable way, since it
respects the lexical structure of the program:
A task has exactly one active block at a time, which is first traversed `(1)`.
The active block has a list of active tasks, which are traversed in sequence
`(2,3)`, and exactly one nested block, which is traversed after the nested
tasks `(4)`.
After the nested blocks and tasks are traversed, the outer task itself is
traversed at its single yielded execution point `(5)`.
Finally, the task next to the outer task is traversed in the same way `(6)`.
An `emit` statement traversal runs to completion before proceeding to the next
statement, just like a function call.

The tasks of a block are traversed in the order they were attached to it, and
the tasks of a pool, at the position of the pool, in the
[order of the pool](#tasks) (by default, the order they were spawned).
A task only reacts to an `emit` that starts after its `await`: a task that is
spawned, or that awaits again, in reaction to an event does not awake again in
the same traversal.

The next example illustrates event broadcasts and tasks traversal.
The example uses a `watching` statement to observe an event condition while
executing a nested task.
When the condition is satisfied, the nested task is aborted:

<!-- exs/02-ticks.atm -->

```
spawn {
    watching :done {
        par {
            loop on :tick {
                print "tick A"  ;; always awakes first
            }
        } with {
            loop on :tick {
                print "tick B"  ;; always awakes last
            }
        }
    }
    print "done"
}
emit(:tick)     ;; --> "tick A", "tick B"
emit(:tick)     ;; --> "tick A", "tick B"
emit(:done)     ;; --> "done"
print "end"     ;; --> "end"
```

The main body has an outermost `spawn` task, which awaits `:done`, and has two
nested tasks awaiting `:tick` events.
Then, the main body broadcasts three events in sequence.
The first two `:tick` events awake the nested tasks respecting the structure of
the program, printing `tick A` and `tick B` in this order.
The last event aborts the `watching` composition and prints `done`, before
terminating the main body.

### Bidimensional Stack Traces

`TODO`

## Hierarchical Tags

Tags represent unique human-readable values, and are similar to
[*symbols* or *atoms*][syms] in other programming languages.
Any identifier prefixed with a colon (`:`) is a valid tag, which is guaranteed
to be unique in comparison to others (i.e., `:x == :x` and `:x != :y`).

A tag is a value of its own type, `tag`, and is never a string:
`:x == 'x'` is false, and `type(:x)` is `:tag`.
A tag is immutable and compared by identity.
It always shows with its colon: `print(:x)` shows `:x`, and
[`to.string(:x)`](#to) is `":x"`; `to.string(:x, true)` is its name with
no colon, `"x"`.
A tag goes into a text with [`to.stringf`](#to), whose `%s` writes its
name and `%t` writes it with its colon
(`to.stringf("%s has %d hp", :thief, 10)` is `"thief has 10 hp"`); the
concatenation `++` refuses a tag.
The name of a tag is made of letters, digits, `_` and `.` only, in code and
in data: `:"a b"` is an error (`invalid tag : expected a name`).
The function [`to.tag(s)`](#to) reads a tag written as `to.string` writes
it (`to.tag(":x")`), `to.tag(s, :name)` gives the tag whose name is `s`
(`to.tag("x", :name)` is `:x`), and `to.tag(s, :hash)` gives the tag of any
text, named by its hash (`to.tag("img/a.png", :hash)` is
`:h5e9e943b2565fff5`).
An empty `s` is an error in both (`invalid argument to 'to.tag' : expected a
name`), which catches an empty name parsed from a text.
The tag with no name is written `:`, in code and in data.
A tag is never collected, even one made at run time.

The hierarchy of tags has at most four levels (`:a.b.c.d`), with at most
65535 tags with no dot, 255 under each of them, 31 under each of those and
7 under the last: each tag is a code of 32 bits, 16, 8, 5 and 3 bits per
level, and a test of the hierarchy (`??`, `<=`) is one comparison of
codes.
A fifth level, or one more tag in a full level, stops the program
(`invalid tag : more than 4 levels : a.b.c.d.e`, `invalid tag : too many
tags under :w : 256`).
The types are tags of their own, apart from the others: `:number` and
`:number.integer` never collide with a tag of the program.
Two tags are ordered by the hierarchy: `a <= b` when `b` is `a` or a dot
prefix of it (`:a.b <= :a`), `a < b` when strictly (`:a.b < :a`, not
`:a < :a`), and `>=`, `>` the other way; two unrelated tags are false both
ways (`:a < :b` and `:b < :a`).
The length `#`, the concatenation `++`, and an index `[k]` of a tag are errors.

Tags are typically used as keys in table (e.g., `:x`, `:y`), or as enumerations
representing states (e.g., `:pending`, `:done`).

<!-- exs/03-tags.atm -->

The next example uses tags as table keys:

```
pin pos = []           ;; a new table
set pos[:x] = 10
set pos.y = 20          ;; equivalent to pos[:y]=20
print(pos.x, pos[:y])    ;; -> 10, 20
```

The name of a field is a tag: `t.x` is `t[:x]`, and `[x=1]` is `[.[:x]=1]`.
A string is another key: `t[s]` is not `t.x`, even if `s` holds `"x"`.
A string key is matched by identity, as any reference: `t[s]` finds the
entry only with the same string object `s`, not with another string of the
same content (a constructor as an index, as `t["x"]`, is a compile error).
A dictionary by text is keyed by tags, with `to.tag(s, :hash)`: the text is
converted once, where it enters the program, and the tag is used from then on
(see [Tables](#table)).

Tags can also be used to "tag" values, introducing the notion of lightweight
user types in Atmos.
The constructor `:Pos [x=10,y=20]` creates a table with the tag `:Pos`.

The tag is in the header of a value, never one of its keys:
[`tag(v)`](#basic-functions) reads it, and `tag(v, :T)` changes it.
A loop over a table and its length `#` do not see it, while
`??`, `match`, `data.copy`, `data.dump` and `++` carry it (the tag of `a ++ b`
is the tag of `b`, or else the tag of `a`).
The tag of a value is a tag or `nil` (no tag); assigning any other value is an
error.
The key `:tag` of a table is an ordinary key: `t.tag` and the field `tag=` of
a constructor read and write it, never the tag (`:T [tag=1]` has the tag `:T`
and the key `:tag`).

```
pin t = :T [10, 20]
loop k, v in t {
    print(k, v)     ;; --> 0 10, then 1 20 (no tag)
}
print(#t, tag(t))   ;; --> 2, :T
tag(t, :Q)
print(tag(t))       ;; --> :Q
```

Each kind of value has its own rule:

| Value                        | Tag                                       |
|------------------------------|-------------------------------------------|
| table, task instance, pool   | given at creation, changed by `tag(v,:T)` |
| function, task prototype     | given at creation, fixed                  |
| native resource              | its C kind, fixed                         |
| nil, boolean, number, string | none: `tag(v)` is `nil`                   |
| native pointer               | none: `tag(v)` is `nil`                   |
| tag                          | itself: `tag(:x)` is `:x`                 |

A function or task prototype takes its tag after its name, or after `func`,
`task` or `\` when anonymous (`func f :T (x) {...}`, `func :T (x) {...}`,
`\:T x {...}`; see [Prototypes](#prototypes) and [Lambda](#lambda)).
A task instance is born with the tag of its prototype, or with the one of
its spawn, as `spawn :L T()` (see [Tasks](#tasks)).

Tags can describe type hierarchies by splitting identifiers with (`.`).
For instance, a tag such as `:T.A.x` is a subtype of `:T`, `:T.A`, and
`:T.A.x` at the same time, as verified by the
[equivalence operator](#equivalence) `??`:

```
print(:T.A.x ?? :T)         ;; --> true  (:T.A.x is a subtype of :T)
print(:T.A.x ?? :T.A)       ;; --> true
print(:T.A.x ?? :T.A.x)     ;; --> true
print(:T     ?? :T.A.x)     ;; --> false (:T is not a subtype of :T.A.x)
print(:T.A   ?? :T.B)       ;; --> false
```

The dots of a name are always its hierarchy, however the tag was written or
made: `to.tag("a.b", :name)`, `to.tag(":a.b")` and `:a.b` are one tag, a
subtype of `:a`. A tag made by `:hash` has no dot, so it has no hierarchy.

The operator `??` also works with tagged tables.
Therefore, tags, tables, and `??` can be combined as follows:

```
pin t = :T.A [ a=10 ]      ;; a table with the tag :T.A
print(t ?? :T)              ;; --> true
func f :T.B (x) { x }      ;; a function with the tag :T.B
print(f ?? :T)              ;; --> true
```

## Lexical Memory Management

Atmos has no tracing garbage collector: no pauses and no scans of the heap.
Values are reference counted, and the counts are part of the semantics:
a value that is no longer referred to is finalized at once, at a point
that is deterministic.
The blocks of the program add what counting alone cannot do: they reclaim
pinned cycles, they give each value a lexical point of death, and they
rule out the use of a value that was reclaimed.

Every dynamic value (a string, a table, a function, a native value, a task,
or a pool of tasks) belongs to a block of the program, which reclaims the
value when it terminates.
Nil, booleans, numbers, and tags are static, and follow no block.
A value may only be stored where its block lasts at least as long as the
place that stores it, so that no reference outlives the value it refers to.
The one exception is explicit: a place written with [`set :out`](#pin)
refers to a task or a pool of an inner block.
A [void value](#void-values) is reached only through such a place: the task
or the pool in it, or data that a name read through it (as a field of the
task) before its block terminated.
A string literal and a literal
[constant table](#constants-and-frozen-values), as `&[1, 2]`, follow no
block either: each literal is one object of the program, and a `pin` only
refers to it, as to a tag.
When that block terminates, the task is out of scope: the reference remains
valid, and a use of what the task held is an error.

The counts remain in use for what has no block, or ends before its block:
an unpinned value that is dropped is reclaimed at once; an event that is emitted
is shared by the tasks that receive it, and is reclaimed when the last of
them lets it go; and a value that is removed from a pinned value is
reclaimed then, and does not wait for the block.

A program may be built with fewer of these costs.
With `pin=:unchecked` in `atm` of the `.cfg` (or `--debug=pin`, see
[Execution](#execution)), the checks of where a value goes are removed:
the semantics stays (a pinned value is finalized at the end of its block,
deeply), so a correct program behaves the same, and an incorrect one is
not stopped.
No assignment, store, spawn into a pool, or emit checks an escape, a pin
does not check the names of the value (`invalid pin : table named at`),
and a void table may be used: an escaped value is finalized with its
block, and a name outside reads it as empty (`nil` fields, length `0`)
instead of raising an error.
What remains checked: a value that already has an owner cannot be pinned
again (`invalid assignment : unexpected pinned value`), a pinned value
cannot leave its block as its final value, through a `return`, `break`,
or `escape`, or in a `throw`, and the rules of tasks
(`invalid access : void task`, `set :out` only of tasks and pools).
With `pin=:off`, also, `pin` only holds for tasks and pools, which
still end with their block, as a `spawn` does: a pinned table, function,
or native value is a plain name, released by its counts, and a pinned
cycle leaks.
Of the checks above, only the rules of tasks remain.

Leaving the tracing collector out is a design choice, with a price.
A block bounds how long a value may live, but it does not collect what
becomes garbage while the block is still alive.
Garbage that the counts cannot reclaim, such as a cycle that is removed from
a pinned value, waits for the end of its block, and a block that lives long
may accumulate it.
A program keeps such values in blocks that end, or breaks the cycle before
it lets the values go.

A [`pin` declaration](#pin) attaches a value to its enclosing block:

- The value is reclaimed when the block terminates, even if it is part of a
  cycle.
- The value cannot escape the block, which is verified when the program
  executes (`invalid escape : table pinned at prog.atm:10`).

A value that nobody pins is reclaimed by its counts, and there is no cycle
collector: a cycle among unpinned values is never reclaimed, as
`val a = [1]` followed by `set a.me = a`.
A cyclic structure must be pinned, in the smallest block that holds it, so
that it is reclaimed as soon as it is no longer used.
A function that builds a cyclic value returns it unpinned, and the caller
pins it.
A program built with `--debug=asan` (see [Execution](#execution)) reports,
when it exits, each cycle that leaked.

The next example builds a cycle that is reclaimed when the block terminates:

```
do {
    pin a = [10]
    pin b = [20]
    set a.other = b         ;; a <-> b
    set b.other = a
    print(a.other[0])        ;; --> 20
}                           ;; a and b are reclaimed here
```

The rules are the same for all dynamic values:
a pinned task is aborted when its block terminates, and cannot be referred
from outside.
Therefore, a task, the data it uses, and the block that holds them all live
and die together.

## Integration with C

Atmos compiles to C, and a program can embed C code in
[native literals](#native-literals), which are enclosed by backquotes:

```
```:prelude.c
#include <math.h>
```
val x = 9
val y = `:number sqrt(a_dbl($x))`  ;; a C expression converted to a number
print(y)                            ;; --> 3.0
```

A tag in the beginning of the literal tells how to convert the C expression to
an Atmos value, and `$x` refers to the Atmos variable `x`.
A native literal with no tag is a sequence of C statements.

The same C interface is available to write [environments](#environments),
which connect a program to the outside world.

### Lua vs Atmos Subtleties

Atmos borrows much from Lua, and some differences are worth mentioning:

- Indexes:
    - Lua: vectors, numeric loops, and string positions start at `1`.
    - Atmos: they all start at `0`.
- Operators:
    - Lua: its own precedences, `%` and `//` round towards minus infinity.
    - Atmos: the precedences and the arithmetic of C.

- Statements `return` and `break`:
    - Lua: `return 10`, `break`, always the last statement of a block
    - Atmos: `return 10`, `break`, anywhere, since they are expressions
        - The same holds for `abort`, `emit`, `escape`, `skip`, `throw`,
          `until`, and `while`, which take their [arguments](#statement-arguments) with or
          without parenthesis.
- Calls with no parenthesis:
    - Lua: `f "s"` and `f {...}`, a single string or table
    - Atmos: also a tag, a lambda, a clock, a number, `nil`, `true`, `false`,
      and a name with fields and indexes: `f x`, `f t.x`, `f 10`
        - As in Lua, there is a single argument; unlike Lua, a call with no
          parenthesis cannot be an operand of an operator:
          `f x + 1` and `1 + f x` are errors, written `(f x) + 1` and
          `1 + (f x)`.
- Method call:
    - Lua: `o:f()`, with the methods found through a metatable
    - Atmos: none, as it has no metatables: `m.f(o)` with a function of a
      module, or `o.f()` with a function that the table holds
- List of expressions:
    - Lua: `e1,e2,...` (no parenthesis)
    - Atmos: `e1,e2,...` or `(e1,e2,...)`
        - A list with no parenthesis is valid, like in Lua, in the right of
          declarations and assignments, and after statements such as `return`.
        - A list enclosed by parenthesis is an expression, which is valid
          anywhere, such as in `f <-- (1,2)`.
        - Like in Lua, a single expression enclosed by parenthesis has a
          single value: `(f())` is the first value of `f()`.
- Table constructor:
    - Lua: `{ ... }` (braces)
    - Atmos: `[ ... ]` (brackets)
        - The reason is to avoid ambiguity with blocks:
            - `if f { ... }` is `if f{...} ...` or `if (f) { ... }`?
- Operator symbols:
    - Lua: `~=` `and` `or` `not` `..` `^`
    - Atmos: `!=` `&&` `||` `!` `++` `math.pow`
        - The reason is to avoid identifiers as operators and to use familiar
          and consistent alternatives.
- Globals:
    - Lua: an unknown name is a global variable with value `nil`.
    - Atmos: an unknown name is a compile error.

# EXECUTION

To execute Atmos, simply pass the program filename and arguments to the
compiler, which builds and runs the program, e.g.:

```
$ atmos hello.atm 1000
```

The arguments are passed to the [program main chunk](#chunks).

The compiler accepts the following options:

```
$ atmos --help

Usage: atmos [<options>] <program> [--] [<args>] ...
       atmos --help | --version

The program is x.atm, or x. It is built in build/ and runs with the
arguments. What its build always needs is in x.cfg, beside it: its
environments (env), the build directory (build), and pkg, cc, ld, atm.

Options:
   --test              Enable the test blocks.
   --emit=<what>[:<path>]
                       Stop and give one result instead of running:
                       exe (default path ./x), c (one .c per module in
                       the directory <path>, or the standard output),
                       lex or ast (the tokens or the tree).
   --debug=<list>      on (_G.DEBUG is true), syms (-O0 -g), asan
                       (the address sanitizer), pin (pin unchecked),
                       separated by commas.
   --cfg=<file>        The configuration of the build, in place of
                       x.cfg beside the program.
   --env=<dir>         An environment: <dir>/env.atm first, and what
                       <dir>/env.cfg says the build needs (repeatable:
                       the first is the primary; `clock`, the clock of
                       Atmos, may only be the first; replaces the env
                       of the .cfg of the program).
   --verbose           Show the phases of the build, on stderr.
   --help              Show this text.
   --version           Show the version.
   --                  The end of the options.
```

The command line holds what changes during the development of a program:
running it or only building it, its tests, its debugging, the environments
to try.
What the project almost never changes, even for its tests, is in a file
beside the program (see below).
The compiler reads no environment variable.

The compiler translates the program to C, and then calls the C compiler to
build it and link it with the Atmos runtime.
A program with [modules](#import) becomes one C file per module, which are
compiled at the same time.
The C file and the compiled object of each module, and the executable, are
kept in the directory `build` of the current directory, or in the one of the
field `build` of the `.cfg` of the program, under the name of the module.
Each set of flags of the C compiler has a directory of its own inside it.
A module is only compiled again when its C code changes, or a file that its C
code includes.
The directory may be removed at any time, and a directory that cannot be
written is an error.

With `--emit`, the compiler stops at one result instead of running the
program:

```
$ atmos --emit=exe game              ;; the executable ./game
$ atmos --emit=exe:bin/game game     ;; the executable bin/game
$ atmos --emit=c game                ;; the C on the standard output
$ atmos --emit=c:gen game            ;; one .c per module in gen/, their paths printed
$ atmos --emit=lex game              ;; the tokens (or ast, the tree)
```

With `--debug`, the program is built to find a problem: `on` makes
`_G.DEBUG` true before the first module executes, an environment included,
so that the program and its environments may check more in this mode (see
[Import](#import)); `syms` builds it with
no optimization and with the symbols of a debugger (`-O0 -g`, after every
other flag); `asan` builds it with the address sanitizer, which also reports
memory leaks when the program terminates; and `pin` builds it with no checks
of [pin](#pin) (`unchecked`, which keeps its semantics), to isolate a problem.
The values may be combined, as in `--debug=syms,asan`.
With `--verbose`, the compiler shows each phase of the build on the standard
error, in columns: what it read, the C units, how many were compiled and how
many came from `build`, each command of the C compiler, the link, and the run.

The program may be given with no extension: `atmos game` runs `game.atm`
(even if the executable `game` of an earlier build is beside it).
If a file `game.cfg` is beside it, the compiler reads from it what the build
of the program always needs, in the format of the `env.cfg` of an
[environment](#environments), with two more fields: `env`, the directories of
the environments of the program, and `build`, the directory of its build:

```
;; game.cfg
[
    env   = ["../env-sdl/"],        ;; as --env, unless --env is given
    build = "out/",                 ;; instead of build/
    cc    = [inc=["."], flags=["-O2"], bin="clang"],
    ld    = [flags=["-lm"]],
    atm   = [float=32],
]
```

Its paths are relative to the directory of the file, so `atmos ../game/game`
works from anywhere.
With `--cfg=<file>`, the compiler reads that file instead, and not the
`.cfg` beside the program, so that several programs in one directory may share
one: `atmos --cfg=birds.cfg birds-03`.
The option may be given only once.
In `cc`, `bin` is the C compiler (default `cc`).
In `atm`, a value is a default of the program: `--debug=pin` overrides its
`pin` for one run, and an environment that requires another value is an
error.
In `atm`, `thread=true` builds the program and its runtime for threads, only
on a POSIX host (not on the boards, in a browser, or on Android); the table
form also turns them on: `thread=[kill=1000]` (milliseconds, from 1 to
3600000).
Only the `.cfg` of a program may ask for threads, not an `env.cfg`.
With it, `thread () { ... }`, in a task, runs the block as a function on a
thread of its own, in parallel with the program, and the task awaits it: its
value is the value of the block, and an error of the block is raised in the
program.
The block reaches no variable of the task, and only the global names that
hold a static value or a constant, declared before the thread, also for what
the functions that it calls reach; unlike a frozen function, the block and
those functions may have native code.
The names that an environment declares are not reached.
A thread has no task, pool, `emit`, `pin`, `unpin` or `monitor`, also in a
function that it calls.
The list of the thread names variables of the task, which the block sees
under the same names: a name with no sign holds a static value (nil, a
boolean, a number, a tag); `&x` holds a constant or a frozen value (a table or
a string, or a frozen function), which the thread reads with no copy (a
value frozen by `data.freeze` is lent: `data.unfreeze` is an error while a
thread holds it, and in the thread, and works again once its threads
ended); and
`move x` gives the thread the table or string of `x`, with no copy: `x` is
a `var`, which is left with nil, and the value is an exclusive tree (each
mutable table or string inside it has one reference, from inside it; a
frozen value inside it goes by reference).
A copy is explicit: `var c = data.copy(x)`, then `move c`.
The value of the block comes back in the same way, on its last expression:
a static value with no sign; `&e`, a constant or a frozen value; and `move e`, a value
that the thread made, an exclusive tree, which becomes the program's.
A thread gives one value: more, as by `return(a, b)`, is an error, and
several go in a table that the thread makes (`move [flag, path]`).
`math.random` in a thread starts from a seed that the program draws from
its own state when it starts the thread: threads draw other numbers, and
`math.randomseed(n)` in the program repeats the threads too.
`move` is a keyword, valid only in these lists and on these last
expressions; a `move` that fails its check leaves the value in its place.
With `thread=[kill=1000]`, a thread that an abort did not stop after that
time (in milliseconds) is cut where it is: this is unsafe for C that
allocates or writes to a file, which may be cut holding a lock of the C
library, and what the thread held is not released.
C called by a thread may test `atm_thread_stopped()`, true once the thread
was asked to stop, and protect a section from a cancel with
`atm_thread_protect()` and `atm_thread_unprotect()` (nested); outside a
thread, and in a program built with no threads, they do nothing.
A thread has no `pin`, also in a function that it calls, and makes no tag
(`to.tag`).
A frozen value pinned to a block may go by `&x`: if the block ends while
the thread still runs (an abort), the value is void for the program, but
the thread reads it until it ends.
An abort of the task does not wait for the thread: the program goes on at
once, and the thread stops at its next step of a loop or call, or, if it is
blocked in a call of the system, by a cancel; a thread stuck in C does not
hold the end of the program.
A monitor holds data that the program and its threads change
together: `monitor e` makes one from a table (or any value), with no copy
(a `var` `e` is left with nil, a `pin` gives its value by `monitor unpin e`,
and a frozen value inside it is an error: a copy is explicit, as
`data.copy(e)`),
and its value is reached only inside `lock s (...) { ... }`, which takes
its mutex: the program and a thread block until it is free (the body of a
lock never awaits, so the wait is short; a thread stuck in C inside a lock
holds the program too).
The body of a lock follows the rules of the body of a thread: it reaches
`s`, the value of the monitor, and the names of its list, in the same way
(`lock s (k, move item, &cfg) { ... }`: a static value, a value that
enters the monitor and leaves `item` with nil, a frozen value that the body
reads), and it reaches the same global names and functions as a thread,
native code included.
A table or a string made inside a lock is of the monitor
(`set s.best = [k, data.copy(cfg.name)]`), and a monitor holds no value of
outside it, frozen or not.
A value leaves the monitor as the value of the lock: a static value
(`lock s () { s.done }`), or `move e`, an exclusive tree, which the place
it came from no longer holds (`lock s () { move s.best }` leaves `s.best`
with nil; a copy is `lock s () { move data.copy(s.best) }`).
A `throw` or an `escape` out of a lock carries only static values and
strings that are not held by the monitor.
A lock has nothing that awaits, no task, and no other lock; its one `emit`
is `emit s`, written in it.
A monitor has one condition: `await lock s (...) -> filter \{ c } { ... }`
takes its mutex and tests the filter `c` inside it (with the rules of the
body); while it is false, it releases the mutex and waits for an `emit s`,
which a lock of `s`, in the program or in a thread, makes; once true, the
body runs in the same lock.
With no filter, `await lock s (...) { ... }` waits for the next `emit s`.
The condition may be written `await lock s (...) until c { ... }` (or
`while c`), as [an await](#until-and-while): `c` sees the monitor and the
names of the list, and no `it`, since `emit s` carries no event, so that a function literal
as `c` is an error.
In the program the task awaits; in a thread, which writes it in its
block, the thread sleeps.
A thread receives a monitor by `&s`, and holds it until it ends.
`unmonitor s` gives the value of the monitor, with no copy, at once, and
closes it: it waits for no thread, and a later lock, or a wait in the
monitor, is an error (`invalid lock : closed monitor`).
As in `unpin s`, `s` is a `pin`, and it is left with nil.
`monitor`, `unmonitor`, `lock` and `move` are keywords, which need
`thread=true`.
The flags of the C compiler come in this order: `-O1`; those of each
`env.cfg`, in the order of the environments; those of the `.cfg` of the
program, so that its `-O` wins (the C compiler takes the last one); and those
of `--debug`.
The flags of the linker follow the same order.

In the C of a [prelude or of a native](#native-literals), three mistakes of type
are compile errors, at the line of the `.atm`: a pointer of an incompatible
type, a call to a function that is not declared, and an integer used as a
pointer (or the reverse).
The other warnings of the C compiler show, and do not stop the build.
A program that needs one of the three turns it off by the flags of its `.cfg`:

```
[
    cc = [flags=["-Wno-incompatible-pointer-types"]],
                ;; or -Wno-implicit-function-declaration, -Wno-int-conversion
]
```

Recent C compilers have some of the three as errors in any case.
The C files of `src` in `cc` are compiled with no warnings (`-w`).

## Environments

An environment connects a program with the outside world:
it waits for external input, and delivers it to the program as events.

The `clock` environment, which comes with Atmos (`--env=clock`), only deals
with time.
After the main chunk executes, it sleeps until the nearest
[timer](#await) expires, and then lets the time pass in the program.
It terminates the program when the main chunk terminates, or when there are no
more timers to awake it.
It is the environment of a program that has no other.
Its name is reserved: `--env=clock` (or `clock` in the `env` of a `.cfg`)
names it, and it may only be the first environment, the primary, so that
environments that only take the secondary mode run under it
(`--env=clock --env=uv/`).
Its file gives a new table of this environment, made in C (`atm_env_clock()`).
With secondaries, it sleeps at most 1 ms at each step, so that they poll their
input, and it waits instead of terminating when no timer is left.

The file of every other environment, its `env.atm`, ends with its table, which
the compiler registers in the runtime, and calls its library through
[native literals](#native-literals):

```
;; env.atm
<...>                           ;; the library, the names for the program
[
    mode  = [primary=true, secondary=true],
    sleep = func (dt) {         ;; primary: waits up to dt units of the clock
        <...>                   ;; (nil: no timer), or until input or a wake;
    },                          ;; may return the units that elapsed
    wake  = `:atmos a_nat((void*)my_wake, NULL, "wake")`,
                                ;; primary: a C function void(void) that
                                ;; ends the sleep, from any thread
    fd    = `:number my_fd`,    ;; secondary: a descriptor (or a list),
                                ;; readable when it has input
    step  = [                   ;; never waits; true ends the program
        pre = func (dt) {       ;; before the time: drains input, emits
            <...>               ;; events (the frame); dt: the units that
        },                      ;; elapsed since the last round
        pos = func () {         ;; after the time: the draw, the present
            <...>
        },
    ],
    finalize = func () {        ;; frees the library
        <...>
    },
]
```

All fields are optional.

The last value of the file is the environment: a table, or `nil` for an
environment that registers nothing, such as one written in C with a `main` of
its own (below); any other value is an error.
A last statement that is not a value (a declaration, a `set`, a `test` block)
registers nothing.
The environments are registered in the order of `--env`, or, with no `--env`,
of the `env` of the `.cfg` of the program: any `--env` replaces that `env` as a
whole (its other fields still hold).

After the main chunk, while it is pending, the runtime loops:

1. The primary sleeps: `sleep(dt)`, where `dt` is the time to the nearest
   [timer](#await), in units of the clock (microseconds, or milliseconds with
   `clock=:ms`; `A_CLOCK_US` in C), or `nil` with no timer.
   It returns early on input, or when its `wake` is called.
2. The `step.pre(dt)` of each environment runs, in the order they were
   registered, with the time elapsed since the last round, in whole units
   (the fraction waits for the next round).
   The runtime measures that time, unless `sleep` returns a number: the units
   that elapsed, which the runtime takes instead, as a test that replays a run
   with a fixed time step needs.
   Any other value but `nil` is an error.
3. The runtime emits that time.
   With no timer and no `await :clock` at the start of the round, no time is
   counted: nothing is emitted.
4. The `step.pos()` of each environment runs, in the same order.

At the end, the `finalize` of each environment runs, in reverse order, also
after an error.
A `finalize` runs after the variables of the program are released, so that a
handle that a variable holds is closed before its library: a `finalize` only
calls the library, and sees the variables of the program as `nil`.
A primary that waits on descriptors (a `poll`) takes those of the secondaries
with `atm_env_fds(fds, n)` in C, plus one of the runtime by which
`atm_env_wake()` reaches it; a primary that cannot (a library with a loop of
its own) gives a `wake`, and a thread of the runtime polls the descriptors of
the secondaries and calls it.
A primary with neither, or a secondary with a `step` and no `fd` (it can only
poll), makes the sleep short (1 ms).
Both phases of `step` are optional: an environment with one phase writes
`step = [pre = func (dt) {...}]`.
A `step` that is a function is an error (`invalid environment : step :
expected a table`).
`atm_env_wake()` may be called by anyone, from any thread.
An error of an event that C emits inside a `step` (a callback of the library,
which cannot return a status) is kept: the emits that follow fail at once, and
the error is raised when the `step` returns.
The first environment is the *primary*, the only one that sleeps; the others
are *secondary*.
An environment says which modes it supports in `mode`, and the runtime writes
the one it got in `mode.current` (`:primary` or `:secondary`); an environment
that cannot take its mode is an error.
An environment with no `step` and no `sleep` makes the runtime return after
the main chunk, so that a host, such as a browser, emits to the program.
A primary with no `sleep` waits by itself in its `step.pre`, and emits the
time itself (in C, `atm_next()` gives the time to the nearest timer): the
runtime measures no time, and each round is `step.pre(0)` and then
`step.pos()` of each environment, with the same rules
(`quit` is the former name of `finalize`).
The table must be unpinned: the runtime owns it.
Callbacks of a library in C may emit from inside a `step`, as below.
A frame-based environment gets, at each round, its input and the frame in
`pre`, then the time, then the draw in `pos`.
A round that is not a frame (a timer woke the primary first) still emits the
time: its `pre` and `pos` do nothing, and the environment adds its `dt` to the
time of the next frame.

A `true` from a `step` is a request to quit (a window closed): the program ends
and every environment finalizes.
A `true` from `pre` ends it at once, with no time and no `pos`; a `true` from
`pos` ends it after the round (the last frame drawn).
The runtime stops at the first `true`.
That nothing can awake the program is only known to a primary alone (no other
environment is registered): the clock alone, with no timer, ends the program;
with secondaries, which may still have input, it waits instead.

An environment starts before the program: its file opens its library at the
top level, in a native literal, and gives its table, so that the program may
use the library from its first line.
Its `finalize` closes the library.

### Tests of a program with an environment

A program that runs in an environment is tested with [`test`](#test) blocks,
with the flag `--test`, in the same process as the environment.
The program keeps its logic in a task, such as a game, which the main chunk
spawns, and which a `test` block spawns as well, with parameters in place of
options of the command line or variables of the system.
The test emits the input and the time that the environment would, and checks
what the task does.
Under `--test`, the runtime runs no loop: no time passes and no environment sleeps
or steps, so that time and input come only from the test, and an `await`
still pending at the end of the main chunk ends the program silently:

```
task game (level) {
    <...>
}
test {
    spawn game(1)
    emit(:key.dn [key="Space", code=32])
    emit @:global (16ms)            ;; the time, as the primary emits it
    <checks>
}
spawn game(1)
```

An environment knows that it runs under `--test` by a `test` block of its own
file, which sets a global of its C, so that it opens no window, plays no
audio, and draws off screen:

```
`int ENV_TEST = 0;`
test { `ENV_TEST = 1;` }
```

The flag is only known once the main chunk runs, so an environment opens its
window and its audio from Atmos (at the first window, at the first sound), and
not in a `main` of its own before `atm_main`.

This is the rule for every environment given with `--env`. Under `--test`, an
environment:

- shows no window and plays no sound;
- takes the time from the test, and emits none of its own;
- may run a round as the loop would, with `atm_env_round(dt, &end)` in C: each
  `step.pre(dt)`, the time `dt`, each `step.pos()` (as `<env>.test.frame`);
- offers functions for what a test cannot emit as an event, such as polled
  input and screenshots (`<env>.test.key`, `<env>.test.mouse`,
  `<env>.test.shot`, as in env-sdl);
- opens its window and its sound only after the main chunk starts.

A program may also be driven from C, with a `main` of its own over the
interface of the runtime, which replaces the generic one.
This is meant to embed Atmos in a host program; the environments of Atmos are
written with `step` and `quit`, as above:

```
atm_init(argc, argv);
AStatus st = atm_main();            // executes the main chunk
while (st==A_OK && atm_alive()) {
    <waits for input>
    st = atm_emit(evt);             // emits an event to the program
}
if (st == A_OK) {
    st = atm_stop();                // aborts the main chunk
}
atm_quit();
```

An environment may also emit to a single task or pool, with
`atm_emit_to(t, evt)`: only that task and what it holds are traversed, which
matters when many tasks wait and each event is for one of them, as with the
connections of a network.
The task is also the place of the event, as with `emit @t evt`, for who awaits
at it (see [Events at a place](#events-at-a-place)).
If the task raises an exception, it goes to the task that holds it, as usual,
and not back to the environment.

An event with values after the head, as `emit :move, dx, dy`, is emitted
with `atm_emit_n(vs, n)` and `atm_emit_to_n(t, vs, n)`, where `vs[0]` is
the head:

```
AVal vs[] = { a_tagz("move"), a_int(dx), a_int(dy) };
st = atm_emit_n(vs, 3);             // as `emit :move, dx, dy`
a_dec(vs[0]);
```

The target may also be a native value, such as the handle of a connection or
of a button that the environment gave to the program: the event is seen
only by who awaits at it, `await @b :clicked`, with no filter on the handle
in the program:

```
pin b = ui.button("Ok")             ;; a native value of the environment
loop e on @b :clicked {             ;; atm_emit_to(b, evt) from C
    print(e)
}
```

An environment may be part of the program itself, in a
[native literal](#native-literals) with a tag `:prelude.c` or `:prelude.h`.
More often it is a directory, given to the compiler with `--env`, so that a
program is only its code, with no flags:

```
$ atmos --env=../env-sdl/ game.atm
```

The directory has the file of the environment, `env.atm`, which comes before
the program, and, if the environment needs more than Atmos to be built, a file
`env.cfg` with what its build needs.
The file `env.cfg` is a table of data, which the compiler reads with no code
running, and whose paths are relative to the directory (a path that starts
with `/` is taken as it is):

```
[
    pkg = ["sdl2", "SDL2_ttf"],     ;; through pkg-config: C flags and libraries
    cc  = [
        inc   = ["c/src"],          ;; directories of headers (-I)
        src   = ["c/src/*.c"],      ;; C sources, built with the program
        flags = ["-DPICO_X"],       ;; other flags of the C compiler, verbatim
    ],
    ld  = [
        lib   = ["c/libfoo.a"],     ;; library files
        dir   = ["lib"],            ;; directories of shared libraries (-L, run path)
        flags = ["-lm"],            ;; other flags of the linker, verbatim
    ],
    atm = [clock=:us],              ;; options of the build it requires
]
```

All fields are optional.
The C sources of `cc.src` are compiled once, and kept in the directory `build`
of the environment, shared by all its programs (or in the directory of the
build of the program, with `build` in its `.cfg`, or if the environment
cannot be written): a source is compiled again when it changes, or a file that it
includes.
In `atm`, an environment requires a value of `clock` (`:us` or `:ms`), `float`
or `integer` (`64` or `32`), or `pin` (`:on`, `:off`, or `:unchecked`): the
option of the build takes it, and a different value asked by the program or
required by another environment is an error.
The option `--env` may be repeated: the environments come in the order given,
before the program, so that the first one that registers is the primary.

The C code of an environment may depend on the numeric options of the build
(see [Types](#types--values)): the size of a number and the unit of a clock.
It reads the unit as `A_CLOCK_US` (the microseconds in one unit), and it
refuses an option that it does not support with `#error` in its prelude, since
it is compiled with the flags of the program:

```
#ifdef ATM_CLOCK_MS
#error "my-env: clock=ms is not supported"
#endif
```

The flags are `ATM_FLOAT_32`, `ATM_INTEGER_32` and `ATM_CLOCK_MS`.
A field of an event whose name says a unit, as `us`, keeps that unit in every
build.
The example `exs/stdin.atm` emits each line of the standard input as an event.

# LEXICON

## Keywords

The following keywords are reserved in Atmos:

```
    abort               ;; abort task
    await               ;; await event
    break               ;; loop break
    catch               ;; catch exception
    context             ;; context block
    defer               ;; defer block
    do                  ;; do block
    else                ;; else block
    emit                ;; emit event
    escape              ;; escape block                     (10)
    false               ;; false value
    func                ;; function
    goto                ;; jump to labels
    if                  ;; if block
    ifs                 ;; ifs block
    in                  ;; in iterator, in context
    import              ;; import module
    it                  ;; implicit parameter
    lock                ;; lock a monitor
    loop                ;; loop block                       (20)
    match               ;; match block
    monitor             ;; monitor a value
    move                ;; move a value
    mute                ;; mute task or block
    nil                 ;; nil value
    on                  ;; on event clause
    par                 ;; par block
    pin                 ;; pin declaration
    pub                 ;; running task
    return              ;; escape prototype                 (30)
    set                 ;; assign expression
    skip                ;; loop skip
    solo                ;; solo block
    spawn               ;; spawn task
    stage               ;; stage block
    super               ;; parent clause of a function
    Super               ;; parent clause of a task
    task                ;; task prototype
    tasks               ;; task pool
    test                ;; test block                       (40)
    thread              ;; thread block
    throw               ;; throw error
    true                ;; true value
    unmonitor           ;; unmonitor a value
    unpin               ;; unpin place
    until               ;; until loop condition
    val                 ;; constant declaration
    var                 ;; variable declaration
    watching            ;; watching block
    where               ;; where block                      (50)
    while               ;; while loop condition
    with                ;; with block
```

## Symbols

The following symbols are designated in Atmos:

```
    {   }           ;; block delimiters
    (   )           ;; expression delimiters
    [   ]           ;; table constructor and index delimiters
    @               ;; places (spawn @ts, emit @t, await @t)
    \               ;; lambda declaration
    =               ;; assignment separator
    =>              ;; if/ifs/match clauses
    <-- <- -> -->   ;; pipe calls
    ;               ;; sequence separator
    '   "   `       ;; byte/string/native delimiters
    ,               ;; argument/constructor separator
    :               ;; tag prefix
    ::              ;; label delimiters
    .               ;; field discriminator
    ...             ;; variadic parameters/arguments
```

## Operators

The following operators are supported in Atmos:

```
    ==   !=  ??   !?                ;; equivalence
    >    <    >=   <=               ;; relational
    +    -    *    /    //   %      ;; arithmetic
    !    ||   &&                    ;; logical
    #                               ;; length
    ++                              ;; concatenation
    &                               ;; constant (prefix)
```

Operators are used in [operation](#operations) expressions.
The bitwise operations are functions of the standard module [`bit`](#bit):
`bit.and(a, b)`, not `a & b`.

The binary operators, except the equivalence and relational ones, also
combine with `=` to form the compound assignments of the
[`set` expression](#set), such as `+=` and `++=`.

## Identifiers

Atmos uses identifiers to refer to [variables](#declarations-and-assignments),
[functions](#function), and [fields](#table):

A variable identifier starts with a letter or underscore (`_`) and is followed
by letters, digits, or underscores:

```
ID : [A-Za-z_][A-Za-z0-9_]*     ;; letter/underscore/digit
```

Examples:

```
x
my_value
y10
```

## Literals

Atmos provides literals for all [value types](#types--values):
    `nil`, `boolean`, `number`, `bytes` (strings), and [`tag`](#hierarchical-tags).

It also provides literals for clock durations and
[native](#native-literals) code, which only exist at compile time.

```
NIL  : nil
BOOL : true | false
TAG  : :[A-Za-z0-9_\.]*          ;; colon + letter/digit/under/dot
NUM  : [0-9][0-9A-Za-z\.]*  ;; digit/letter/dot
     | '.'                  ;; one byte, an integer
CLK  : ([0-9\.]+(day|h|min|s|ms|us))+ ;; clock duration expression
STR  : ".*"                ;; string expression
NAT  : `.*`                 ;; native code
```

The literals for `nil`, `boolean` and `number` follow the same
[lexical conventions of Lua][lua-lexical].
A number with no fractional part and no exponent is an integer (e.g., `10`,
`0xFF`), and any other is a float (e.g., `1.5`, `1e3`).
As in Lua, leading zeros do not make an octal number: `0740` is `740`; only
`0x` starts a base other than ten. The same holds for [`to.number`](#basic-functions)
and [`data.load`](#data).
A dot belongs to a number only before a digit, such that `t[0].x` is the field
`x` of `t[0]`, and `5.` is not a number.

The literal `nil` is the single value of the `nil` type.

The literals `true` and `false` are the only values of the `boolean` type.

A `tag` literal starts with a colon (`:`) and is followed by letters,
digits, `_` and dots (`.`); `:"a b"` is an error (any text gives a tag with
[`to.tag(s, :hash)`](#to)).

A `number` literal starts with a digit and is followed by digits, letters, and
dots (`.`).
A byte between single quotes is also a `number` literal: `'a'` is the integer
`97`, `'\n'` is `10`, and `'\x41'` is `65`, with the escapes of a string.
It has no type of its own: it is the code of the byte, fixed when the program
is compiled, as a character literal in C.
A literal between single quotes holds exactly one byte: `'ab'` and `'é'` (two
bytes in UTF-8) are compile errors.

A `clock` duration literal is a straight sequence of numbers and time units
(e.g. `1min30s`), which is converted into a number in microseconds (or in
milliseconds, see [Types](#types--values)).

A `string` literal is a sequence of characters enclosed by an odd number
of matching double quotes (`"`).
Atmos supports multi-line strings when using multiple quote delimiters.
A string literal is a [constant](#constants-and-frozen-values): one string
per place in the code (see [Bytes](#bytes)).
A mutable string with its text is a copy, `data.copy("abc")`, a new string
at each evaluation (with `import data`).
The `*` is only the product: a prefix `*`, as in `*"abc"` or `*s`, is a
compile error.

A string with a single delimiter is restricted to one line and supports the
escape sequences of Lua, such as `\n`, `\t`, `\\`, `\"`, `\'`, `\xHH`, and
`\ddd`.
A string with three or more delimiters may span multiple lines and is taken
verbatim, with no escape sequences.

A `native` literal is a sequence of characters enclosed by an odd number
of matching back quotes (`` ` ``).
Atmos supports multi-line native literals when using multiple quote delimiters.
Native literals are used in expressions and are interpreted as
[C code](#native-literals).

Examples:

<!-- exs/lex-01-literals.atm -->

```
nil                 ;; nil literal
false               ;; boolean literal
:X.Y                ;; tag literal
"""Hello!"""        ;; string literal
1.25                ;; number literal
'A'                 ;; number literal (65)
`:number strlen("c")`       ;; native literal
```

[lua-lexical]: https://www.lua.org/manual/5.4/manual.html#3.1

### Native Literals

A native literal holds C code, which goes as it is to the C file that the
compiler generates.
A tag in the beginning of the literal gives its kind:

```
`stmts`             ;; C statements, evaluates to nil
`:prelude.c decls`  ;; C declarations in the beginning of the file
`:prelude.h decls`  ;; the same, also for the files that import this one
`:number e`         ;; C expression converted to a number
`:boolean e`        ;; C expression converted to a boolean
`:bytes e`          ;; C string, which is copied (NULL becomes nil)
`:tag e`            ;; C string, the name of a tag (NULL becomes nil)
`:atmos e`          ;; C expression that is already an Atmos value
```

The tags are the names of the [types](#types--values), and `:atmos` is a
value of any type (`:value` is its former name, to be removed).
A `:number` becomes an integer or a float according to the type of the
expression in C: `` `:number 7/2` `` is `3`, and `` `:number 7/2.0` `` is `3.5`.
The tags `:number.integer` and `:number.float` force one of them.

In the code, `$x` refers to the Atmos variable `x`, which is a value of type
`AVal` that can be read and assigned.
An assignment goes through `a_set(&$x, v)`, which releases the value that the
variable holds: a plain `$x = v` leaks a string or a table that is there.
Only a variable can follow the `$`: what comes after its name is C, such that
`$t.x` is the member `x` of the `AVal`, and not the field `x` of the table `t`,
which must be read into a variable first.
The exceptions are the typed reads `$x:text`, `$x:int`, `$x:number`, and
`$x:pointer`,
the value of `x` for C, checked (see below);
a C conditional writes `$x : text` with spaces.
The interface of the runtime (`src/runtime/atmos.h`) has the operations to inspect and
create values, such as `a_dbl(v)` to read a number, `A_BYTES_OF(v)->s` to read
a string, `A_TAG_OF(v)->s` to read the name of a tag, and `a_int(i)`,
`a_num(d)`, `a_bytesz(s)`, and `a_tagz(name)` to create values.
A tag is not a string in C either: the name of a field, the tag of an event,
and an enumeration are made with `a_tagz`, and a text with `a_bytesz`.
A string is a key by identity, so that `a_tab_get(t, a_bytesz("k"))` never
finds the entry `k`: a key is read with `a_tagz("k")`.

`A_BYTES_OF(v)->s` is only for a value already known to be bytes.
A value that comes from the program may be a [slice](#slices) of bytes,
which has no text of its own for C (no `NUL` at its end): a native reads
text with `a_bytes_c(v, &s)`, which gives the text of bytes ended by a `NUL`,
and an error for a slice, for void bytes, or for any other value:

````
```:prelude.c
#include <stdlib.h>
```
func env (name) {
    var r = nil
    `const char* s; st = a_bytes_c($name, &s); if (st == A_OK) { a_set(&$r, a_bytesz(getenv(s) ? getenv(s) : "")); }`
    r
}
val h = "xHOME"
print(env(data.copy(h[1, #])))    ;; a path: a copy is bytes
print(catch true { env(h[1, #]) }) ;; false, invalid text : expected bytes : got slice.bytes
````

In an expression, `$x:text` is the same text, checked: `a_text($x)` in C,
which takes the place of `a_bytes_c` and its temporary.
For a value that is not live bytes, it assigns the error to `st` (see below),
unless `st` holds one already, and gives the empty text `""`: the C around it
goes on with `""`, and the error is raised right after the literal.
The function above is then `` `:bytes getenv($name:text)` `` (`nil` for a name
that is not set), and a
native that reads two texts is `` `:number strlen($a:text) + strlen($b:text)` ``.

In the same way, `$x:int` is the number `x` as a C integer (`int64_t`, or the
integer type of the build, `AInt`), and `$x:number` as a C float (`double`, or
the float type of the build, `AFloat`): `a_cint($x, "x")` and `a_cnum($x, "x")`
in C.
A float given to `$x:int` is truncated toward zero, as a cast in C, such that
`3.9` is `3` and `-3.9` is `-3`; a float that does not fit, as `1e30` or an
infinity, is an error.
A value that is not a number is an error that names the variable, as
`invalid argument 'x' : expected number : got nil`, and the C around it goes
on with `0`, as with `$x:text`.
`$x:pointer` is the [native pointer](#native) `x` as a C `void*`
(`a_cptr($x, "x")`), and any other value is an error, as
`invalid argument 'x' : expected native.pointer : got number`, with `NULL`
for the C around it.
An optional argument gets its default in Atmos, before the literal:

````
```:prelude.c
#include <stdio.h>
```
func rect (w, h, alpha) {
    val a = alpha || 255
    `printf("%d %d %d\n", (int) $w:int, (int) $h:int, (int) $a:int);`
}
rect(10, 20.5, nil)                 ;; --> 10 20 255
rect(10, nil, 128)                  ;; ERROR: invalid argument 'h' : expected number : got nil
````

A native literal may fail, by assigning an error to the variable `st`:
`` `if (n < 0) { st = a_error("invalid value : %d", n); }` ``.
The error is raised right after the literal, as a [throw](#exceptions) of the
message, and the blocks in course terminate as usual.
The code must not leave the literal in any other way, such as a `return` or a
`goto`, which would skip the termination of the blocks.

The C that a native literal calls may emit an event into the program, with
`atm_emit` (see [Environments](#environments)), as an engine that calls back
does.
The literal takes the status of the emit, as `` `st = a_chk_aborted(f());` ``:
it is an error that no task handled, or the abortion of the running task itself
by what the event awoke, which then unwinds at once.
An exception that a task raises during the emit goes to the task that holds it,
as usual, and not to the literal.

The names with the prefixes `a_`, `A_`, and `atm_` belong to the runtime and to
the code that the compiler generates.
A prelude must not declare names with these prefixes.

A prelude says where its declarations go, as the two kinds of files of C.
A `:prelude.c` is for the file itself: what exists once in the program, such as
a C variable or a function that is not `static`.
A `:prelude.h` is also for every file that reaches it through an
[import](#import), which are compiled apart: what they need to see, such as an
`#include`, a type, a `static` function, or the `extern` of a variable that a
`:prelude.c` defines.
In a program with no `import`, both are the same.
A `:prelude` with no suffix is an error.

Examples:

```
```:prelude.c
#include <string.h>
```
val s = "hello"
val n = `:number strlen($s:text)`              ;; 5
var x = 1
`a_set(&$x, a_int($x.u.i + 1));`        ;; x becomes 2
print(n, x)                             ;; --> 5, 2
```

## Comments

Atmos provides single-line and multi-line comments.

Single-line comments start with double semi-colons (`;;`) and run until the end
of the line.

Multi-line comments are enclosed by three of more matching semi-colons.

Examples:

<!-- exs/lex-02-comments.atm -->

```
;; a comment        ;; single-line comment

;;;                 ;; multi-line comment
;; a
;; comment
;;;
```

# TYPES & VALUES

Atmos supports and mimics the semantics of the standard [Lua types][lua-types]:
    `nil`, `boolean`, `number`, `string`, `function`, and `table`.

Atmos also provides the type [`tag`](#hierarchical-tags), and three new types
related to tasks:
    `task`, `xtask`, and `tasks`.

The type `native` represents values of [C](#native): a resource, such as a
file (`native.resource`), or a bare pointer (`native.pointer`).

Finally, the type `slice` is a piece of a vector with no copy (see
[Slices](#slices)), `slice.table` or `slice.bytes` after its base.

Atmos differentiates between *value* and *reference* types:

- Value types are built from the [basic literals](#literals):
    `nil`, `boolean`, `number`, and `tag`; and, from C, `native.pointer`.
- Reference types are built from constructors:
    `bytes`, `function`, `table`, `task`, `xtask`, `tasks`,
    `native.resource`, and `slice`.

A `number` is either an `integer` with 64 bits or a `float` with double
precision, as in Lua.
An operation with two integers results in an integer, except for the division
`/`, which always results in a float.
Any other operation with numbers results in a float.
An integer and a float with the same value are equal (`1 == 1.0`), and are
the same key in a table.
[`to.number`](#basic-functions) with a target converts between the two: a
float to the integer equal to it (`to.number(2.0, :number.integer)` is `2`),
and the truncation of a C cast `(int)x` is
`to.number(x // 1, :number.integer)`.

A program built with `atm=[float=32]` (see [Execution](#execution)) has floats
with single precision, as a C `float` with 32 bits, such that it computes as a
C program with `float` does: each operation between floats rounds to 32 bits,
`math` uses the functions for `float`, and a float prints with the fewest
digits that give it back (`0.1`, `0.33333334`).
The option holds for the whole program, with no second type of float in the
language.

A program built with `atm=[integer=32]` has integers with 32 bits: integer
arithmetic wraps at 32 bits, a decimal literal that does not fit is a float, and
a hexadecimal one wraps.
The two options are independent.
With both, on a target with pointers of 32 bits, a value takes 8 bytes instead
of 16.

A program built with `atm=[clock=:ms]` counts a clock in milliseconds instead of
microseconds: the value of a clock (`1s` is `1000`), the time of an emit, and
the time to the nearest timer.
In either unit, a clock is a whole number of units: a clock literal with a
fraction of the unit is a compile error (`2.5us`, or `1500us` in milliseconds),
and so is a clock that does not fit the integer: with integers of 32 bits, a
clock holds up to 35 minutes in microseconds, and up to 24 days in
milliseconds.
Time has no fraction anywhere: a time to await (`await(t)`) and a time to emit
(`emit @:global t`) must be an integer, or a float with no fraction
(`0.5 * 1s` is `500000.0`); any other is an error at run time,
`invalid await : expected a whole number of units of time`.
A time computed with a fraction is rounded by the program, as in
`await(math.floor((1000/60) * 1ms))`.
Inside the runtime, time is counted in 64 bits whatever the integers of the
program, so the timers count down exactly and expire together when they
expire at the same instant.
A program that computes with time as a number should use a clock as the unit,
which is right in every build: `t / 1s` is a time in seconds, and `2 * 1ms` is
two milliseconds.
A bare number is not: `t / 1000000` is wrong in milliseconds, and
`t * 1000000` overflows with integers of 32 bits.

With integers of 32 bits, `os.time()` wraps in the year 2038.
As with 64 bits, the least integer has no literal (`-2147483648` is the
negation of a float), and is written as `-2147483647 - 1`.
In a text that [`data.load`](#data) reads, as `data.dump` writes it, it is an
integer.

The environment of a program must be built with the same options.

Only the runtime of the default options is built with the compiler.
The runtime of another combination is built once, when a program first asks for
it, which requires `make`, the sources of the runtime, and permission to write
to the directory `build/` of the compiler.
Otherwise, the compiler shows the command that builds it
(`make -C <dir> build/libatmos-i32.a`), to be run by who has the permission.

[lua-types]: https://www.lua.org/manual/5.4/manual.html#2.1

## Bytes

A string is a value of the `bytes` reference type: a mutable vector of bytes, with the operations
of a [vector](#table): `s[i]` is the byte at position `i`, an integer from `0`
to `255`, and `#s` is the number of bytes.
A string is read as text by `print`, [`string`](#string), `??`, `<`, and
`++`; its bytes are often UTF-8, but nothing requires it.

A write takes what a read gives: `set s[i] = b` takes an integer from `0` to
`255`, which replaces the byte at `i`, or appends it at `i == #s`.
As in a vector, `set s[+] = b` appends, `s[#]` is the last byte, and
`set s[#] = nil` removes it; `nil` at any other position, a position beyond
`#s`, and an index that is not an integer (`s.x`) are errors.
A read out of the string evaluates to `nil`.
The compound assignment `set s ++= x` appends the string `x` in place, and
the functions of [`vector`](#vector) also apply to strings.
A [loop](#loop) over a string gives each position and its byte.

A string literal, `"..."`, is a [constant](#constants-and-frozen-values): it
is one string per place in the code, which refuses every write
(`invalid set : constant bytes`), `set s ++= x` included, as a constant
table.
A copy of a literal, as `data.copy("abc")`, is a new mutable string at each
evaluation.
A mutable string also comes from an operation: `a ++ b`, `data.copy(s)`, and
the functions of [`string`](#string) give new mutable strings.
A string is built from an empty copy: `var s = data.copy("")`, then
`set s ++= x`.
`data.freeze(s)` freezes a mutable string in place, if it has a single
reference (otherwise, `invalid freeze : shared bytes`).

A string is compared by identity with `==` and `!=`, as a table: two strings
with the same bytes are different values, and `s == nil` tests for a string.
The contents are compared by `??` (see [Equivalence](#equivalence)) or
`is.deep(a, b)` (see [`is`](#is)), equal bytes only, and the order of two
texts by [`is.order`](#is): `<` does not take strings.
A string is a key of a table by identity, as any reference: a dictionary by
text is keyed by tags, as `to.tag(name, :hash)`.
A constructor, as `"..."` or `[...]`, is a new value that no other value is
or holds as a key: an operand of `==` or `!=` that is a constructor, and an
index that is a constructor (`t["x"]`, `[.["x"]=1]`), are compile errors.
A string literal, in parentheses or not, as an operand of `==` or `!=`, is a
compile error that points to `is.deep`.
A string literal as an operand of `??` or `!?`, or as the head or a case of
a [`match`](#match), is written in parentheses, `("el")`: a bare one is a
compile error, against the slip of comparing a tag with a text (see
[Equivalence](#equivalence)).
A piece of a string is compared with a literal as `s[i, j] ?? ("el")`.

Examples:

```
val s = data.copy("hello")      ;; a mutable string
set s[0] = 'H'
set s[+] = '!'
set s ++= " bye"
print(s, #s, s[1])               ;; --> Hello! bye   10   101
print(s ?? ("Hello! bye"))          ;; --> true
print(s[1, 3] ?? ("el"))           ;; --> true
print(is.order(s, "Hi"))            ;; --> :lt
set "abc"[0] = 'x'               ;; ERROR: invalid set : constant bytes
s ?? "x"                        ;; ERROR: unexpected string literal : use ("x")
s == ("x")                      ;; ERROR: unexpected string literal : use `is.deep`
s < "x"                         ;; ERROR: invalid comparison : use is.order
```

## Table

The `table` reference type represents [Lua tables][lua-types] with indexes of
any type.

A table constructor `[ * ]` receives a list `*` of key-value assignments:

```
Table : `[´ Key_Val* `]´
Key_Val : `.´ `[´ Expr `]´ `=´ Expr  ;; computed key
        | [`.´] ID `=´ Expr     ;; field (a tag key)
        | Expr                  ;; positional index
```

A computed key is the index of the [indexing](#indexing) with no table,
`.[k]=v`, as in `[.[1]="a", .[:a.b]=2, .[k]=3]`; a field `x=1` may also be
written `.x=1`.
A nested positional table stays `[[1,2], [3,4]]`, and `[[k]=v]` is the
error `invalid table : expected '.[k]=v'`, as is the `@k=v` of earlier
versions.

A key is matched by value for numbers, booleans and tags, and by identity for
every reference: a string, a table (a vector or a tagged one included), a
function, and a task.
Two strings with the same bytes are two keys, so that a key made by a
conversion is not found by another conversion of the same value:

```
pin t = []
set t[to.string(10)] = :ten
print(t[to.string(10)])       ;; --> nil (another string)
set t[to.tag("10", :name)] = :ten
print(t[to.tag("10", :name)])  ;; --> :ten (the same tag)
```

A dictionary by text is keyed by tags, with `to.tag(s, :hash)`.
A text that names a key is converted to a tag once, where it enters the
program (read from a file, a command line, or another library), and the tag
is kept and used from then on, instead of converting the text at each access:

```
val key = to.tag(path, :hash)      ;; once, where `path` comes in
set images[key] = load(path)
...
draw(images[key])                    ;; the tag, with no conversion
```

Like [table constructors in Lua][lua-table], it accepts assignments in three
formats:

- `@(e1)=e2` maps key/index `e1` to value `e2`
- `id=e` maps the tag `:id` to `e` (same as `@:id=e`).
  The name may be a keyword, as in `[loop=true]` or `[skip=true]`.
- `e` maps numeric index `i` to `e` (same as `@(i)=e`), where `i` starts at `0`
  and increments after each assignment

A table is also a vector if it contains numeric indexes starting from `0` with
no [holes][lua-sequences].
With holes, the length `#` is any border, as in Lua: a sequence has no holes.

If the last positional entry is a call or the variadic `...`, then all of its
values are entries of the table.

[lua-sequences]: https://www.lua.org/manual/5.4/manual.html#3.4.7

Examples:

<!-- exs/val-03-table.atm -->

```
val k = "idx"
pin t = [      ;; all 3 formats:
    .[k] = 10,   ;; same as [ .[k]=10, .[:v]="x", .[0]=20, .[1]=30 ]
    v = "x",
    20, 30
]
print(type(t))              ;; --> :table
print(t[k], t.v, t[1])        ;; --> 10, x, 30
```

<!-- exs/val-02-vector.atm -->

```
pin vs = [1, 2, 3]      ;; a vector of numbers
print(vs[1])             ;; --> 2
print(vs ?? :table)     ;; --> true
set vs[#vs] = 4        ;; [1, 2, 3, 4]
```

[lua-table]: https://www.lua.org/manual/5.4/manual.html#3.4.9

### User Types

A table constructor may also be prefixed with a [tag](#literals) to represent
an user type:

```
User : TAG Table
```

The tag goes in the header of the new table, and not in one of its keys (see
[Hierarchical Tags](#hierarchical-tags)).

Examples:

<!-- exs/val-04-users.atm -->

```
pin p = :Pos [         ;; a tagged table:
    x = 10,             ;; tag(p) is "Pos", the keys are only x and y
    y = 20,
]
print(p ?? :table)      ;; --> true
print(p ?? :Pos)        ;; --> true
```

To choose a function by the type of a value, declare it as an open function,
in [clauses](#clauses), one per tag.
Alternatively, keep the functions in a table indexed by tags, and index it
with the tag of the value.
The same holds for [tasks](#tasks):

```
pin AREA = []                               ;; tag -> function
set AREA.Circle = func (s) { 3 * s.r * s.r }
set AREA.Rect   = func (s) { s.w * s.h }

func area (s) {
    AREA[tag(s)](s)                        ;; chooses by the tag
}

print(area(:Circle [r=1]))                  ;; --> 3
print(area(:Rect [w=2, h=3]))               ;; --> 6
```

A new type adds its entry to the table, in its own file, with no change to
`area`.

See [Ambiguities](#ambiguities):
    `:X` ⏎ `[]` reads as two statements `:X ; []` (not constructor `:X []`).

### Constants and Frozen Values

A value that nothing may write into is a *constant* or a *frozen value*,
two of the three states of a table or a string:

| State | How it is born | Written again? |
|---|---|---|
| mutable | `[...]`, `data.copy(v)`, an operation, as `a ++ b` | (it is) |
| frozen | `data.freeze(x)`, in place | yes, after `data.unfreeze(x)` |
| constant | `&[...]`, a string literal, the libraries, a frozen function | never |

A constant is born so, and never made: no value of the program becomes a
constant.
A frozen value is not a constant: `&` refuses it, and a frozen function
does not read it by name.

```
Const : `&´ Table               ;; a constant table
      | TAG `&´ Table
      | `&´ Expr                ;; checks that the value is a constant
```

#### Constant Tables

A table constructor prefixed with `&` makes a *constant table*.
Its entries are evaluated, and each key and each value must be static
(`nil`, a boolean, a number, a tag, a clock) or a constant: a string
literal, a constant table, or a frozen function.
A constructor written directly as an entry is a constant too, as in
`&[[0,1], [1,0]]`.
Any other value raises an error, as `invalid constant : mutable table at [0]`
(or `mutable bytes`, `frozen table`, `open function`, and the like).

A constructor of literals only (`nil`, booleans, numbers, also negative, as
`-1`, clocks, tags, string literals, and such constructors) is one table per
place in the code, built the first time it is evaluated, and each evaluation
gives that same table.
It belongs to the program, as a tag or a string literal: it follows no
block, and a `pin` only refers to it, as a `val`.
A field read by the name of the constant, as `K.x`, has no search, and a
number or a boolean is read as if it was written there.

A constructor with entries computed at run time, as `&[f(), x]` or
`&[area=area]`, makes a new constant table at each evaluation, which is
dynamic, as any table (see
[Lexical Memory Management](#lexical-memory-management)): unpinned, it is
released by its counts; pinned, or held by a pinned table, it belongs to
that block.

Like any table, a constant table is compared by identity: `&[1] == &[1]` is
`false` for two constructors.

A constant table gets its tag only in its constructor, `:Pos &[x=1]`: a
`tag(k, :T)` raises `invalid tag : constant table`.
Any write raises `invalid set : constant table`: a `set` of a key, `[+]`,
`[#]`, and the functions of [`vector`](#vector).
The one write accepted is of the function a key already holds, which changes
nothing: a [clause](#clauses) of a function of a library, as
`var func to.string (v :T)`, extends that function in place.

A constant table is a primary expression: `&[1, 2] -> f` is `f(&[1, 2])`,
and `f <- &[1, 2]` is `f(&[1, 2])`.
It is also a call argument with no parentheses, as a table is:
`f &[1, 2]` is `f(&[1, 2])`, and `f :Pos &[x=1]` is `f(:Pos &[x=1])`.
Only the constructor is: `f &x` and `f &(e)` are errors, as a binary `&`
(the bitwise and is [`bit.and`](#bit)).

A *frozen function* has no [native code](#native-literals), and every name
that it reaches, a global read by name or a local that it captures, is a
`val` declared with a known constant: a literal, a constant table
constructor, a frozen function, a standard module, or an `&` expression.
A closure whose captures are all such `val`s is frozen too:

```
func scale (k) {
    val n = 10
    \(v) { v * n }             ;; frozen: `n` is a `val` of a literal
}
val m = &[f=scale(2)]           ;; OK
```

The functions of the libraries are frozen, except those of
`to` and `print`, which are open (see [Clauses](#clauses)): `print` writes
each value by the open `to.string`, so a function that calls it is not
frozen; `raw.print` and the functions of `raw.to` are their frozen forms.
The tables of the standard modules are constants (`math`, `string`,
`vector`, `os`, `io`, `iter`, `to`, `is`, `data`, `bit`), as is `raw`, and
`_G` is not.

#### Checking

The form `&e`, with or without parentheses, only checks that the value of
`e` is static or a constant, and is that value; nothing changes.
Any other value raises an error, as
`invalid '&' : expected constant : got mutable table`
(or `frozen table`, `mutable bytes`, `open function`, and the like).
For a function written in place, as `&\{ it * n }` or `&func (x) {...}`,
the compiler knows the answer, and an open function is a compile error
that names the first name that opens it:
`invalid '&' : expected constant : got open function : 'm' is not a constant`
(or `native code`).
A global name declared with `&` holds a constant for the frozen functions
that use it, as in `val geo = &import "geo.atm"`.
To check the result of a pipe, use a call or a name:
`&f(x)`, not `&x->f` (see [Pipes](#pipes)).

A `&` is always this prefix: there is no binary `&` (the bitwise and is
[`bit.and`](#bit)), and a `&` that starts a line starts an expression, as
`&[2]` in `val k = 1` ⏎ `&[2]`.

#### Freezing

The function `data.freeze(x)` freezes the value of `x` in place, and gives
it: a mutable table or string becomes frozen, with the tables and the
strings inside it, if they form an *exclusive tree*: each of them has a
single reference (the table that holds it, or, for `x`, the name or the call
that gives it), and the other values inside are static, constants, or frozen
functions.
A frozen value inside, as one that an earlier `data.freeze` gave, is taken
into the tree.
The table keeps its tag, its block, and its `pin`.
A static value, a constant, and a frozen value (also a part of one) are left
as they are.
Any other value raises an error: `invalid freeze : shared table`,
`invalid freeze : shared bytes at [0]`, `invalid freeze : open function at
.f`, and the like.

The function `data.unfreeze(x)` gives the writing back, in place, on the
same exclusive tree; the constants inside stay constants.
It takes only the value that `data.freeze` froze: a part of a frozen value
stays frozen while the value is (`invalid unfreeze : part of a frozen
value`).
A constant is refused (`invalid unfreeze : constant table`), and a static or
mutable value is left as it is.

A frozen value refuses every write, as a constant
(`invalid set : frozen table`).
The freeze exists for one case: data built at run time that is read for a
while, by several readers, with no copy, and that is written again
afterwards.
A table that is never written again is a constant table, `&[...]`, or a
plain table.

Examples:

```
val dirs = &[[0,1], [1,0], [0,-1], [-1,0]]
print(dirs[1][0])                 ;; --> 1
val p = :Pos &[x=1, y=2]
set p.x = 10                    ;; ERROR: invalid set : constant table
val x = 10
val kx = &[x]                   ;; a new constant table at each evaluation
val ks = &[[x]]                 ;; OK: the inner constructor is a constant
val t = [1]
val kt = &[t]                   ;; ERROR: invalid constant : mutable table at [0]
val ct = &kx                    ;; checked: `kx` is a constant
val cs = &t                     ;; ERROR: invalid '&' : expected constant ...

import data
var map = [[0, 1], [1, 0]]
data.freeze(map)                ;; frozen in place
set map[0][0] = 1                 ;; ERROR: invalid set : frozen table
data.unfreeze(map)
set map[0][0] = 1                 ;; OK
val s = [1]
val ss = [s]
data.freeze(s)                  ;; ERROR: invalid freeze : shared table
```

## Function

The `function` reference type represents [Lua functions][lua-function].

The basic constructor creates an anonymous function with a list of parameters
and an execution block:

```
Func : `func´ [TAG] `(´ ID* [`...´] `)´ Block
```

The optional [tag](#hierarchical-tags) is the tag of the new function, which
cannot change.
The parameters is a list of [identifiers](#identifiers) with an optional
variadic symbol `...` at the end.
The parameters are immutable as if they were `val`
[declarations](#local-variables).
The [block](#blocks) is a sequence of expressions.

Examples:

<!-- exs/val-05-function.atm -->

```
pin f = func (x, y) {     ;; function to add arguments
    x + y
}
print(type(f))      ;; --> :function
print(f(1,2))       ;; --> 3
pin h = func :Add (x, y) { x + y }
print(tag(h), h ?? :Add)    ;; --> :Add, true
```

Atmos also provides conventional [prototype declarations](#prototypes) for
functions and [tasks](#tasks).

### Lambda

Atmos also supports an alternative lambda notation to create functions:

```
Lambda : `\` [TAG] [ID | `(` ID* `)´] Block
```

There are three variations of lambdas, each with an optional tag after `\`
(e.g., `\:T { <body> }` is `func :T (it) { <body> }`):

- `\(<ids>) { <body> }`:
    equivalent to `func (<ids>) { <body> }`
- `\<id> { <body> }`:
    equivalent to `\(<id>) { <body> }`
- `\{ <body> }`:
    equivalent to `\(it) { <body> }`

Note that the lambda notation is also used in [conditionals](#conditionals) to
communicate values across blocks.

Examples:

<!-- exs/val-05-function.atm -->

```
pin g = \{ it + 1 }     ;; function to increment argument
print(g ?? :function)   ;; --> true
print(g(f(1,2)))        ;; --> 4
```

See [Ambiguities](#ambiguities):
    `\-` reads as `\(a,b){ a - b }` (not `\(a){ -a }`).

[lua-function]: https://www.lua.org/manual/5.4/manual.html#3.4.11

## Tasks

Tasks have three associated reference types:
    a `task` prototype,
    an `xtask` instance, and
    a `tasks` pool.

```
Task  : `task´ `(´ ID* [`...´] `)´ Block
Tasks : `tasks´ `(´ [Expr [`,´ Expr]] `)´

Spawn : `spawn` [At] [TAG] Expr `(´ Expr* `)`
      | `spawn` [At] [TAG] Block

XTask : `pub´
```

A `task` prototype specifies an execution body and follows the same rules of
[function constructors](#function).

The `tasks` constructor creates pool of tasks, which groups related tasks as
a collection.
The optional numeric argument specifies that it holds at most `n` tasks.
If the limit is omitted, the pool is unbounded.
If the pool becomes full, further spawns fail and return `nil`.

The optional second argument is the order of the pool, a function
`f(new, old)` that tells whether a new task goes before an old one.
A new task goes before the first task `old`, from the start, for which
`f(new, old)` is true, and at the end if there is none.

A new task enters its pool when its first step ends (its first `await`),
at the place that `f` gives: `f` sees it initialized, with the
[fields](#fields) that its body set.
Until then, only the task itself can tell that it is not in the pool: a
[loop](#loop) over the pool, `#ts` and `emit @ts` do not see it.
A task that ends in its first step never enters the pool.
It still belongs to the pool from the spawn: it counts in the limit, and
it is aborted with the pool.

With no function (`tasks(n)` or `tasks(nil)`), a new task goes at the end:
the pool keeps the order of creation, and so does `\{false}`, while
`\{true}` puts each new task first.
Tasks for which `f` is false keep the order of creation among them.
Any other value is the error `invalid tasks order : expected function`.
An error inside `f` ends the spawn with that error, and the new task stays
at the end of the pool.

[`vector.sort(ts [, f])`](#vector) puts the tasks of a pool in order again:
each task, in the current order, is inserted again by `f`, or by the
function of the pool if `f` is omitted (a pool with no function is left as
it is).
Tasks do not move from one pool to another: a layer is a pool, declared up
front in the order of the layers.

```
val L = [.[:bg]=0, .[:fg]=1]
pin ts = tasks(nil, \(new, old) { L[tag(new)] < L[tag(old)] })
spawn @ts :fg T(1)
spawn @ts :bg T(2)
spawn @ts :fg T(3)          ;; order: 2, 1, 3
vector.sort(ts, \(a, b) { a.z < b.z })    ;; by a field that changed, stable
```

The order of the pool is the order of its [traversals](#emit) and of a
[loop](#loop) over it.
A task spawned into the pool in reaction to an `emit` that traverses the
pool takes its place when the traversal ends.
A `vector.sort` of the pool inside a traversal of it (in reaction to an
`emit`, or in the body of a `loop` over it) leaves the rest of that
traversal undefined.

A `spawn` receives a task prototype or a [block](#blocks), and starts it as a
task instance.
It supports the following formats:

- `spawn T(...)` receives a task prototype and a list of arguments to pass to
  the body about to start.
  The operation returns a reference to the spawned task instance.
- `spawn @ts T(...)` receives an additional pool to hold the task.
- `spawn { ... }` starts a block as a **transparent task** with no associated
  reference.
- `pin t = spawn { ... }` promotes the block to a task with a reference,
  attaching it to the [local](#local-variables) `t`, which may be muted,
  aborted, awaited and aimed at (`emit @t`). Its `pub` is still its owner,
  as in any block (see below).
  The block may also be the value of an outer block that the `pin` holds, as
  in `pin t = if c { <...> ; spawn { ... } }`.
- `spawn @ts { ... }` also promotes the block to a task, which the pool holds.
  As with `spawn @ts T(...)`, it evaluates to the task, or to `nil` if the
  pool is full.

A tag after `spawn` (and after `@ts`) is the [tag](#hierarchical-tags) of
the new instance, which is born with it, before its body runs:
`spawn :L T(...)`, `spawn @ts :L T(...)`, `pin t = spawn :L { ... }`,
`spawn @ts :L { ... }`.
Inside a task, `tag(pub)` gives `:L` already in the first step; with no
tag, the instance takes the tag of its prototype. Inside a block, as `pin t
= spawn :L { ... }`, `pub` is the owner: `tag(t)` is `:L`, `tag(pub)` the
tag of the owner.
Only that instance takes it, not the tasks that it spawns.
A transparent task has no reference, so `spawn :L { ... }` with no `pin` is
the error `invalid spawn : unexpected tag`.
The tag is the instance's when a name, `(` or `{` follows it in the same
line: `spawn :X [T][0]()` spawns `(:X [T])[0]`, a tagged table (see
[Ambiguities](#ambiguities)).

```
task Ship (V) { ... }
pin ships = [
    L = spawn :L Ship(V.l),         ;; tag(ships.L) is :L from birth
    R = spawn :R Ship(V.r),
]
```

Inside a task, `pub` evaluates to the currently running (non-transparent)
task instance: its [fields](#fields) (`pub.x`), its place
(`emit @pub :X`, see [Events at a place](#events-at-a-place)), and the task as
a value (`spawn Kid(pub)`, `tag(pub)`).
Inside a block, as `spawn {...}`, `pub` is its owner, also when the block is
pinned (`pin t = spawn {...}`), and through nested blocks: a block never has
a `pub` of its own. A block that needs one is a task literal:
`pin t = spawn (task () {...})()`.
The same holds for a block in a pool (`spawn @ts {...}`), whose owner is the
task with the `spawn`, not the one that holds the pool.
The block is part of that task, so the pool must be inside the task, and end
with it.
Otherwise, the `spawn` raises the error `invalid spawn : the pool is outside
the task of the block; use a named task`.
A block never outlives its own task, but it may outlive another task that it
only refers to, as `dot` below, whose fields remain while it is in scope
(see [Void Values](#void-values)).
Use `watching dot { ... }` to end the block with it:

```
loop dot in dots {
    spawn @falls {
        watching dot {              ;; until the dot terminates
            await 100ms
            set dot.y = dot.y + 10
        }
    }
}
```

A pinned block keeps its own tag, [labels](#goto) and reference: `t ?? ::x::`,
`data.at(t)`, a `goto` inside it, and its end, `goto ::done::` included, are
the block's, while `pub` inside it speaks of the owner (`pub ?? ::x::`,
`data.at(pub)`).
The keyword `task` only declares a prototype.

Examples:

<!-- exs/val-06-tasks.atm -->

```
pin T = task (n) {          ;; task to await n seconds
    print(pub ?? :xtask)    ;; --> true
    await(n * 1s)
    print "timeout"
}
print(T ?? :task)           ;; --> true
pin t1 = spawn T(1)         ;; fires an instance
print(t1 ?? :xtask)         ;; --> true

pin ts = tasks(2)           ;; `ts` holds at most 2 task instances
print(ts ?? :tasks)         ;; --> true

val t2 = spawn @ts T(2)     ;; `t2` lives in `ts`
print(t2 ?? :xtask)         ;; --> true

spawn @ts T(3)              ;; #ts==2
spawn @ts T(4)              ;; spawn fails

spawn {                     ;; fires a transparent task
    await(15s)
    print "timeout"
}

await(20s)                  ;; the tasks live while the main chunk does
```

A task or pool is always lexically attached to an enclosing block, which on
termination, automatically aborts its owned tasks and pools, in the reverse
order in which they were attached.
A [pin](#pin) declaration explicitly attaches the reference to the
declaration block.
A `val` or `var` that holds an unpinned task or pool also ends it with the
block of the name, unless a block outside adopts it.
By default, an unassigned `spawn` attaches the new task to the enclosing block.

Since a block aborts its tasks when it terminates, a `spawn` that is the last
statement of its block starts a task that is aborted right after its first
reaction, before it awakes from any [await](#await).
This is the compile error
`invalid spawn : task aborted at end of block`, when all of
the following hold:

- The `spawn` has no pool, and its value is not used.
- The `spawn` is the last statement of its block.
  The block may be the body of any construct, such as an `if`, a `loop`, a
  `do`, a branch of a `par`, a task, or the main chunk.
- It is a `spawn { ... }` (a block), whether it awaits or not: one that
  never awaits is a `do` (#204.1b). Or it is a `spawn T(...)` whose task may
  await: `T` refers to a task prototype that is known at compile time and has
  an `await`, a `watching`, a `loop on`, a `par`, a `mute on`, a `stage`, or
  a `solo` (not counting nested functions, tasks, and spawned blocks).

A named task that never awaits terminates in its first reaction, and a
`spawn` that is followed by another statement, such as an `emit`, an `await`,
or another `spawn`, may awake in the meantime.
These are not errors.

A `spawn { ... }` (a block, with no pool) that is the last statement of a
block whose value is used, as in `val x = if c => spawn { ... }`,
`val x = do { spawn { ... } }`, or a case of a `match`, is the compile error
`invalid spawn : a spawn block has no value and dies with its block; hold it
with a 'pin' or a pool`, whether it awaits or not.
With a `pin`, as in `pin x = if c => spawn { ... }`, the block is a task that
the `pin` holds, and a `spawn T(...)` there gives the task, as below.
In any other place that uses its value, as a field (`[a = spawn { ... }]`) or
an argument, a `spawn { ... }` is the compile error `invalid spawn : a spawn
block has no value; use a named task`.

There are two ways out:

- A `pin` outside the block, which receives the task as the value of the
  block and holds it.
- A [pool](#tasks) in the block that should hold the task.

```
task T (id) {
    await(:tick)
    print(id)
}

if x {
    spawn T(:a)             ;; ERROR: aborted at the end of the `if`
}

pin t = if x {              ;; OK: `t` is pinned outside the `if`
    spawn T(:b)             ;; (or a block, `spawn { ... }`)
}

pin ts = tasks()
loop i in 3 {
    spawn @ts T(i)          ;; OK: the tasks live in `ts`
}

emit(:tick)                 ;; --> b, 0, 1, 2
```

A task that is not attached to any block, such as one that a function spawns
and its caller ignores, is [dropped](#pin): it is aborted at once, at the end
of the statement that ignores it.
A task that a function spawns and returns lives if the caller pins it, as in
`pin t = make()`.

The termination of a task is an event, the task itself, in the subtree of
its owner, the enclosing task: it awakes who names the task, as `await t`,
`await T()`, `watching t` and `await @t ::done::`, and who awaits its pool,
as `await :any ts`.
An end that one trail awaits goes only to it, and an end that no one awaits
goes nowhere: a negation `<!p>` sees the end of a task only when it goes to
all.
The end of a task that an [abort](#abort) names, itself or by its pool, is the
same event; any other end by an abort is silent, except for a task taken by
a [`set :out`](#pin).

A transparent task has no own identity and is owned by its enclosing
non-transparent task.
In addition, it delegates its [fields](#fields) (`pub.x`) and
[emit](#emit) operations to its owner.
Since it has no identity, its termination is not an event: unlike a task, it
does not awake an `await` of any kind (not even `await :xtask`).
Only what awaits it by structure goes on, such as the enclosing `par`.
Note that other compound constructs of Atmos, including
[par and watching](#parallel), also rely on transparent tasks internally.


Examples:

<!-- exs/val-07-abort.atm -->

```
task T (i) {
    defer {
        print("aborted " ++ to.string(i))
    }
    await(false)
}
do {
    pin ts = tasks()
    spawn T(1)
    spawn @ts T(2)
    spawn {
        defer {
            print("aborted 3")
        }
        await(false)
    }
    print("exit")
}                       ;; --> exit, aborted 3,1,2
```

### Fields

A task has fields, as a table, which are read and written both internally
and externally:

```
pub.x               ;; inside the task
t.x                 ;; outside, where `t` is a reference to the task
```

The fields live in a table that the first write makes: a field that was
never set is `nil`, and any key indexes a task (`t.x`, `t[k]`), as a table.

Inside the task, `set pub = [...]` replaces the table of the fields whole:
the fields that are not in the new table are gone, and `set pub = nil`
clears them.
Any other value is the error `invalid set : expected table`:

```
task T () {
    set pub = [x=1, y=2]    ;; the fields, at once
    set pub.x = 10          ;; one field
}
pin t = spawn T()
print(t.x, t.y)             ;; --> 10, 2
```

Examples:

<!-- exs/val-08-fields.atm -->

```
task T (n) {
    set pub.v = n
    spawn {
        set pub.v = n*2     ;; refers to the owner's field
    }
    print(pub.v)            ;; --> 20
}
pin t = spawn T(10)
print(t.v)                  ;; --> 20
```

The values that a task terminated with come from an [`await`](#await) of the
task, which returns at once after its end.
As a function, a task gives all of them: after `return (a, b)`, or a body
that ends with `(a, b)`, `await t` gives `a, b`, and `await :any ts` gives
the task and then `a, b`.
For a task of a pool, which is void at its end (see below), the values are
moved to who awaits it: they come out unpinned, as from a block, and may be
pinned there.

A task owns its fields and its final value: an unpinned value that is
stored in a field is [pinned](#pin) with the task, in the block that the task
is attached to, and is reclaimed with the task.
Both remain after the task terminates, for as long as the task is in scope:
they end with the block that the task is attached to.
A task of a pool is in scope only while it lives: its fields and its final
value end with it ([Void Values](#void-values)).
Since the fields are visible wherever the task is, and last as long, they
cannot hold a value that is pinned in the body of the task.
A task creates what it publishes in a field, and refers to it:

```
task Ship () {
    set pub.rect = [x=0, y=0, w=10, h=10]
    val rect = pub.rect     ;; an alias of what the task publishes
    <...>
}
```

## Native

The type `native` represents a value of C, in one of two subtypes:
`native.resource`, a resource with a finalizer, such as an open file, and
`native.pointer`, a bare C pointer.
`v ?? :native` holds for both.

### Native Resource

A native resource is a reference type.
It holds a pointer and a finalizer, which releases the resource
exactly once: when the value is explicitly closed, when it is no longer
referenced, or when its [pin](#pin) block terminates.

Native values are created by libraries written in C.
In the [standard libraries](#standard-libraries), files are native values.

A native value follows the [rules](#pin) of all dynamic values: it is unpinned
when it is created, and is declared with `pin`.
A library may declare that a native value holds another value, as a child
resource holds its parent, with the C function `a_nat_holds(nat, v)`, called
right after the native value is created.
The native value is then born with its floor in the block of the other
value, and keeps a reference to it.
It is always finalized before the value that it holds, wherever each one is
pinned, and takes the value along when it leaves a block as a result.

Examples:

```
do {
    pin f = io.open("/tmp/x.txt", "w")
    print(type(f))          ;; --> :native.resource
    io.write(f, "hello\n")
}                           ;; the file is closed here
```

### Native Pointer

A native pointer is a C pointer held in the value itself, as a light userdata
of Lua: it is a value type, as a number, with no allocation, no finalizer and
no [pin](#pin).
It is created in C with `a_ptr(p)` (`` `:atmos a_ptr(p)` `` in a native
literal), and read with `$x:pointer` or `A_PTR_OF(v)`.
Two pointers are equal if they hold the same address, and a pointer may be a
key of a table.
It has no tag and no kind: the C code that reads it must know what it points
to.
It is not a [place](#events-at-a-place) for `emit` or `await`, and it cannot
be dumped.
What it points to belongs to C: a pointer to memory that C released dangles,
and its address may come back in a new object.

````
```:prelude.c
static int A;
```
val p = `:atmos a_ptr(&A)`
print(type(p))                      ;; --> :native.pointer
print(p == `:atmos a_ptr(&A)`)      ;; --> true
print(`:boolean $p:pointer == &A`)  ;; --> true
````

# EXPRESSIONS

Atmos is an expression-based language in which statements are expressions
that evaluate to a final value.
Therefore, we use the terms statement and expression interchangeably.

The exceptions are the statements that have no value:
[declarations](#local-variables) (`val`, `var`, `pin`, and named `func` and
`task`), [assignments](#set) (`set`), and [`defer`](#defer).
They are only valid as an item of a [block](#blocks) or as the body of a
[conditional](#conditionals) case.
It is a compile error to use them where a value is expected, such as in an
operand or in an argument: `print(val x = 1)`.

The statements that leave a scope, such as `return`, `break`, `skip`, and `throw`,
are valid in any position, even though they never produce a value:
`val v = f() || throw :X`.

All [identifiers](#identifiers), [literals](#literals) and
[values](#types--values) are also valid expressions.

## Chunks

Like in Lua, a sequence of expressions in Atmos is called a
[chunk][lua-chunks], which is their unit of compilation.
A program in Atmos is a chunk, and a block is also a chunk but enclosed by
braces (`{` and `}`):

```
Chunk : { Expr [`;´] }
Prog  : Chunk
Block : `{´ Chunk `}´
```

Each expression in a sequence may be separated by an optional semicolon (`;`).
A sequence of expressions evaluate to its last expression.

A program collects all command-line arguments into the variadic symbol
`...`.

<!-- exs/exp-01-program.atm -->

```
print(1) ; print(2)     ;; --> 1 \n 2
print(...)              ;; --> a, b, c
print(3)                ;; --> 3
```

The main chunk of a program executes as a [task](#tasks).
Hence, it may [await](#await) and it is the root of all tasks in the program.

[lua-chunks]: https://www.lua.org/manual/5.4/manual.html#3.3.2

### Import

A file may also be joined with `import`, as a *module*:

```
Import : `import´ STR
       | `import´ ID {`,´ ID}
```

An `import` of a string is an expression, which evaluates to the *value of the
module*:

```
val geo = import "geo.atm"
```

The file name is relative to the file with the `import`, and the `import` is
only valid in a statement of the outermost block of a file.
A program is split in multiple files only as modules.

An `import` of a name, with no quotes, is a
[standard module](#standard-libraries), such as `iter` or `math`.
As a statement, it declares the name, as a `val`: `import iter` is
`val iter = import iter`, and `import math, vector` declares both.
As an expression, it evaluates to the module, which may take another name:
`val it = import iter`.
Unlike the `import` of a file, it is valid in any block, as any declaration,
and its name is seen only in that block (`do { import math ... }`, or inside
a function).
The imports of a file usually come first, each on its own line, after the
comment that heads the file:

```
;; game.atm: the main loop
import math, to
val data = import "data.atm"    ;; the game's data, a file
val ser  = import data          ;; the standard `data`, under another name
```
An unknown name is a compile error (`invalid import : unknown module 'foo' :
a file is a string, as in import "foo.atm"`), and so is the use of a
standard module that is not imported (`undeclared variable : a standard
module needs 'import math'`).
The name follows the rule of every declaration: it may not be declared twice
in a scope, except as the same module again (an environment and the program
that both `import math`, or two blocks), which is the same value.
The sugar `t[i, j]` of a [slice](#vector) needs no `import vector`.

A module is closed:

- The names of its outermost block are its own, and are not seen by the file
  with the `import`, nor by other modules.
  The same name at the top level of two modules declares two variables.
- It sees only its own names, the [basic functions](#basic-functions) (as
  `print`), those of the [environments](#environments), and `_G`.
  It imports the standard modules it uses, as any file (`import math`).
  It does not see the names of the file with the `import`.
- Its value is the value of the end of its body, as with a block.
  A module that ends with a declaration, an assignment, or a `defer`
  evaluates to `nil`.
  Usually a module ends with a table of what it exports:

```
;; geo.atm
func area (w, h) {
    w * h
}
[area=area]
```

```
;; main.atm
val geo = import "geo.atm"
print(geo.area(2, 3))   ;; --> 6
```

The fields of a module are not checked when the program compiles:
`geo.arae` is `nil`, as with any table.

A name read through its module, as `geo.area`, costs the same as a copy of
it (`val area = geo.area`), if the program only reads the table: no
`set geo.x`, and no other name for the table, as `val g = geo`.

`_G` is a table of the program, which every file sees without a
declaration, and which lives until the program terminates.
It is the place for a value that the modules share with no `import`, as in
`set _G.score = 0`.
`_G.DEBUG` is `true` in a program built with `--debug=on` (see
[Execution](#execution)), and `nil` otherwise:

```
if _G.DEBUG {
    print("debug mode")
}
```

The body of a module executes once, at its first `import`, as a task of its
own, which remains until the program terminates.
An `import` of a module that was imported before evaluates to the same value,
and does not execute its body again.
The top-level blocks, pins, and defers of a module therefore live as those of
the main chunk, and terminate in the reverse order.

The body of a module is an initialization, which never waits: an `await`, a
`par`, an `emit`, a `mute`, a `stage` or `solo`, a `context`, or a statement
made of them (as `watching` or `loop on`) at its top level is an
error.
A wait goes inside a task or a `spawn`, which then lives with the module:

```
;; counter.atm
pin cnt = [n=0]
spawn {
    loop on :tick {     ;; remains alive with the program
        set cnt.n = cnt.n + 1
    }
}
cnt
```

```
;; main.atm
val cnt = import "counter.atm"
emit :tick
emit :tick
print(cnt.n)            ;; --> 2
```

A cycle of imports, as `a.atm` that imports `b.atm`, which imports `a.atm`,
is a compile error, which shows the path of the cycle.

A module is compiled apart from the rest of the program.
When the program is built again, only the modules that changed are compiled
again, which matters for a program with many files.

The C code of a [prelude](#native-literals) is shared with the other files
only if it is a `:prelude.h`.

#### A file as a task

A file may also be imported as a *task*, whose body is the whole file:

```
Import : `import´ `task´ STR
```

`import task "f"` is the same as the task `task (...) { <f> }` written in its
place: it evaluates to the task, it may appear anywhere, and the file sees the
names around it, as the body of any task.

The body runs at each start of the task, with its arguments in `...`, and its
value is the value of the end of the file.
Its names are local to each run: a function takes `val func`.
The imports of the file run only once: their modules go to the top of the file
that has the `import task`, before its statement, also an import inside an
expression, as in `(import "geo.atm").sq`.
The names that receive them are still local to each run, and are a `val` (or a
`var`), not a `pin`: the value of the module already belongs to it.
A file is imported either as a module or as a task, not both, and a task file
cannot import itself (a task that calls itself is a named task).

```
;; play.atm
val geo = import "geo.atm"      ;; runs once
val level = ...
draw(sprites, level)            ;; `sprites` of main.atm
<...>
await :over
score
```

```
;; main.atm
val sprites = <...>
val Play = import task "play.atm"
loop {
    val score = await Play(1)
    <...>
}
```

#### A file as a block

A file may also be imported as a [`do`](#blocks) block, whose body is the whole
file:

```
Import : `import´ `do´ STR
```

`import do "f"` is the same as `do { <f> }` written in its place: it runs
there, once each time that the program passes by it, and evaluates to the value
of the end of the file.
As in a task file, the file sees the names around it, its names are local to
the block, and its own imports run only once.
A `return`, `break`, `await`, `pub`, or `...` in the file is of the function,
loop, or task that has the `import do`.

```
;; intro.atm
draw(logo)                      ;; `logo` of main.atm
watching :key {
    await <2s>
    return(:done)               ;; from the task of main.atm
}
:skipped
```

```
;; main.atm
val logo = <...>
task Intro () {
    val how = import do "intro.atm"
    print(how)                  ;; --> :skipped
    <...>
}
```

A file may be imported both as a task and as a block, but not also as a module.

### Blocks

A block delimits a lexical scope for
[local variable declarations](#local-variables).

When a block aborts or terminates, all [defer statements](#defer) execute, and
all [pin declarations](#pin) abort.

Blocks appear in compound statements, such as [if](#if), [loop](#loop), and
many others.

A block can also be created through an explicitly `do`:

```
Do : `do´ [TAG] Block
   | `do´ `(´ Expr `)´
```

The optional [tag](#literals) identifies the block such that it can match
[escape](#escape) statements.

The `do` keyword may also be used as a call to execute a simple expression as a
statement.

Examples:

<!-- exs/exp-02-blocks.atm -->

```
val v = do {            ;; block prints `:ok` and evals to `1`
    print(:ok)
    1                   ;; `v` receives 1
}

do {
    val a = 1           ;; `a` is only visible in the block
    <...>
}
a                       ;; ERROR: `a` is not declared

do {
    pin t = spawn T()   ;; attaches task T to enclosing block
    <...>
}                       ;; aborts t

do(10)                  ;; innocuous `10`
```

#### Escape

An `escape` immediately aborts the deepest enclosing block matching the given
tag:

```
Escape : `escape´ Expr+
```

The first argument to escape is the [tag](#literals) or
[tagged table](#user-types) to check, and is the head of the values, as in a
[throw](#exceptions) or an [emit](#emit).
The whole block being escaped evaluates to all arguments, the head
included: `escape :X, 1` gives `:X, 1`.

The block tags are checked with the [equivalence operator](#equivalence) `??`,
which also allows to compare them with tagged tables.

The program raises an error if no enclosing blocks match the escape expression.

Examples:

<!-- exs/exp-03-escape.atm -->

```
pin v = do :X {
    escape :X [x=10]
    print("never executes")
}
print(v.x)  ;; --> 10
```

```
val _, a, b =
    do :X {
        do :Y {
            escape :X, "a", "b"
        }
    }
print(a, b) ;; --> a, b
```

```
do :X {
    do :Y {
        escape :Z   ;; error: no matching :Z block
    }
}
```

An `escape` matches blocks dynamically:
it may cross function calls and reach a block in a caller.

### Defer

A `defer` block executes when its enclosing block terminates or aborts:

```
Defer   : `defer´ Block
        | `defer´ `{´ `:exit´ Block `}´
```

Deferred blocks execute in reverse order in which they appear in the source
code.

The body may also be a single section `:exit`, the plain defer:
`defer { :exit {...} }` is `defer {...}`, and mixing code and sections is
an error.
Outside a defer, `:exit` is a plain tag.
To react to a [mute](#mute) of the enclosing task, a block awaits the event
`:mute [b]` that the mute emits, as in the example below.

Examples:

<!-- exs/exp-04-defer.atm -->

```
do {
    print(1)
    defer {
        print(2)    ;; last to execute
    }
    defer {
        print(3)
    }
    print(4)
}                   ;; --> 1, 4, 3, 2

task Music () {
    defer {
        print("stop")
    }
    loop {
        await :mute [true]
        print("pause")          ;; the sound stops while the task is muted
        await :mute [false]
        print("resume")
    }
}
pin m = spawn Music()
mute m(true)        ;; --> pause
mute m(false)       ;; --> resume
                    ;; --> stop, when the program ends
```

### Test

A `test` block behaves like a normal block, but is only included in the program
when [executing](#execution) it with the flag `--test`:

```
Test : `test´ Block
```

Only the `test` blocks of the main program count: those of the main file, as
in `atmos --test geo.atm`, and of its [environments](#environments), but not
those of the [modules](#import) that it imports.
Hence, a module may test itself, its own names included, when it is the main
file, and its tests do not run when another file imports it.
Inside a `test` block, all statements are allowed, as `await` and `emit`.

Examples:

<!-- exs/exp-05-test.atm -->

```
func add (x,y) {
    x + y
}
test {
    assert(add(10,20) == 30)
    assert(add(-10,10) == 0)
    print("All tests passed...")
}
```

## Declarations and Assignments

Atmos mimics the semantics of Lua [local][lua-locals] variables.

Unlike Lua, all variables are resolved when the program compiles:
a name that is not declared is a compile error, and not a global variable.
The variables declared in the outermost block of a file are visible in the
rest of the file, but not in the [modules](#import) that it imports.
For a value with no declaration, there is the table `_G`.

[lua-locals]: https://www.lua.org/manual/5.4/manual.html#3.3.7

### Local Variables

Locals in Atmos must be declared before use, and are only visible inside the
[block](#blocks) in which they are declared:

```
Local : (`val´ | `var` | `pin` [`val´ | `var´]) ID* [`=´ Expr+]
```

A declaration first specifies one of `val`, `var` or `pin` variable modifier.
A `val` is immutable, while a `var` is mutable.
A [`pin`](#pin) attaches its value to the enclosing block, which reclaims
the value when it terminates or aborts.
A `pin` is also immutable (`pin val`) or mutable (`pin var`), and a `pin`
alone is a `pin val`.
A `pin var` may be assigned a new value, which it owns in turn, and the old
one is released.

A `val` or a `var` does not own a [dynamic value](#pin): it refers to a
value that belongs to a block, or holds one that was just created, which it
lets a `pin` adopt.

A name is declared only once in a block and in all the blocks inside it,
before or after: a declaration never hides another one.
The [basic functions](#basic-functions) and the names of the
[environments](#environments) belong to the outermost block, so a program
cannot declare them again.
A [standard module](#standard-libraries) is a name only where a file
imports it (`import math`), as any declaration.
A parameter is a declaration of the body of its function.
The only exception is `_`, a name to discard a value, which may be declared
any number of times.
Blocks side by side may declare the same name.

```
val x = 10
do {
    val x = 20      ;; error: 'x' hides the declaration at line 1
}
val f = \(x) { x }  ;; error: 'x' hides the declaration at line 1
val type = :T       ;; error: 'type' hides a name of the runtime
```

A declaration may specify a list of identifiers, which supports multiple
declarations with the same modifier.

The optional initialization is a list of expressions, which assigns the
initial values to the variable(s).
Like in Lua, if the last expression of the list evaluates to multiple values,
then all of them are considered.

Note that the `val` immutable modifier rejects re-assignments to its name, but
does not prevent assignments to fields of
[reference types](#types--values).

Examples:

<!-- exs/exp-05-locals.atm -->

```
do {
    val a, b, c = 1, 2, 3
    print(a, b, c)      ;; 1, 2, 3
}

do {
    var x = 10
    set x = 20
    print(x)            ;; --> 20
}
print(x)                ;; ERROR: `x` is not declared

do {
    pin t = spawn T()
}                       ;; `t` is aborted

do {
    pin p = [1, 2]      ;; `p` owns the table
    val q = p           ;; `q` refers to it
    val r = [3, 4]      ;; `r` holds an unpinned table, reclaimed with `r`
}

do {
    val y = 10
    set y = 20          ;; ERROR: `y` is immutable
}
```

#### Pin

Every dynamic value belongs to a block: tasks, pools, tables, functions,
native values, and strings made when the program executes.
Static values (nil, booleans, numbers, and tags) are not affected, and
neither is a string literal, which belongs to the program: each literal
is one object, and a `pin` of it only refers to it.

```
do {
    pin s = "ab" ++ "c"
    set G.s = s         ;; ERROR: invalid escape : string pinned at ...
}
do {
    pin k = "abc"       ;; a literal
    set G.k = k         ;; OK
}
```

Two strings compare by content with `??`, and by identity with `==`, and a
string key of a table is matched by identity ([Bytes](#bytes)).

A dynamic value is in one of two states:

- *Pinned*: it is owned by a block, which reclaims it on termination.
- *Unpinned*: it is not owned yet.
  It is the result of a constructor, of a call, or of a block, before it is
  declared or stored.

An unpinned value becomes pinned in three ways:

- When it is declared with `pin`, in the enclosing block.
- When it is passed to a parameter declared with `pin`, in the body of the
  function or task.
- When it is stored in a pinned value, such as in a field of a pinned table
  or in a [field](#fields) of a pinned task.
  It is then pinned in the block of the value that holds it.

The pin is deep: the unpinned values that the value holds are pinned with it,
except those that a name of an outer block holds (see below), which are
only referenced.

A parameter declared with `pin` adopts its argument, as `pin x = x` at the
top of the body would do, and the body reclaims it when it terminates:

```
func save (pin file, data) {
    io.write(file, data)
}                               ;; the file is closed here
save(io.open("out.txt", "w"), "...")
```

A name does not own a value: a `val`, a `var`, a parameter, a loop
variable, and a declaration of a [`where`](#where).
A name refers to a value that is already pinned, or holds an unpinned one.

An unpinned value that a name holds gets a *ceiling*: the block of the name, or
the outermost one, if several names hold it.
The ceiling reaches the unpinned values that it holds, and those that are
stored in it later.
An unpinned value may only be pinned at its ceiling or outside: by a `pin`,
by a parameter declared with `pin`, or by being assigned to a `pin var`.
Otherwise, a block inside could finalize it while the name still sees it,
which raises an error such as `invalid pin : table named at prog.atm:10`,
with the line of the name:

```
func f (o) {
    do {
        pin x = o       ;; ERROR: invalid pin : table named at ...
    }
    print(o[0])          ;; the name `o` would see a void table
}
f([7])
```

A named value that is stored in a pinned value, or that a pinned value holds
when it is pinned, depends on where the holder is.
If the block of the holder is the block of the name or an outer one, the
holder outlives the name, and the value is adopted as an unnamed one: so a
value that arrives through a parameter is adopted as one that is written in
place.
If the holder is inside the block of the name, the value is not adopted:
the pinned value only refers to it, and the name keeps seeing it after the
block of the holder ends:

```
task Item (r) {             ;; `r` is a name
    spawn {
        pin over = \(x, y) { inside(r, x, y) }   ;; refers to `r`
        <...>
    }                       ;; `over` is reclaimed, and `r` stays
    <...>                   ;; `Item` still uses `r`
}
```

So an unpinned value has a window: from its floor, which is the block of what it
holds, to its ceiling, which is the block of who names it.
A value that nobody pins is reclaimed when it is dropped, which is in
practice at the end of the block of its last name.
A `val` of an unpinned value is thus an implicit pin, which a block outside may
still adopt.
A cycle among unpinned values is not reclaimed: the counts never reach
zero, and the cycle leaks.
A cyclic structure must be pinned, by its block or by a pinned value that
holds it.
A recursive closure through a variable is such a cycle (the function holds
the variable, which holds the function): it is declared with `func`, or
with `pin var`.

A parameter of a task is a name as the others, but the task may outlive the
block that spawned it, as a task of a pool of an outer block does.
An unpinned value that already has a name and is given to such a task gets
its ceiling at the block that ends the task: only a holder there, or
outside, may adopt it.
The explicit `pin` is recommended where the moment of finalization matters:
native values, tasks, and pools.
A task that a name holds, as in `val t = spawn T()`, is aborted at the end
of the block of the name, unless a block outside adopts it.

A place that owns its value may be assigned an unpinned one: a variable
declared with `pin var`, a field of a pinned table, and a field of a pinned
task.
A `pin var` is for values that the block creates, and a `var` for values
that it only refers to: a value that already has an owner cannot be
assigned to a `pin var` (`invalid assignment : unexpected pinned value`).
A variable that receives a new value at one point and a value of another
owner at another, such as the result of a call that may give either, is a
`var`.
The new value is pinned in the block of the place, deep, as by a
declaration.
The old value leaves the place, and is finalized when its last reference
goes: at once, if the place held the only one, or later, if an alias or a
task still refers to it, and at the latest at the end of the block of the
place, which is where a cycle is broken.
Until then it stays confined to that block.
Therefore, a value lives while something refers to it, and no cycle leaks:

```
do {
    pin var acc = [0, 0]
    loop {
        <...>
        set acc = [0, 0]        ;; the old table is released at once
    }
}

pin h = []
set h.a = [0]
set h.a.self = h.a              ;; a cycle
set h.a = [1]                   ;; reclaimed at the end of the block of `h`
```

A value that already has an owner cannot be assigned to a `pin`, which would
then own it twice: `invalid assignment : unexpected pinned value`.
For a native value, the moment it is closed is then the moment its last
holder lets it go, which is deterministic but not a point of the text, as
the end of a block is.

The declaration of a [prototype](#prototypes) does not pin it: as a `val`,
its name holds an unpinned function or task, which may leave the block, as
the result of a function that builds it.
`pin func f () {...}` gives it an explicit owner.

When the block terminates or aborts, its pinned values are reclaimed:

- First, tasks and pools are aborted, in the reverse order in which they were
  declared, and interleaved with the [defer](#defer) blocks.
  The tasks and pools that are held by pinned data, and have no declaration
  of their own, are aborted before them.
- Then, tables and functions release what they hold, even if they are part of a
  cycle, and native values release their resources.
  So do the values that they hold and that were pinned with them.

A task of the block may be the one that makes the block terminate, e.g., by
emitting the event that the enclosing task awaits.
Such a task is in the middle of an operation, and can only be aborted when the
operation returns.
In this case, the block waits: its remaining `defer` blocks and pins only
proceed after that task unwinds.
Therefore, finalization always goes from the inside out: a `defer` of a task
executes before the `defer` blocks that its enclosing block declares before
it.

An unpinned value that is dropped is reclaimed at once: a table is released, a
native value releases its resource, and a task or pool is aborted.
A task is dropped when nobody pinned it and no value refers to it any
longer, such as a `spawn` in the middle of an expression whose value is not
used, or the result of a function that its caller ignores.
An unassigned `spawn` that is a statement is implicitly pinned in the
enclosing block, and [cannot be the last statement](#tasks) of that block,
where the task would be aborted at once.

A value cannot escape its block, which would leave a dangling reference after
the block reclaims it.
A place only accepts a value whose block is the same as the block of the
place, or encloses it.
The following operations raise an error such as
`invalid escape : table pinned at prog.atm:10`, with the type of the value
and the line of its pin:

- to assign the value to a variable of an outer block;
- to store the value in a table that is pinned in an outer block, or in a
  field of a task attached outside the block;
- to pass the value in a `throw`, or to `emit` it to tasks that live outside
  the block;
- to spawn a task with the value in a pool that lives outside the block;
- to give the value as the final value of its block, or through a `return`,
  `break`, or `escape` (see below).

A variable that is captured by a function belongs to the block that declares
it, as any other variable.

An unpinned value may hold pinned values: a constructor with a pinned value as a
field, a concatenation of tables that hold pinned values, a function that
captures a pinned value or a variable, a task that receives a pinned value as
an argument.
Such an unpinned value is born with a *floor*, which is the innermost block of
the pinned values it is born with.
It cannot leave its floor, but may be pinned there or in any block inside.
Therefore, a pinned value may be passed inside a constructor to a function,
to a pattern of an [await](#await), or to an [emit](#emit), with no
declaration:

```
pin dlg = <...>
await :close [h=dlg]        ;; the pattern holds `dlg`, with no pin
```

The floor is set when the value is born.
A value that is stored later in an unpinned value must belong to the floor,
or to a block that encloses it, with one exception: an unpinned value that
only its name refers to may receive a value of an inner block, and its floor
rises there, up to the block of its name.
So a function may build a list of values pinned elsewhere, in a loop, and
give it away:

```
pin G = [list = [...]]
func get () {
    val out = []
    loop _, o in G.list {
        set out[+] = o       ;; the floor of `out` rises to the block of `G`
    }
    out
}
```

If another value already refers to it, the store is an `invalid escape`:
that value took the old floor when it was born, and could leave with it.
A value pinned at the top level of the program or of a module is the
exception: it lives until the end of the program, so any value may refer
to it:

```
pin all = [[type = data.copy("orc")]]  ;; top level
func add (ret, v) {             ;; `ret` is also held by the caller
    set ret[+] = [t = v]         ;; OK: `v` lives until the end
}
func get () {
    val ret = []
    add(ret, all[0].type)
    ret
}
```

A pinned value never leaves its block: not as the final value of the
block, nor through a `return`, `break`, or `escape`, which raise
`invalid escape`.
Neither does an unpinned value that holds a value pinned in the block, since
its floor is there.
A block that builds a value to give it away declares it with `val`, and may
pin the temporary values that it uses:

```
pin r = do {
    pin tmp = [...]         ;; temporary, reclaimed here
    val x   = [...]         ;; unpinned, held by a name
    <...>
    x                       ;; leaves the block, and is pinned outside
}
```

A pool of tasks follows the same rule.
A pool that a name holds, as in `val ts = tasks()`, takes its floor from
what its tasks hold (their prototype and their arguments), up to the block of
the name, where it is checked.
Therefore, a function may create a pool, spawn tasks in it, and give it
away:

```
func enemies (n) {
    val ts = tasks()
    loop i in n {
        spawn @ts Enemy(i)
    }
    ts                      ;; leaves the function, with its tasks
}
pin es = enemies(10)
```

Examples:

```
do {
    pin t = [1, 2, 3]       ;; `t` is attached to the block
    pin u = [t, []]         ;; OK: `u` is in the same block, and owns `[]`
    val x = t               ;; OK: an alias in the same block
}                           ;; `t` and `u` are reclaimed

pin out = []
do {
    pin t = [1, 2, 3]
    set out.t = t           ;; ERROR: invalid escape : table pinned at ...
}

func new () {
    val t = [1, 2, 3]       ;; unpinned
    t                       ;; leaves the block
}
pin v = new()               ;; `v` is pinned here

func bad () {
    pin t = [1, 2, 3]
    t                       ;; ERROR: invalid escape : table pinned at ...
}

func f (pin u) {            ;; a function may pin what it receives
    #u
}
f([1, 2, 3])
```

A place of an outer block may refer to a task or a pool of an inner one,
with `set :out`:

```
pin hud = [enemy=nil]               ;; lives for the whole program
do {                                ;; a map
    pin e = spawn Enemy()           ;; the map owns its enemy
    set :out hud.enemy = e          ;; a table outside refers to it
    <...>
}                                   ;; the enemy is aborted, and out of scope
print(hud.enemy ?? ::void::)        ;; --> true
```

The place may be a field or an index of a table, the next index of a
vector (`set :out v[+] = t`), a variable of an outer block, or a field of a
task (`set :out pub.sub = t`).

A pool hides its tasks: a place refers to a task of a pool only with
`set :out`, in any block, also in the block of the pool
(`invalid assignment : task of a pool : expected set :out`), and a
constructor never does (`[t]`, `[k=t]`).
A name refers to it with no mark: a `val`, the variable of a loop, a
parameter, and a capture.
A pool is not an operand of a concatenation
(`invalid concatenation : unexpected pool`), nor of a conversion into a
table, since the table would refer to its tasks: a group of pools is a
table of the pools, and is walked pool by pool.

```
pin enemies = tasks()
pin shots   = tasks()
pin hud = [target=nil]
loop e in enemies {
    if e.hp < 10 {
        set :out hud.target = e     ;; a place: set :out
    }
}
val groups = [enemies, shots]       ;; the pools, not their tasks
```
The assignment has no check of an escape, and the place does not adopt the
task, which still belongs to its block.
The place is never reset: when the block of the task terminates, the task
is aborted, and the place refers to a task that is out of scope.

Only a task or a pool may be referred to in this way
(`invalid set :out : expected task or pool : got table`), and a block must
own it: a `pin`, a pool, or a `spawn` statement
(`invalid set :out : expected pinned task`).
A task has what such a reference needs: a state that tells that it ended,
and an event of its end.
The end of such a task awakes who awaits it anywhere in the program, also
when its block ends and aborts it, and so does the end of a task of such a
pool.
In this case, the event comes after the task and all that it holds ended, and
what the ending block still holds does not awake.
Data that code outside needs is kept in the fields of a task:

```
task Enemy () {
    set pub.hp = 10
    <...>
}
spawn {
    await :focus
    watching hud.enemy {            ;; until the enemy terminates
        loop on :draw {
            draw(hud.enemy.hp)
        }
    }
}
```

#### Unpin

`unpin` takes a value out of its place, a field of a table or a `pin`
variable, which is left with `nil`, and gives it with no owner, along with
what it holds.
A pinned value, or a part of one, may then leave its block with no copy:

```
val name = do {
    pin lvl = level_load(path)
    <...>
    unpin lvl.head.name         ;; the level ends here, its name leaves
}
val t = do {
    pin t = [...]
    <...>
    unpin t                     ;; required, even as the last value
}
```

A pinned value never leaves its block on its own, not even as the value
of the block: the `unpin` is required (`invalid escape` otherwise).
The place must be the only reference to the value
(`invalid unpin : value with more than one reference`): another name, a
closure that captures it, or another field.
What the value holds goes with it on the same terms: what is also
referenced elsewhere stays pinned, and keeps the value in the block
(`invalid escape`).
A task or a pool cannot be taken out (`invalid unpin : expected data`),
nor can a field of a constant or frozen table.
A static value or a literal is taken out as it is.
The place is a field (`t.k`, `t[k]`, `pub.k`) or a `pin` variable; a `val`
or a `var` is a compile error (`invalid unpin : expected pin variable`).

Without `unpin`, a value that leaves is copied: `data.copy(lvl.head.name)`.

#### Void Values

A task ends in two steps:

- It terminates: its body ends, or it is aborted.
  The task is done (`t ?? ::done::`), and `data.status(t)` tells how:
  `:done` at the end of its body, or `:done.aborted` in any other way
  (an [abort](#abort), the end of its block, an error that it threw).
  Both satisfy `data.status(t) ?? :done`.
  While it is in scope, its fields and its final value remain:
  `t.x`, and `await t`, which returns at once.
- It leaves its scope: the block that the task is attached to terminates.
  The task is void (`t ?? ::void::`): its fields and its final value are
  gone, and only a place written with `set :out` may still refer to it.

A task of a pool has both steps at once: its scope is its life, and it is
void when it terminates, with its fields and its final value (which
`await :any` moves out first).
What only the task held goes with it; what something else in the block
also refers to (a table of its fields that another task holds, or a value
of another owner) ends with the pool, as it did before.
Its identity remains: `??`, `tag`, `==`, `emit @t` (which does nothing),
`mute`, `await t` and `watching t` (which end at once).

A pool and pinned data have the second step only: when their block
terminates, a pool is aborted, and data is finalized.

The type of a value is constant: a void value keeps the type of its kind
(a void table is still a `:table`), and a use of what it held is an
error.
Its state is tested apart, with the goto tag `::void::`, reserved as
`::done::` (neither is a valid label): `v ?? ::void::` tests whether any value is void, as
`is.void(v)`.
A void task is done (`t ?? ::done::`), and keeps the status of its end
(`data.status(t)` gives `:done` or `:done.aborted`); a test of any other
label of a void task is an error (`invalid ?? : unexpected void task`).

A reference to a value whose block terminated remains valid, and what the
value held is gone:

- The reference may be compared with `==`, tested with `??`, stored,
  passed, and printed.
  It may be awaited (`await v`, `watching v`, `await :any ts`), which
  returns at once: a task with its final value, which is gone out of its
  scope, a pool as a drained one, and any other value with itself.
- A use of what the value held raises an error, such as
  `invalid access : void table pinned at prog.atm:10`, with the line of the
  pin: the fields and the final value of a task that is out of scope, an
  index, an assignment to a field, a length or an iteration of a void
  table, a length, a concatenation, a conversion or a print of a void
  string, a call of a void function, and an iteration of or a spawn into a
  void pool.

A name may refer to data of a task that it read through a field.
If the task leaves its scope, the name refers to a void value:

```
val bag = hud.enemy.bag             ;; a table that the enemy owns
await :next_map                     ;; the map of the enemy terminates
print(bag ?? ::void::, bag ?? :table)   ;; --> true, true
print(#bag)                         ;; ERROR: invalid access : void table ...
```

#### Where

An expression can be suffixed with a `where` clause to define contextual
locals:

```
Expr : Expr `where´ `{´ Decl* `}´
Decl : ID* `=´ Expr
```

A `where` initializes a list of immutable locals, which are only visible within
the prefix expression and the clause itself.
The declarations have no modifier: the clause [owns](#pin) a value that is
unpinned, and refers to a value that is already pinned.

Examples:

```
val x = (2 * z) where {
    y = 10
    z = y+1
}
print(x)    ;; --> 22
```

### Prototypes

Atmos supports declarations for [functions](#function) and [tasks](#tasks):

```
Proto : [Mod] (`func´|`task`) ID [TAG] `(´ Pars `)´ Block
      | (`func´|`task`) ID {`.´ ID} [TAG] `(´ Pars `)´ Block
Mod   : `val´ | `var´ | `pin´ [`val´ | `var´]
Pars  : [Par {`,´ Par}] [`,´ `...´]
Par   : [Mod] ID [TAG]
```

The optional [tag](#hierarchical-tags) after the name is the tag of the
prototype, as a tagged parameter `x :T` (e.g., `func f :T (x) {...}`,
`val func f :T (x) {...}`, `func m.f :T (x) {...}`, `task T :K (x) {...}`).
A task instance is born with the tag of its prototype.

The optional modifier makes the declaration local to its block, with the
meaning of a [local variable](#local-variables): `val func f` (immutable),
`var func f` (mutable), and `pin func f` or `pin var func f` (owned by the
block).
Without it, the declaration is only valid in the outermost block of a file,
where it declares a constant of the file, as `val func f`.
Inside any other block, or inside a function or task, `func f` without a
modifier is an error: it takes `val`, or `set f = func ...` to assign an
existing mutable variable.
A function that is assigned again is declared with `var func f`.

The first format supports functions and tasks:

- `func f (<pars>) { <body> }`:
    in the outermost block, equivalent to `val f = func (<pars>) { <body> }`,
    with `f` declared ahead
- `val func f (<pars>) { <body> }`:
    equivalent to `val f = func (<pars>) { <body> }`
- `pin func f (<pars>) { <body> }`:
    equivalent to `pin f = func (<pars>) { <body> }`

A declaration does not [pin](#pin) its prototype, unless it says `pin`: its
name holds an unpinned function, which may leave the block, as the result of
a function that builds it.

A parameter is a declaration initialized by its argument, and takes the same
modifiers: `x` or `val x` (immutable, the default), `var x` (mutable),
`pin x` or `pin val x` (the body owns the argument), and `pin var x`.
They may be mixed, with `...` last:

```
func f (var n, pin file, x, ...) {
    set n = n + 1           ;; ok: `n` is mutable
    <...>
}                           ;; `file` is reclaimed here
```

With a modifier, `f` is visible in its own body, such that the function may
call itself.
The same holds for a task, which may spawn or await itself.
Inside the body, `f` is the function itself, not a captured copy.

In the outermost block, the form without a modifier declares `f` ahead,
such that functions may refer to each other regardless of their order.
The function exists from when its declaration executes: code that runs at
a point of the file reaches only names declared before that point, also
through the functions that it refers to, and anything else is a compile
error:

```
func a () { b() }
a()                 ;; error: 'a' reaches 'b', declared after
func b () { 7 }
```

The body of a function bound to a name (`func f`, `task T`, `val f = func`,
a clause) counts where the name is referred to by code that runs; an
anonymous function and a `spawn` block count where they are written, also
for what they do after an `await`.
A second `func f` of the same name is an error, unless it adds a
[clause](#clauses) to `f`.
Inside a function, a declaration takes `val`, which is local to each call:

```
func mk (x) {
    val func g () { x }     ;; local to each call of `mk`
    g                       ;; leaves `mk`
}
```

```
val func fact (n) {
    if n <= 1 => 1 => n * fact(n-1)     ;; calls itself
}
```

The second format declares a field, as in [Lua functions][lua-function]:

- `task t.x.y.f (<pars>) { <body> }`:
    equivalent to `set t.x.y.f = task (<pars>) { <body> }`

Examples:

<!-- exs/exp-06-function.atm -->

```
func add (x, y) {
    x + y
}
print(add(1,2))     ;; --> 3

task T (var x) {
    await :X
    set x = x + 1
    x
}
```

```
pin o = [ v=1 ]
func o.inc (self) {
    set self.v = self.v + 1
}
o.inc(o)
print(o.v)          ;; --> 2
```

#### Clauses

A `var func` or a `var task` is an *open* function: other declarations of the
same name add *clauses* to it, instead of replacing it.
A [tag](#literals) after a parameter, which only a `var func` or a `var task`
takes, says which arguments a clause is for, and a call chooses the clause by
the tags of its arguments:

```
var func area (s :Shape)        { 0 }
var func area (s :Shape.Circle) { 3 * s.r * s.r }
var func area (s :Shape.Rect)   { s.w * s.h }

print(area(:Shape.Circle [r=1]))    ;; --> 3
print(area(:Shape.Rect [w=2,h=3]))  ;; --> 6
print(area(:Shape.Line []))         ;; --> 0 (the clause of :Shape)
```

A clause applies to a call when each of its tagged parameters matches its
argument as `arg ?? :T` (see [User Types](#user-types)): a value with a tag
(a table, a function, a task) by its tag, a tag by itself, and any value by the name of its type (`:number`,
`:table`).
A parameter with no tag accepts any value, and a clause with no tags is the
default.

Among the clauses that apply, the most specific is chosen, comparing the
parameters from the left: a longer tag, then a shorter one, then the name of a
type, then no tag.
A clause counts from when its declaration executes, in any order:

```
var func hit (a :Ship,   b :Rock)   { "ship-rock" }
var func hit (a :Entity, b :Entity) { "entities" }
var func hit (a, b)                 { "other" }
```

A clause enters the function itself, not its name: every path to the function
sees it.
At the top level, a `var func f` declares `f` ahead, as a `var`, which the
first clause opens; the next ones extend it.
A `var func` of a name that is visible extends that function, which may come
from the runtime, and `var func m.f` extends the function in a field, such as
one that a [module](#import) exports:

```
;; shapes.atm
var func area (s) { 0 }
func total (l) { <...> area(s) <...> }
[area=area, total=total]

;; main.atm
val shapes = import "shapes.atm"
var func shapes.area (s :Sq) { s.w * s.w }
print(shapes.total([:Sq [w=3]]))        ;; --> 9: the module sees the clause
```

Only the declaration that creates the function may give its tag
(`var func area :Area (s :Shape) {...}`): a later clause with no tag or the
same tag keeps it, and another tag is an error.
The value is still a function (`type(area)` is `'function'`), and the same one
after each clause.

`to.string` is born open, with its native form as the default clause, which
`print` and `to.stringf` also use.
The table `raw` holds the native form of each function that is open:
`raw.to.string`, the others of `to` (`raw.to.stringf` among them), and
`raw.print`; a native form applies no clause of the program, at any depth
(and `raw` also has `raw.equal`, the identity, which is not the form of an
open function).

```
var func to.string (v :Vec) { "(" ++ v.x ++ "," ++ v.y ++ ")" }
print(:Vec [x=1, y=2])                  ;; --> (1,2)
```

Inside a clause, `super(...)` calls its parent clause: among the clauses whose
every tag is as or more general (the same tag, a dot prefix of it, or no tag),
the most specific that applies.
With no arguments, `super()` passes the parameters of the clause.
For a function born open, the default clause is its `raw` form:

```
var func area (s :Shape.Rect.Sq) { super() + 1 }    ;; area (s :Shape.Rect) + 1
```

`super` and `Super` are keywords: outside a clause, or in the other kind of
clause, they are an error.

[Tasks](#tasks) may also have clauses: `spawn T(...)`, `spawn @p T(...)` and
`await T(...)` choose the task by the arguments.
In a task clause, `Super(...)` is the parent task applied to the arguments,
only as the call of `await` or `spawn`; the arguments are evaluated once.
`await Super()` runs the behavior of the parent inside the child, which may
run it in parallel with its own, or abort it:

```
var task Bad (b :Bad.Walker) {
    par {
        await Super()               ;; all that a :Bad does
    } with {
        loop on :wall {             ;; plus its own reaction
            print(b.name, "turns")
        }
    }
}
var task Bad (b :Bad.Walker.Ice) {
    watching :squished {
        await Super()               ;; a walker, until squished
    }
    <...>                           ;; then its own behavior
}
```

Errors:

- `invalid call : no clause of 'area' for (Shape.Line, number)`:
    no clause applies to the arguments.
- `invalid clause : 'area' already has it`:
    two clauses with the same tags.
- `invalid clause : 'f' is not open`:
    a clause for a function that is not open, as a `func f` (a constant) or
    `print`.
- `invalid clause : 'area' keeps the tag of its creation`:
    a later clause with another tag for the function.
- `invalid super : no parent clause of 'area'`.
- `invalid Super : expected 'await Super(...)' or 'spawn Super(...)'`:
    a `Super(...)` that is not the call of an `await` or a `spawn`.
- `invalid parameter : expected 'var func' for a tag`:
    a tag in a parameter of a `func f`.
- `invalid parameter : unexpected tag`:
    a tag in a parameter of an anonymous function or a lambda.

#### Return

A `return` immediately terminates the enclosing function, aborting all active
blocks:

```
Return : `return´ Expr*
```

The list of return expressions becomes the final result of the corresponding
call.
The list follows the rules for [statement arguments](#statement-arguments).

Examples:

<!-- exs/exp-07-return.atm -->

```
func f () {
    print(1)    ;; --> 1
    return 2
    print(3)    ;; never executes
}
print(f())      ;; --> 2
```

```
func g () {
    return 1, 2
}
func all () {
    return g()      ;; all values of g
}
func one () {
    return (g())    ;; only the first value of g
}
print(all())        ;; --> 1, 2
print(one())        ;; --> 1
```

### Set

The `set` statement assigns, to the list of locations in the left of `=`, the
expression in the right of `=`:

```
Set : `set´ Expr* `=´ Expr+
    | `set´ Expr OP`=´ Expr
    | `set´ `:out´ Expr `=´ Expr
```

The only valid locations are
    [mutable `var` variables](#local-variables),
    [indexes](#indexing), and
    `pub` alone, as the only location with `=`, which replaces the
    [fields](#fields) of the task whole.

The second format is a compound assignment, which updates a single location
with a binary [operation](#operations): `set x OP= e` is equivalent to
`set x = x OP (e)`, but evaluates the location only once.
The valid operators are `+` `-` `*` `/` `//` `%` `++` `&&` `||`.
The exception is `++=`, which changes the value of `x` in place, a table or a
string: on a table, `set x ++= e` puts the entries of `e` into the table of
`x` itself, as `x ++ e` would put them in a new one, each entry stored as by
`set x[k] = v`; on a [mutable string](#bytes), it appends the bytes of `e`.
On any other value, a [slice](#slices) and a pool included, and on a constant
or frozen one (`invalid set : constant table`), it is an error.
The value stays the same, so every name that refers to it sees the change,
and `x` may be a name that cannot be reassigned, such as a `pin`.

The third format, `set :out`, makes a location of an outer block refer to a
task or a pool of an inner block, with no check of an escape (see
[pin](#pin)).

Examples:

<!-- exs/exp-08-set.atm -->

```
var x
set x = 20              ;; OK

pin y = [10]
set y[0] = 20            ;; OK
set y = 0               ;; ERROR: cannot reassign `y`

set x += 1              ;; x is 21
set y[0] *= 2            ;; y[0] is 40
set y ++= [50, 60]      ;; y is [40, 50, 60], the same table

var a, b = 1, 2
set a, b = b, a         ;; swaps a and b
```

## Operations

Atmos provides the [operators](#operators) as follows:

- equivalence: `==` `!=` `??` `!?`
- relational: `>` `<` `>=` `<=`, of two numbers, or of two tags by their
  hierarchy (`:a.b < :a`); any other value is an error (two texts are
  ordered by [`is.order`](#is): `invalid comparison : bytes with bytes :
  use is.order`)
- arithmetic: `+` `-` `*` `/` `//` `%`
- logical: `!` `||` `&&`
- length: `#`
- concatenation: `++` `<++` `++>`

Unary operators (`-`, `!`, `#`, and `&` of a
[constant](#constants-and-frozen-values)) use prefix notation, while binary
operators (all others, including binary `-`) use infix notation:

```
Expr : OP Expr          ;; unary operation
     | Expr OP Expr     ;; binary operation
```

An operation may go on in the next line, which starts with its operator, or
after an operator at the end of a line.
The exceptions are `-` and `&`: at the start of a line they are unary, and
start another expression, but a `-` directly inside `(...)` or `[...]` goes on
with the operation.
A `;` always ends an expression: an operator after it that is not unary is an
error.

```
val x = a
    && b            ;; a && b
val y = a -
    b               ;; a - b
val z = (a
    - b)            ;; a - b
func index (t, v) {
    loop i, x in t {
        if x == v { return(i) }
    }
    -1              ;; the value -1, not `loop {...} - 1`
}
```

Atmos mimics the semantics of standard [Lua operators][lua-operators] for
    (`==` `!=`, by identity on a [string](#bytes)),
    (`>` `<` `>=` `<=`),
    (`+` `-` `*`),
    (`!` `||` `&&`), and
    (`#`).
Note that some operators have a [different syntax](#lua-vs-atmos-subtleties) in
Lua.

The other arithmetic operators follow C:

- `/` is the float division, and always results in a float (`7 / 2` is `3.5`).
- `//` is the integer division, and truncates towards zero (`-7 // 2` is
  `-3`).
- `%` is the remainder of `//`, and has the sign of the dividend (`-7 % 3` is
  `-1`).

A division of integers by zero raises an error.
The exponentiation is the function [`math.pow`](#math), and the bitwise
operations are the functions of [`bit`](#bit), as `bit.and(6, 3)`.

Next, we decribe the operations that Atmos modifies or introduces:
    (`??` `!?`), (`#`), and (`++` `<++` `++>`).
The operations for membership and structural comparison are functions of the
[library `is`](#is).

Examples:

<!-- exs/exp-08-operations.atm -->

```
-(1 + 10)           ;; --> -11
!(true && false)    ;; --> true
#([1,2,3])          ;; --> 3
7 // 2              ;; --> 3
```

[lua-operators]: https://www.lua.org/manual/5.4/manual.html#3.4

### Equivalence

The operators `??` and `!?` ("is" and "is not") check the equivalence between
their operands.
The expression `a ?? b` is true if any of the following is true, each a
function of the library [`is`](#is):

- `is.type(a, b)`: `b` is `type(a)`, or a "dot prefix" of it (e.g.,
  `[] ?? :table`, `1 ?? :number`, `1 ?? :number.integer`); the type of a
  value is constant, and its state is tested with the reserved goto tags
  `::void::` (any value, `is.void`) and `::done::` (a task)
- `is.tag(a, b)`: `b` is "dot prefix" of `tag(a)` (e.g., `:X.Y [] ?? :X`, and
  `f ?? :X` for a function `func f :X.Y (...)`)
- `is.under(a, b)`: `a` is a structural subtype of `b`: `a == b` (e.g.,
  `10 ?? 10`); or tags, `a <= b` (e.g., `:x.y.z ?? :x.y`); or strings with
  the same bytes (e.g., `s ?? ("abc")`); or tables, every field `k=v` of
  `b` has `is.under(a[k], v)`, and the tag of `b`, if any, is a tag of `a`
  (e.g., `[x=1,y=2] ?? [x=1]`)

The function of `??` is [`is.match(v, x)`](#is).

In the last rule, the table `b` works as a pattern: `a` may have other fields.
The tag of the pattern follows the rule of tags, so that a pattern with a tag
also matches its subtypes.
A field of a pattern is a value, not a type: `[x=1] ?? [x=:number]` is false;
a test of the type of a field is written as a filter
(`await :Pt -> filter \{ it.x ?? :number }`).

A tag is not a string: for `s = "List"`, `s ?? :List` and `s ?? :table` are
false, and two strings match only if they have the same bytes, at any depth
(`("x.y") ?? ("x")` is false, `[k="ab"] ?? [k="ab"]` is true).
A string literal as an operand of `??` or `!?`, or as the head or a case of
a [`match`](#match), is written in parentheses: `k ?? ("R")`, `match k {
("R") => ... }`.
A bare one is a compile error (`invalid comparison : unexpected string literal
: use ("R")`): the parentheses make the comparison with a text visible, which
guards against the slip of comparing a tag, as a key `:R`, with the text
`"R"`, which is always false.
Inside a table pattern, as `[k="x"]`, a string needs no parentheses.
A string matches its type: `s ?? :bytes` is true.
The type of a string is `:bytes`, never `:string`: `type(s) == :string` is
always false.
For a value that is itself a tag, both rules of `??` apply: for
`ty = :number.integer`, `ty ?? :tag` is true (its type) and `ty ?? :number` is
also true (a dot prefix of the tag), although `ty` is not a number.
Where a variable may hold a tag, ask the question meant, with
[`is.type`](#is) (`is.type(ty, :number)` is false) or `is.under`
(`is.under(ty, :number)` is true).
A pattern that is a tag matches the tag itself, its subtypes, and any value
tagged with them; a pattern that is a tagged table asks for a table:
`v ?? :List []` is true for `:List [...]` and its subtypes, and false for the
tag `:List` and for a table with no tag.

The operator `!?` is the negation of `??`.

The operator `??` is the single matching mechanism in Atmos:
[`match`](#match), [`await`](#await), [`catch`](#exceptions), and
[`escape`](#escape) all rely on it.

Examples:

<!-- exs/exp-09-equivalence.atm -->

```
\{} ?? :function    ;; --> true
nil ?? nil          ;; --> true
:X [] ?? :X.Y       ;; --> false
[] ?? []            ;; --> true
:P [x=1,y=2] ?? :P [x=1]    ;; --> true
[x=1] ?? [x=1,y=2]  ;; --> false
("ab") ?? :bytes    ;; --> true (the type of a string)
("ab") ?? ("ab")    ;; --> true (the same bytes)
:List ?? :List []   ;; --> false (asks for a table tagged :List)
```

### Length

The operator `#` ("length") evaluates the number of elements in the given
collection.

Atmos preserves the semantics of the [Lua length operator][lua-length], and
adds support for the [tasks type](#tasks).
The length of a [string](#bytes) is its number of bytes.

[lua-length]: https://www.lua.org/manual/5.4/manual.html#3.4.7

Examples:

<!-- exs/exp-11-length.atm -->

```
#([1,2,3])      ;; --> 3

pin ts = tasks()
spawn @ts T(...)
spawn @ts T(...)
print(#ts)      ;; --> 2
```

### Concatenation

The operator `++` ("concat") concatenates its operands into a new value.

For two [strings](#bytes), `a ++ b` is a new mutable string with the bytes of
`a` followed by those of `b`.
A string concatenates only with a string: `"n=" ++ 10` is an error, written
`"n=" ++ to.string(10)`.
One byte is appended to a mutable string in place with `set s[+] = c`, as
`set s[+] = 'c'`, which the error of `++` with a number points to: "invalid
operation '++' : unexpected number : use `set s[+] = c` to append a byte".
A tag is refused too ("invalid operation '++' : expected bytes : got tag"): a tag goes
into a text with `to.stringf("%s", t)`, its name, or `%t`, with its colon
(`to.stringf("hp of %s: %d", :thief, 10)`), and `to.string(t, true)` is
its name alone.

Otherwise, `a ++ b` is a new table with the entries of the tables `a` and
`b`, favoring `b` in case of duplicate keys.
The [vector](#table) of `b` (its keys `0`, `1`, ... with no holes) is put in
sequence after the vector of `a`.
Any other key of `b` stays as it is, an integer after a hole included, and so
it may take the place of an element: `[1, 2] ++ [nil, 5]` is `[1, 5]`.
`++` joins values, not iterators: a function is an error, iterators are
joined with [`iter.chain`](#iter), and `a <++ f` appends the members of one.

The result has the [tag](#user-types) of the operands: the same tag, or the
tag of the one that has a tag.
Two different tags are an error (`:A [1] ++ :B [2]` raises "invalid operation
'++' : different tags :A and :B").

Examples:

<!-- exs/exp-11-concatenation.atm -->

```
"abc" ++ "def"            ;; abcdef
[1,2] ++ [3,4]            ;; [1,2,3,4]
[x=10] ++ [x=1,y=2]       ;; [x=1, y=2]
:P [x=1] ++ [y=2]         ;; :P [x=1, y=2]
```

The result is an unpinned table.
If the operands hold [pinned values](#pin), such as the tasks of a pool, the
result is born with its floor in their block.

The compound assignment `set x ++= e` extends the table or the mutable string
of `x` in place, with no new value (see [Set](#set)).

#### Concatenation in place

The operators `<++` and `++>` concatenate in place: one side changes, and is
the result.
The arrow points to the side that changes:

- `a <++ b` puts `b` into `a`, after what it has, and evaluates to `a`.
- `a ++> b` puts `a` into `b`, before what it has, and evaluates to `b`.

The side that changes is a mutable [table](#table) or mutable
[bytes](#bytes); a [constant or frozen](#constants-and-frozen-values) one, a
string literal included,
and a [slice](#slices) are errors.

With a table on each side, the result has the content of `a ++ b`, with its
keys and its tag, and two different tags are an error.
For a key of both, what enters wins over the side that changes: `b` in
`a <++ b`, as in `a ++ b`, and `a` in `a ++> b`.
A slice of a table and a pool count as a table of their elements.

Otherwise, the other side is any [iterable](#iter) but a number, walked once,
in order, and gives its members, with no keys: an `iter` view, a function, a
string (its bytes), and, into bytes, also a table.
The values of a table, with no keys, are `a <++ iter.v(t)`.
A number is an error, since `t <++ 3` would read as appending `3`: one value
is `set t[+] = 3`, and `0` to `n-1` is `t <++ to.vector(n)`.

The other side is read before the first change, so that both sides may be the
same value (`v <++ v` doubles `v`).
In a table, each entry goes in as by `set a[k] = v`, with its checks.
An error in the middle, as a value that may not escape, leaves the entries
that were stored before it, in `++=`, `<++`, and `++>`; in `++>`, the elements
of `b` that had not moved yet may be lost.
In bytes, a member that is a string gives its bytes and an integer from `0` to
`255` is one byte: `s <++ ["!", 63]` appends `!?`.
As the whole other side, a number is an error here too (`s <++ 65` is not
the byte `A`): one byte is `set s[+] = 65`.

Unlike `set a ++= b` (see [Set](#set)), `a <++ b` is an expression, and takes
any iterable.
Unlike `a ++ b`, no new value is created:

```
val v = [1]
v <++ [2, 3]              ;; v is [1, 2, 3]
[0] ++> v                 ;; v is [0, 1, 2, 3]
[x=1, y=1] <++ [x=2]      ;; [x=2, y=1]
[x=1, y=1] ++> [x=2]      ;; [x=1, y=1]
val langs = ["en"] <++ index -> iter.v
    -> filter(\{ it.texts >= 100 })
    -> map(\{ it.lang })           ;; ["en", ...], with no copy
val s = data.copy("ab")
s <++ "cd"                ;; s is abcd
"xy" ++> s                ;; s is xyabcd
```

`<++` and `++>` have the [precedence](#precedence-and-associativity) of `++`
and associate to the left: `[0] <++ [1] <++ [2]` is `[0, 1, 2]`, and
`a ++> b ++> c` puts `a` in `b`, then `b` in `c`.
As an operand of any binary operator, a call takes parentheses
(`iter.filter(\{ ... })`, not `iter.filter \{ ... }`; see
[Ambiguities](#ambiguities)).

## Indexing

Atmos uses the bracket (`[]`) or dot (`.`) notations to index
[tables](#table):

```
Expr : Expr `[´ Expr `]´        ;; t[e]  t[0]  t[i]  t[:x]
     | Expr `[´ (`#´ | `+´) `]´ ;; t[#]  t[+]
     | Expr `.´ ID              ;; t.x
     | Expr `[´ Expr `,´ (Expr | `#´) `]´  ;; t[i, j]  t[i, #]
```

The brackets hold the index expression, as in `t[i]`, `t[0]`, `t[:x]`,
and `t[i+1]`.
The `[` follows the indexed value in the same line, with or without a
space: `t[0]` and `t [0]` are the same index, and a `[` in a new line
starts another statement (see [Ambiguities](#ambiguities)).
A table after a call with no parentheses is an index too: `f [1]` is
`f[1]`, and a call with a table is `f([1])` or `f <- [1]`.
The dot notation is a syntactic sugar to index tag keys: `t.x` expands to
`t[:x]`.
Finally, the tip markers `#` and `+` refer to the last (`#t-1`) and append
(`#t`) indexes, respectively, since the first index of a vector is `0`.
In an empty vector, there is no last element: reading `t[#]` evaluates to
`nil`, removing it (`set t[#] = nil`) has no effect, and assigning another
value to it is an error.

An `@` is only a place: [spawn pools](#tasks) (`spawn @ts T()`),
[emit targets](#emit) (`emit @t :X`), and the places of an
[await](#await) (`await @t :X`).
A computed key of a [table constructor](#table) is written `.[k]=v`.

The form `t[i, j]` is a [slice](#slices) of the vector `t`, from position
`i` up to `j` excluded, the same as `vector.slice(t, i, j)`.
Both positions are required, and `#` alone, only as `j`, is the end, as
the length of `t`: `t[2, #]` goes up to the last element, and `t[0, #]`
is all of `t` (atmos-slices#19a).
Unlike `t[#]`, the last element, `#` in a slice is the length, as `#t` is:
all but the last element is `t[0, #t - 1]`.
Before an expression, `#` is its [length](#length), as in
`s[#s - #suffix, #]`, the suffix of `s`, or `name[#"prefabs/", #]`.
A slice has no step (`t[i, j, s]` is an error), and it is not a place:
`set t[i, j] = x` is an error, and so is `(i, j)` in a constructor, a pool
or a target.

Atmos mimics the semantics of [Lua indexing][lua-indexing] for tables.
A [string](#bytes) is indexed as a vector of bytes.
A literal is not a prefix of `[`: a string or a table is indexed or sliced
inside parentheses, as in `("abc")[1]`, `("#ff00aa")[1, #]` or
`([10,20])[1]`, and `"abc"[1]` is a syntax error.
Indexing a task reads its [fields](#fields).

Examples:

<!-- exs/exp-12-indexing.atm -->

```
pin t = [ x=1 ]
print(t[:x])        ;; --> 1
print(t.x)          ;; --> 1
print(t.y)          ;; --> nil
```

```
pin v = [ 1 ]
set v[0] = 10        ;; [ 10 ]
set v[+] = 20        ;; [ 10, 20 ]
print(v[#])          ;; --> 20
print(v[0])          ;; --> 10
print(v[+])          ;; --> nil
```

<!-- exs/exp-13-ppp.atm -->

[lua-indexing]: https://www.lua.org/manual/5.4/manual.html#3.2

## Calls

Atmos supports many formats to call functions:

```
Expr : Expr `(´ Expr* `)´
     | Expr Atom ;; single argument with no parenthesis
Atom : STR | TAG | `&[´ | `\` | CLK | NAT       ;; constructor
     | NUM | `nil´ | `true´ | `false´       ;; literal
     | ID {`.´ ID | `[´ Expr `]´}           ;; name, with fields and indexes
```

A call expects an expression of type [func](#function) and an optional list of
expressions as arguments enclosed by parenthesis.
A function declared in [clauses](#clauses) chooses the clause by the tags of
the arguments.

Like in [Lua calls][lua-call], if there is a single argument that is an atom,
then the parenthesis are optional.
An atom is a [constructor](#types--values) (a string, tag,
[constant table](#constants-and-frozen-values), lambda, clock, or native
literal), a number, `nil`, `true`, `false`, or a name, which
may carry fields and indexes, but not a call: `f t.x` is `f(t.x)`, and
`f t[i]` is `f(t[i])`.
A table is not an atom: `f [1]` is the [index](#indexing) `f[1]`, and a
call with a table is `f([1])` or `f <- [1]`; so are `await f([x])` and
`spawn T([x])`.

The argument starts in the same line of the function.
A call with no parenthesis cannot be an operand of a binary operator:
`f x + 1` is an error (`invalid call : use parentheses to disambiguate`),
since it would read as `f(x) + 1` and is easily meant as `f(x + 1)`;
`1 + f x` is also an error, for symmetry.
Write `(f x) + 1` and `1 + (f x)`, which keep the call with no parenthesis,
or `f(x + 1)`. The same holds for an
[await](#await) with no parenthesis: `await x * 1ms` and `1 + await x` are
errors.
There is a single argument, with no commas: in `[a = f x, b = 1]` and in
`g(f x, 1)`, the comma belongs to the enclosing list.
Anything else requires the parenthesis: an operation (`f(x + 1)`, `f(-x)`,
`f(#t)`), a call (`f(g(x))`), and multiple or no arguments (`f(x, y)`,
`f()`).
A name as argument cannot be followed by another argument or call: `f g x` and
`f g()` are rejected with the error `invalid call : expected parentheses`.

The call formats are also valid for the statements `await`, `do`, and
`tasks`.

#### Statement Arguments

The statements `abort`, `break`, `emit`, `escape`, `return`, `skip`, `throw`,
`until`, and `while` take their arguments with no parenthesis:

- The arguments are a list of expressions separated by commas, which extends
  as far as possible: `return x + 1, y` returns two values.
- The arguments must start in the same line of the statement.
  Otherwise, the statement has no arguments, which is only meaningful for
  `return`, `break`, and `throw`.
- Since a list enclosed by parenthesis is an expression, the parenthesis are
  optional: `return (1, 2)` is the same as `return 1, 2`.
- A single expression enclosed by parenthesis has a single value:
  `return (f())` returns the first value of `f()`, while `return f()` returns
  all of them.

Unlike a call, these statements take a list with no parenthesis because they
are the last operation of their expression: nothing follows a `return` in the
same expression, so its list cannot be confused with an enclosing one.

The statement `abort` expects a single argument: `abort t, 1` is an error.
The statement `emit` takes a list, as `throw` does: `emit :X, 1` emits the
head `:X` and the value `1` (see [Emit](#emit)).
The statement `skip` expects at most one argument, a condition:
`skip` and `skip()` are the same, and `skip a, b` is an error.

Examples:

<!-- exs/exp-14-calls.atm -->

```
print(1,2,3)    ;; --> 1 2 3
print "Hello"   ;; --> Hello
print :ok       ;; --> :ok
type([])         ;; :table
print x         ;; same as print(x)
print t.x       ;; same as print(t.x)
```

See [Ambiguities](#ambiguities):
    `f` ⏎ `(x)` reads as two statements `f ; (x)` (not `f(x)`);
    `f :X []` reads as `f(:X [])` (not `f(:X)([])`);
    `f [1]` is the index `f[1]` (not `f([1])`);
    `f x + 1` is an error (write `(f x) + 1` or `f(x + 1)`); and
    `f -x` reads as `f - x` (not `f(-x)`).

[lua-call]: https://www.lua.org/manual/5.4/manual.html#3.4.10

### Pipes

Atmos supports yet another format for function calls:

```
Expr : Expr (`<--´ | `<-´ | `->´ | `-->´ ) Expr
```

The pipe operators `<-` and `<--` pass the argument in the right to the
function in the left.
The pipe operators `->` and `-->` pass the argument in the left  to the
function in the right.

Single pipe operators `<-` and `->` have higher
[precedence](#precedence-and-associativity) than double pipe operators
`<--` and `-->`.

If the receiving function is already a call, then the pipe operator inserts
the extra argument into the call either as first (`->` and `-->`) or last (`<-`
and `<--`).

A [prefix](#precedence-and-associativity) operation and a single pipe
go in parentheses, which say what the prefix applies to: `-x->f` is an
error, written as `(-x)->f` or as `-(x->f)`, and so is `f <- -x`, written as
`f <- (-x)`.
A double pipe has lower precedence than a prefix, so `-x --> f` is
`(-x) --> f`.


Examples:

<!-- exs/exp-15-pipes.atm -->

```
f <-- 10 -> g   ;; equivalent to `f(g(10))`
t -> f(10)      ;; equivalent to `f(t,10)`
```

See [Ambiguities](#ambiguities):
    `x<-y` reads as the pipe `x(y)` (not `x < (-y)`).

### Parenthesis

Expressions can be enclosed by parenthesis:

```
Expr : `(´ Expr+ `)´
```

In Atmos, parenthesis have three uses:

- group an operation to increase its precedence
- group comma-separated expressions to create a multi-valued expression
- revert a multi-valued expression into a single value

Examples:

<!-- exs/exp-16-parenthesis.atm -->

```
f ("1" ++ "2")      ;; instead of (f "1") ++ "2"
(1,2,3)             ;; multi-valued (1,2,3)
((1,2,3))           ;; single value 1
```

### Precedence and Associativity

Operations in Atmos can be combined in expressions with the following
precedence priority (from higher to lower):

1. primary:
    - literal:      `nil` `true` `...` `:X` `'x'` `5s` (etc)
    - identifier:   `x`
    - constructor:  `[]` `\{}`
    - command:      `do` `set` `if` `await` (etc)
    - declaration:  `func` `val` (etc)
    - parenthesis:  `()`
2. suffix:
    - call:         `f()` `f ""` `f &[]` `f \{}` `f x` `f 10`
    - index:        `t[i]` `t[e]` `f [1]`
    - field:        `t.x`
    - tag:          `:X()` `:X []`
3. inner pipe:
    - single pipe:  `v->f` `f<-v`
4. prefix:
    - unary:        `-x` `!v` `#t` `&e` (not with a single pipe)
5. infix:
    - binary        `x*y` `r++s` `a || b`
6. outer pipe:
    - double pipe:  `v-->f` `f<--v`
7. outer where:
    - where:        `v where {...}`

Prefix operations are right associative, all others are left associative.

The binary operators follow the precedences of C, from higher to lower:

1. `*` `/` `//` `%`
2. `+` `-`
3. `++` `<++` `++>`
4. `<` `<=` `>` `>=`
5. `==` `!=` `??` `!?`
6. `&&`
7. `||`

Examples:

<!-- exs/exp-17-precedence.atm -->

```
#f(10).x        ;; # ((f(10)) .x)
x + 10 - 1      ;; (x + 10) - 1
x + y * 2       ;; x + (y * 2)
a ++ b == c     ;; (a ++ b) == c
- x + y         ;; (-x) + y
x || y && z     ;; x || (y && z)
f :X []         ;; f(:X [])
```

## Conditionals

In a conditional context, [nil](#types--values) and [false](#types--values)
are interpreted as "falsy", and all other values from all other types as
"truthy".

### If

An `if` tests a condition expression and executes one of the two possible
branches:

```
If  : `if´ Expr (Block | `=>´ Lambda) [`else´ Block]
    | `if´ Expr `=>´ Expr [`=>´ Expr]
```

If the condition is truthy, the `if` executes the first branch.
Otherwise, it executes the `else` branch, which defaults to `nil` if absent.

The branches can be either [blocks](#blocks) or simple expressions prefixed by
the arrow symbol `=>`.
The `else` branch is optional.
The truthy block can use the [lambda notation](#lambda) to capture the value
of the condition satisfied.
The test is on the first value of the condition, and a lambda with more
parameters gets the others after it, as a head plus the rest:
`if f() => \(e, a, b) {...}`.

Examples:

<!-- exs/exp-18-if.atm -->

```
val max = if x>y => x => y      ;; max value between `x` and `y`

if f() => \{                    ;; f() is assigned to it
    print("f() evaluates to " ++ to.string(it))
} else {
    print("f() evaluates to 'false'")
}

if g() => \(ok, v) {            ;; g() gives two values, tests the first
    print("g() gives", v)
}
```

### Ifs

An `ifs` tests multiple conditions in sequence, until one is satisfied,
executing its associated branch:

```
Ifs : `ifs´ `{´ {Case} [Else] `}´
Case :  Expr  `=>´ (Expr | Block | Lambda)
Else : `else´ `=>´ (Expr | Block)
```

If no condition is met, the `ifs` executes the optional `else` branch, which
defaults to `nil`.

Like in an [if](#if), branches can be blocks, simple `=>` expressions or
lambdas, and a lambda gets the values of its condition.

Examples:

<!-- exs/exp-19-ifs.atm -->

```
val max = ifs {     ;; exclusive max value between `x` and `y`
    x > y => x
    x < y => y
    else  => throw :error, "values are equal"
}
```

### Match

A `match` tests a head expression against a series of values, until one is
satisfied, executing its associated branch:

```
Match : `match´ Expr `{´ {Case} [Else] `}´
Case :  (Lambda | Expr)  `=>´ (Expr | Block | Lambda)
Else : `else´ `=>´ (Expr | Block | Lambda)
```

If no case succeeds, the `match` executes the optional `else` branch, which
defaults to `nil`.

The tests use `h ?? i`, where `h` is the head expression and `i` corresponds to
each case expression.
A case, or the head, that is a string literal is written in parentheses,
`("hello")`, as an operand of `??` (see [Equivalence](#equivalence)).
In addition, a case can be a [lambda constructor](#lambda), which receives the
head expression and returns the test result.

Like in an [if](#if), branches can be blocks, simple `=>` expressions or
lambdas.
A lambda of a branch receives the head, or the result of the test lambda of
its case.

The head may give many values, as a head plus the rest: the cases test the
first value only, and the lambdas get the others after it.
A test lambda gets all of them, and its result takes the place of the first
value for the lambda of its branch:

```
match f() {                         ;; f() gives :move, dx, dy
    :move => \(_, dx, dy) { walk(dx, dy) }
    \(_, n) { n > 10 } => \(_, n) { print("big", n) }
}
```

Examples:

<!-- exs/exp-20-match.atm -->

```
match f() {
    :table    => print("f() is a table")
    :bytes    => print("f() is a string")
    \{it>10}  => print("f() > 10")
    else      => \{ print("f() is", it) }
}
```

## Loop

Atmos supports loops and iterators as follows:

```
Loop : `loop´ Block                 ;; infinite
     | `loop´ ID Block              ;; numeric infinite
     | `loop´ ID* `in´ Expr Block   ;; data iterator
     | `loop´ ID* `on´ Patt Block   ;; event loop
```

A `loop` executes a block of code continuously until a termination condition is
met.
Atmos supports four loop variations:

1. An *infinite loop* with an empty header, which only terminates from
   [break](#breaks) conditions.
2. A *numeric infinite loop* with a variable that ranges from `0` upwards.
3. An *iterator loop* (`in`) with multiple variables that range according to
   an iterator expression.
   The variables take the values of each step as multiple returns, and
   those with no value are `nil`
   (`loop a, b in iter.zip(F, G) {...}`).
4. An *event loop* (`on`), which awaits an [event pattern](#await) at each
   iteration, with optional variables to capture the values of the event,
   as an `await` gives them (`loop e, dx, dy on :move {...}`).
   [Pipes](#iter) may follow the pattern: the loop iterates over the
   values that come out of them, and terminates when they end, as in
   `loop e on :X -> filter \{ it.v > 5 } -> take(3) {...}`.

The following iterator expression types with predefined behaviors are
supported:

- `:table`:
    ranges over vector indexes and values, and then over the other keys and
    values of a table, in the order they were inserted; the tag of a
    [tagged table](#hierarchical-tags) is not one of its keys; the body may
    assign or clear (`nil`) the keys the table already has, as in Lua, but
    must not create keys, nor move them (`vector.insert`, `vector.remove`),
    which leaves the rest of the walk undefined
- `:bytes`:
    ranges over the indexes and the bytes of a string, each an integer
- `:tasks`:
    ranges over the live tasks of a task pool, in the [order of the
    pool](#tasks), one value per step, the task;
    the body may abort tasks of the pool, which are then not visited, and may
    spawn tasks into it, which are visited only if they take a place after
    the current task; a `vector.sort` of the pool in the body leaves the
    rest of the walk undefined
- `:function`:
    ranges over calls to the given function with no arguments, `F()`, until
    it returns no value or a first `nil`, and calls again after
    `nil, :todo`: the function is an [iterator](#iter)
    (`loop l in io.lines(f) {...}`)
- `(:number,:number)`:
    ranges from the first number up to the second number, which is excluded:
    `(a,b)` has `b-a` iterations, and `(0,#v)` ranges over the indexes of `v`;
    unlike former versions of Atmos, which included it, the end is excluded,
    so a loop from `1` to `n` is `(1, n+1)` (`etc/review-ranges.py` lists the
    ranges of a project to review)
- `(:number,:number,:number)`:
    ranges from the first number towards the second, which is excluded, by
    the third, the step, which may be negative or a float (`(10,0,-2)` is
    `10, 8, 6, 4, 2`, `(0.0,1.0,0.25)` stops at `0.75`);
    a range that the step moves away from is empty, and a step of `0` is an
    error
- `:number`:
    equivalent to `(0,x)` where `x` is the given number, which is the
    number of iterations

A table and a string give a key and a value at each step; a pool, a number
and a range give one value.
- `:nil`:
    raises an error, `invalid loop : unexpected nil` (a numeric infinite loop
    is written `loop i {...}`)

A loop evaluates to `nil` as a whole, unless a [break](#breaks) condition
occurs.

Examples:

<!-- exs/exp-21-loop.atm -->

```
loop {
    await 1s
    print("1 more second elapsed...")
}
```

```
loop i {
    print(i)        ;; --> 0, 1, ...
}
```

```
val x = loop i in (1,4) {
    print(i)        ;; --> 1, 2, 3
}
print(x)            ;; --> nil
```

```
loop i in 3 {
    print(i)        ;; --> 0, 1, 2
}
```

```
loop in 3 {         ;; with no variable: three times
    print("hello")
}
```

```
loop i,v in [10,20,30] {
    print(i,v)      ;; --> (0,10), (1,20), (2,30)
}
```

```
pin f = func (s,e) {
    var nxt = s
    \{
        val cur = nxt
        set nxt = nxt + 1
        if cur>=e => nil => cur
    }
}
loop v in f(5,8) {
    print(v)        ;; --> 5, 6, 7
}
```

<!-- exs/exp-29-every.atm -->

```
loop on 1s {
    print("1 more second has elapsed")
}
```

```
loop e on :X {      ;; <-- (`emit :X [v=10]`)
    print(e.v)      ;; --> 10
}
```

```
loop e on :X -> filter \{ it.v > 5 } {     ;; only the occurrences with v > 5
    print(e.v)
}
```

```
loop i, e on :X -> index -> take(3) {       ;; the first 3 occurrences
    print(i, e.v)                           ;; --> 0 ..., 1 ..., 2 ...
}
```

### Breaks

An `break` immediately escapes the deepest enclosing loop:

```
Break : `break´ Expr*
      | `until´ Expr+
      | `while´ Expr+
```

The loop as a whole evaluates to the values passed to `break`.

A break is lexical:
it must appear inside the loop it escapes, in the same function or task body.
It may cross nested blocks, such as the branches of a [par](#parallel), but
not function calls.

In addition to `break`, Atmos provides `until` and `while` clauses to escape
loops on specific conditions:

1. A `break ...` escapes the loop with the values `...`.
2. An `until <cnd>, ...` is equivalent to `if <cnd> { break ... }`, and an
   `until <cnd>` alone to `if <cnd> { break <cnd> }`.
3. A `while <cnd>, ...` is equivalent to `if not <cnd> { break ... }`.

The values follow the rules for [statement arguments](#statement-arguments).

Examples:

<!-- exs/exp-22-breaks.atm -->

```
var i = 0
loop {
    set i = i + 1
    print(i)        ;; --> 1,2,...,10
    if i == 10 {
        break
    }
}
```

```
val x = loop {
    <...>
    until f()       ;; escapes when f()
    <...>
}
print(x)            ;; value of f()
```

### Skips

A `skip` immediately goes to the next step of the deepest enclosing loop:

```
Skip : `skip´ [Expr]
```

The next step depends on the [loop](#loop) variation:

1. In an infinite loop, the block restarts from the top.
2. In a numeric infinite loop, the block restarts with the variable advanced.
3. In an iterator loop, the block restarts with the next item, or the loop
   terminates if there are no more items.
4. In an event loop, the loop awaits the next occurrence of the event.

A `skip` takes no values, since a step has no value to give: `skip` and
`skip()` are the same.
A `skip <cnd>` is equivalent to `if <cnd> { skip }`, as `until <cnd>` is to a
`break` (see [Breaks](#breaks)); the condition follows the rules for
[statement arguments](#statement-arguments), with or without parentheses,
and a second argument is the error
`invalid skip : expected a single condition`:

```
loop _,t in objs {
    skip (t == me) || (t ?? :L)     ;; if ... { skip }
    ...
}
```

A skip alone never terminates a loop, and does not affect the value of the
loop as a whole.

Like a [break](#breaks), a skip is lexical:
it must appear inside the loop it skips, in the same function or task body.
The blocks between the skip and the loop, such as a [watching](#watching) or
the branches of a [par](#parallel), are aborted, and their
[defers](#defer) execute.

The clauses `until` and `while` are ordinary statements of the block:
a `skip` that executes before them also skips their tests.

Like the other statements that leave a scope, a `skip` is an expression
that is valid in any position: `val x = t.x || skip`.

Examples:

```
loop i in 6 {
    if i % 2 == 0 {
        skip        ;; next item
    }
    print(i)        ;; --> 1, 3, 5
}
```

```
loop e on :X {
    val v = e.v || skip     ;; ignores events with no `v`
    print(v)
}
```

```
var i = 0
loop {
    set i = i + 1
    if i < 10 {
        skip        ;; skips the test below
    }
    until true
}
print(i)            ;; --> 10
```

## Exceptions

An exception `throw` aborts all active enclosing blocks in the stack up to a
matching `catch` clause:

```
Throw : `throw´ Expr*
Catch : `catch´ Expr Block
```

A `catch` executes its body as a normal block but tries to match an occurring
exception with the given expression.
If no exceptions occur, it evaluates to `true` plus the values of its body.
If it catches an exception, it evaluates to `false` plus the values of the
matching `throw`.
Otherwise, it propagates the exception upwards in the execution stack and never
returns.

A `catch` accepts the following exception matching expressions:

- `true`: catches any throw
- `false`: ignores any throw
- `:function`: passes the throw values to the function, which matches if
    returns `true`, replacing the throw values with additional arguments
- otherwise: catches if the first throw value matches with `??`

A `catch` only deals with exceptions:
a [`return`](#return), [`break`](#breaks), or [`escape`](#escape) crosses it
with no interference.

A [pinned value](#pin) cannot be thrown, since its block terminates before
the `catch` receives it.

Errors raised by the language, such as an invalid operation, are also
exceptions, whose value is a string with the error message.

If a `throw` is not caught, the whole program aborts with a stack trace with
the source lines of the calls up to the `throw`.

Examples:

<!-- exs/exp-23-exceptions.atm -->

```
val ok, v = catch :X {
    42
}
print(ok, v)        ;; --> true, 42
```

```
pin ok, x = catch :X {
    throw :X [v=10, msg="error"]
    print("unreachable")
}
print(ok, x.msg)    ;; --> false, error
```

```
func f () {
    throw :X.Y
}
val x =
    catch :X {
        catch :X.Z {
            defer {
                print "ok"
            }
            f()
        }
    }               ;; --> ok (from defer)
print(x)            ;; --> false
```

```
val ok, v = catch \{(true,42)} {    ;; catches any error, transforms into 42
    throw :X
}
print(ok, v)                        ;; --> false, 42
```

An error that no `catch` handles terminates the program with a trace: the line
that raised it, and then the lines of the calls and of the awaits that it
crossed, from the innermost to the outermost:

```
func g () {
    throw :X
}
task T () {
    await 1ms
    g()
}
await T()

;;; error stack trace
==> ERROR:
 |  test.atm:8 (await)
 |  test.atm:6 (call)
 v  test.atm:2 (throw)
==> X
;;;
```

## Task Operations

The [task](#tasks) and [pool of tasks](#tasks) primitives support a number of
operations.

### Abort

An `abort` receives a [task](#tasks) or a [tasks](#tasks) value, and immediately
aborts it:

```
Abort : `abort´ Expr
```

All nested tasks are also aborted.
All nested [deferred](#defer) statements execute.

The `abort` then awakes who awaits the task, or its pool, before the next
statement executes:

- `await t` gives `nil`, `watching t {...}` leaves, and `await :any ts` gives
  the task, with `nil` as its value.
- `abort ts` ends all tasks of the pool first, and then awakes who awaits each
  of them, and `await :all ts`.
- An error, or any other exit, of who awakes comes out of the `abort`, as it
  does from an [emit](#emit).
- A task that is running when it is aborted, as in `abort pub`, ends, and
  awakes who awaits it, when control returns to it.

Only the task or the pool that the `abort` names awakes who awaits it: the
nested tasks do not.
A task that ends with its block awakes no one, except when a
[`set :out`](#pin) took it out of the block.

Who awakes may spawn into the pool again, as in
`loop { await :any ts ; spawn @ts T() }`, so that the pool may not be empty after
an `abort ts`.
In the same way, `loop t in ts { abort t }` also visits the tasks that are
spawned meanwhile, and only ends if they do: `abort ts` visits none of them.

Examples:

<!-- exs/exp-24-abort.atm -->

```
task T () {
    defer {
        print("aborted")
    }
    await(false)
}
do {
    pin t = spawn T()
    abort t             ;; --> aborted
}
```

### Await

An `await` suspends a [task](#tasks) until a matching [emit](#emit) occurs:

```
Await : `await´ Patt [(`until´ | `while´) Expr]    ;; a condition
      | `await´ Patt { `->´ Expr }          ;; pipes after the pattern
Patt  : Bare | `<´ Full `>´                 ;; bare or full patterns
Bare  : [`:any´ | `:all´] Expr
      | [`:any´ | `:all´] Place
Full  : Full `||´ Full                      ;; (4) lower precedence
      | Full `&&´ Full                      ;; (3)
      | `!´ Full                            ;; (2)
      | (`:any´ | `:all´) Expr              ;; (1)
      | [`:any´ | `:all´] Place             ;; (1)
      | `<´ Full `>´                        ;; (1)
      | Expr                                ;; (1) higher precedence
Place : `@´ (ID | `pub´ | `(´ Expr `)´) TAG [`[´ Key_Val* `]´]
```

The bare form accepts one of the following atomic patterns:

- a value or event to match (`:X`, `:X [v]`, `x`, `t.x`), or `false`, which
  never matches
- a clock duration (`1h`)
- a task to spawn (`T()`, `T x`)
- a pool (`:any ts`, `:all ts`)
- an event at a place (`@t :X`, `@t :X [v]`, `:any @ts :X`, `:all @ts :X`),
  as follows in [Events at a place](#events-at-a-place)

An await names what it awaits: `await true`, which matched any event, is
gone, and is the error `invalid await : unexpected true` (also `watching
true` and `<... || true>`), and at run time for a `true` that comes as data.

Like the [argument of a call](#calls) with no parenthesis, the bare pattern is
an atom: `await t` and `await t.x` await the task in a name, like `await(t)`.
Any other expression requires the value form `await(e)`.
As a call with no parenthesis, a bare await cannot be an operand of a
binary operator: `await t.ms * 1ms` is an error, written `await(t.ms * 1ms)`
or `(await t.ms) * 1ms`; and `"x" ++ await e` is written `"x" ++ (await e)`.
Nor can it take a pipe `<-` or `<--` after it: `await T(a) <- &[...]` would
call the result of the task, not pass `&[...]` to it as
`spawn T(a) <- &[...]` does; it is an error, written `await T(a, &[...])`, or
`(await T(a)) <- x` to call the result.

The full combinators (`!`, `&&`, `||`) require the `<...>` form, with angle
brackets (instead of parenthesis) as delimiters.
Like in [expressions](#precedence-and-associativity), the combinators follow
the precedences of C: `!` binds tighter than `&&`, which binds tighter than
`||`.
Inside the `<...>` form, a `>` could also close the pattern: an expression
with `>` is enclosed by parentheses, as in `await <(a > b) || :X>`.
A negation `!p` awakes on an event that does not match `p`, but not
always on the end of a task: an end that one trail awaits goes only to it,
and an end that no one awaits goes nowhere (see [Tasks](#tasks)).

#### Events at a place

An `emit` whose target is a value, as a task or a pool, puts the event at
that place: `emit @t :X` from outside, or `emit @pub :X` from inside the task
(see [Emit](#emit)).
An `await @t pat` awaits an event at the place `t` that the pattern `pat`
takes, as `e ?? pat`.
The pattern is a tag, or a tagged table, in the same line as the place:
`await @t :X`, `await @t :X [v=1]`.
The place is a name, `pub`, or an expression in parentheses
(`await @(g.t) :X`).

A plain pattern sees an event emitted at its task or above it, as always;
a pattern at a place sees an event emitted exactly at that place, not above
it (as by `emit @:global`) and not below it (as by a task inside the place):

```
task T () {
    spawn { await :X }      ;; D: inside t
    <...>
}
pin t = spawn T()
spawn { await @t :X }       ;; F: outside, at the place of t
spawn { await :X }          ;; V: outside, a neighbor of t

;; inside T
emit :X                     ;; D (no target: local to the task)
emit @pub :X                ;; D and F
emit @:parent :X            ;; D and V (a reach, as `@:global` and `@n`)

;; outside T
emit @t :X                  ;; D and F
```

So an emit at a place has two audiences: the inside of the place, as
before, and who awaits at it.
The inside comes first, in the order of the tree, who awaits at the place
from inside it included; then who awaits at it from outside, in the order
of the tree: every one outside sees the place after its reaction.
Only an emit whose target is a value is at a place: with no target, or with
a tag or a number (`@:parent`, `@:global`, `@n`), the event is not seen at
any place.
A task that has the reference of another may emit at it, as a kid that
emits for its parent: `spawn Kid(pub)`, and `emit @up :ready` in the kid.

In a pool, `await @ts pat` awaits an event at the pool itself
(`emit @ts :X`), while `await :any @ts pat` awaits an event at any task of
the pool (`emit @pub :X` in one of them), and gives the task and the
values of the event.
An `await :all @ts pat` holds when the event happened at every task of the
pool that is alive: a task that terminates leaves the pool, and an empty
pool holds at once.

Who awaits at a place sees the event if it lives in the subtree of the task
that holds the place (beyond its pool), where the place is.
A place that a [`set :out`](#pin) took out of its block, or that a
[module](#import) holds, may be awaited anywhere: its events reach who
awaits at it in the whole program.
An event is not kept: one that was emitted before the `await` is not seen,
and a place that terminates leaves who awaits at it waiting, as in
`await <t || @t :X>`.
A [pinned](#pin) event that cannot leave the place (a value pinned in a
block that the holder of the place outlives) reaches only the inside of the
place.

A [native resource](#native) is also a place, one that holds nothing
(a [native pointer](#native-pointer) is not a place):
`emit @b :clicked` reaches only who awaits at it, `await @b :clicked`, as
does `atm_emit_to(b, evt)` from an [environment](#environments).
As with a task, who awaits lives where the place is: in the task whose block
pins the native value, since who awaits holds its reference; an unpinned
native value, or one whose task ended, may be anywhere.
A native value has no labels and no end: one that is closed leaves who
awaits at it waiting.
A pinned event at a native value must be pinned in its block or around it.

A [table](#table) (a [vector](#vector) too) and mutable [bytes](#bytes) are
places in the same way: a passive record receives its own events, with no
task and no id in the event.
Who awaits at it, and who emits at it, hold its reference: in the block that
pins it, or anywhere if unpinned.
Only its identity counts: a table frozen at run time is a place, but a
constant (`&[...]`, a string literal) is not, since it may be one value for
every instance of its code, and a [slice](#slices) is not either:
`invalid emit : unexpected constant`, `invalid await : unexpected constant`.

```
pin doors = [[id=1], [id=2]]
task Door (d) {
    await @d :open          ;; only an event at its record
    print(:opened, d.id)
}
pin ds = tasks()
loop _,d in doors {
    spawn @ds Door(d)
}
emit @(doors[1]) :open       ;; opened 2
```

A [label](#goto) of a task that is *marked*, `::fly:: -> emit` (or `::fly::
--> emit`), is a place to await, by its goto tag: `await @t ::fly::` asks
whether `t` is at `::fly::`, as `t ?? ::fly::` does: it holds at once if so,
and otherwise when `t` crosses the label, or lands in it by a `goto`.
Only a marked label emits: a label with no mark only keeps the position of
the task (for `??` and `data.at`), and crossing it costs no event.
An await at a label with no mark is an error, `invalid await : ::x:: emits
nothing`: at compile time when the task of the await is known there (`pin t
= spawn T()`), else at run time when the await starts (for a pool, for the
tasks in it then).
An explicit `emit @t ::fly::` is the same event as crossing a marked label.
A task already past the label, or one that ended, does not hold:
`await <@t ::fly:: || t>` is "crossed or ended".
A label gives nothing.
The goto tag `::done::` is the end of the task: `await @t ::done::` is
`await t`, and `done` is a label only as the last statement of a task
(see [Goto](#goto)).
A plain `await :fly`, or `await @t :fly`, does not see a label: `:fly` is an
event, also `:done`.

```
task T () {
    ::start:: -> emit
    await :go
    ::fly:: -> emit
    await :land
}
pin t = spawn T()
spawn {
    await @t ::start::      ;; at once: `t` is at `::start::`
    await @t ::fly::        ;; after `:go`
    await @t ::done::       ;; after `:land`, as `await t`
}
```

The pattern is a goto tag only: a path with elements goes to
[`data.at(t, p)`](#goto).
A name that is no label of the task is an error:
`invalid await : ::x:: is no label of the task`.

An explicit event with the name of a label (`emit @pub :fly [1]`) is an
event as any other: it wakes who awaits `@t :fly`, and not who awaits
`@t ::fly::`.
In a pool, `await :any @ts ::fly::` holds when a task of the pool crosses the
marked label, and gives the task and `nil`; the end of a task does not count.
An `await :all @ts ::fly::` holds when every task of the pool that is alive is
at the label, at once if so.

The pattern at a place may be an operand of `&&` and `||`, and take pipes
(`loop e on @t :X -> filter \{ ... }`), but not of `!`.
It is an error in the filter of a `mute`, `solo`, `stage` or `context`,
which see the event by its value.

#### Until and while

A pattern takes a condition in the same line, `until c` or `while c`, as the
last clause: the await awakes with the first event that the pattern matches
and for which `c` holds (`until`) or does not hold (`while`).
In `c`, `it` is the event, as in `-> filter \{ c }`, and so are the names
that the await gives, in `val e = await P until c` and in `loop e on P until
c {...}` (with `n` values, the names take them in order):

```
val e = await :X until it.n > 3         ;; e is the event
val e = await :X until e.n > 3          ;; the same
loop e on :X while e.n == 0 { ... }     ;; each :X with a n not 0
watching :Key until it.key == :Esc { ... }
```

If `c` is a function literal, as `\(_, b) { ... }`, it is called with all the
values of the event, as in `-> filter`, and its result is the condition.
So it names the values after the first one where the await gives no names:

```
watching :hit until \(_, by) { by ?? :Shot } { ... }   ;; emit :hit, by
```

Any other expression is the condition itself, and so a variable that holds a
function is always true: `until f(it)` calls it.
The await gives the event, with all of its values.
A condition is the short form of a filter that is the only pipe, `await :X
-> filter \{ c }`, and it costs less: it is tested when the pattern matches,
with no source and no pipes.
On the next line, `until c` is the exit of a [loop](#loop).
A condition takes no pipe after it (`until c -> f` is `until (c -> f)`), and
none before it: `await :X -> f until c` is an error, written `await :X -> f
-> filter \{ c }`.
Inside `<...>` it is an error; `await <:X || :Y> until c` tests the
event of either one.
The patterns of [solo](#solo), [stage](#solo), [mute](#mute) and
[context](#context) take no condition.

#### Pipes after a pattern

[Pipes](#iter) may follow the whole pattern, as in
`await :X -> filter \{ it.n > 3 }`.
The events that match the pattern are the values of a source, which goes
through the pipes:
the await awakes with the first step that comes out of them, with all of
its values, and the [event loop](#loop) `loop e on P -> ...` iterates over
each one.
While the pipes give no value (`nil, :todo`), the pattern is awaited
again: `await :X -> filter(f)` awakes at the first `:X` for which `f`
holds, and `await :X -> drop(2)` at the third `:X`.
When the pipes end (`nil, :done`, as after a `take`), the await evaluates
to `nil`, and the loop terminates.

A name after `->` that is not declared is a pipe of [iter](#iter)
(`filter`, `map`, `take`, `drop`, `count`...), with no `import`.
A source of `iter` is written in full (`iter.v(t)`).
A lambda as the only argument needs no parentheses (`filter \{ ... }`).

The pipes apply to the whole pattern, not to a part of it:
`await <:X || :Y> -> filter(f)`.
A task or a pool terminates once, and takes no pipes:
`await T() -> f` is an error, and so is `await :any ts -> f`.
The patterns of [solo](#solo), [stage](#solo), [mute](#mute) and
[context](#context), which name events, take no pipes either.

Each step of the source has all the values that the pattern gives, as a
source of [iter](#iter): after `emit :X, 1, 2`, `filter \(e, a, b) {...}`
sees `:X, 1, 2`, and `\{ it }` sees the head `:X`; a `:clock` passes
`dt, late`.
An event `nil` is not seen by the pipes.
The pipes are evaluated once, when the await starts, and their functions
at each event.

An `await` is only valid in the body of a task, which includes the main chunk
and [transparent tasks](#tasks).
It is a compile error to `await` in the body of a [function](#function),
even if the function is called from a task.

When awaking, an `await` evaluates to its matching event values: the head,
which the pattern matches, and the rest (`emit :X, 1, 2` gives `:X, 1, 2`).

A task awakes when an `emit(e)` matches the given await pattern as follows:

| Group     | Pattern       | matches       | returns   |
|-----------|---------------|---------------|-----------|
| Boolean   | `true`        | any event     | `e,...`   |
|           | `false`       | never         | —         |
| Value     | `:T [...]`    | `e ?? pat`    | `e,...`   |
|           | `x`           | `e ?? x`      | `e,...`   |
| Time      | `AsBms`       | timeout       | `late`    |
|           | `:clock`      | clock tick    | `dt,late` |
| Tasks     | `t`           | `t` end       | `v...`    |
|           | `T(...)`      | task end      | `v...`    |
|           | `:any ts`     | any pool end  | `t,v...`  |
|           | `:all ts`     | all pool end  | —         |
| Place     | `@t pat`      | `pat` at `t`  | `e,...`   |
|           | `:any @ts pat`| `pat` at any  | `t,e,...` |
|           | `:all @ts pat`| `pat` at all  | —         |
| Logical   | `!p`          | not `p`       | `e,...`   |
|           | `p1 && p2`    | all subs      | `e1,e2`   |
|           | `p1 \|\| p2`  | any sub       | of `p1` or `p2` |

Here, `e,...` is the event, the head that the pattern matches, and the
values that the `emit` gives after it, and `v...` the final values of a
task.
Note that some patterns may modify the final result:

- Time: `late`: time elapsed past expiry; `dt`: clock tick length
    - The time of an emit passes in pieces: it stops at each instant in which
      a timer expires, so that the timer awakes at its exact time.
      A `:clock` awakes at each piece, with its length as `dt`, and with the
      time that the emit still has to pass as `late`.
      Therefore, it may awake many times for a single emit, such as a frame
      of an environment: the sum of the `dt` is the time of the emit, and
      `late` is `0` in its last piece.
    - A pending `:clock` asks the environment for the time as soon as it can:
      the next deadline is one unit (or a nearer timer), and each wake
      delivers all the time elapsed since the last one as a single emit,
      with no backlog of missed ticks.
      Therefore, a `:clock` makes the program wake as often as the
      environment allows (every millisecond with SDL, and with almost no
      sleep with IUP or the built-in clock); `loop on 16ms {...}` saves the CPU.
    - Time is a whole number of units (see [Types](#types--values)): a time
      to await or to emit with a fraction of the unit is an error.
- Tasks: `v...` are the final values of the task, as a function gives them
  (`return (a, b)` gives `a, b`), and `t` the task of the pool that
  terminated.
  A result that the pattern names is not repeated: `await t` gives only the
  value, and `await :all ts` gives nothing, since it only says that all
  terminated.
  In a pool, the task comes before its value.
  A combination gives the results of the part that holds:
  `await <t1 || t2>` gives only the values, and who needs to know which task
  terminated tests it after.
- Logical: `p1 && p2` gives the first value of each side, in the written
  order (`<:X && :Y>` gives the two heads), and `p1 || p2` all the values
  of the side that holds.

A bare call (e.g., `await T()`, or as an operand `await<T() || :X>`)
[spawns](#tasks) the given task and awaits its termination, evaluating to the
task final value.
The task gives its final value away, as a function call does: the value comes
out unpinned, and is [pinned](#pin) by who awaits, as in
`pin f = await Open()`.
A task that is awaited by its reference (`await(t)`) keeps its final value,
which is then shared with whoever awaits it.
To await the result of a call instead of spawning it, use the value form:
`await(f())` at top level, or `(f())` as a leaf inside `<>`.

A pattern is evaluated eagerly, once, when the await starts, including the
arguments of a spawned call.

An await over the members of a [pool](#tasks) filters the events in which a
member satisfies a predicate, and maps them to that member.
The search is checked again at each event that the pattern accepts, such
as the tick of an environment:

```
task Trap (pingus, zone) {
    val found = \{ pingus -> iter.v -> filter(\(t) { inside(zone, t.pos) }) -> take(1) -> run }
    loop {
        val t = await :tick -> filter(found) -> map(found)
        emit @t :kill               ;; `t` is the pingu that entered the zone
    }
}
```

Examples:

<!-- exs/exp-26-await.atm -->

```
await(false)                    ;; never awakes
await :Key [:escape]            ;; awakes on a :Key :escape event
await 1h10min30s                ;; awakes after the given time
await <:X && :Y>                ;; awakes after both :X and :Y in any order
await <:X || :Y && :Z>          ;; awakes on :X, or after both :Y and :Z
await <!:X>                     ;; awakes on any non-:X event
await t                         ;; awakes when the task `t` terminates
await :X -> filter \{ it.n > 3 } ;; awakes on an :X with field n > 3
await :X -> drop(2)             ;; awakes on the third :X
await 1s -> drop(n-1)           ;; awakes after `n` periods of 1s
await <:X || :Y> -> map \{ tag(it) }   ;; the tag of the first :X or :Y
val n = await :X -> take(3) -> count   ;; 3, after three :X
```

```
spawn {
    val e = await :OK
    print(e)                ;; --> :OK
}
emit :OK
```

```
task T (v) {
    v * 2
}
val v = await T(10)
print(v)                ;; --> 20
```

```
pin ts = tasks()
spawn @ts T()
spawn @ts T()
val t, v = await :any ts    ;; awaits any task to terminate: the task, its value
await :all ts               ;; awaits all tasks (pool drains)
```

An `await :all` over a pool that is already empty is satisfied at once: the
pool has drained.
(The reference waits forever.)
An `await :any` over an empty pool waits, since a task spawned in the pool
later may terminate.

See [Ambiguities](#ambiguities):
    a bare `await :X || :Y` is invalid (combinators need `await<:X || :Y>`).

### Emit

An `emit` broadcasts an event that can awake [awaiting](#await) tasks:

```
Emit : `emit´ [At | `@´ `pub´] Expr {`,´ Expr}
```

It takes the event to broadcast as a head plus the rest, as a
[throw](#exceptions) does: the first value is the head, which is matched
against [await patterns](#await) in suspended tasks, and the others go
along with it, to who awakes (`val e, dx, dy = await :move`).
As in a [call](#calls), a call in the last position gives all its values:
`emit(g())` emits all the values of `g()`.
A time (`emit @:global 10ms`) has results of its own, and the values after
it are ignored.

An event is either several values or a [tagged table](#user-types), each in
its case:

- several values: few values, by position, read at once, with no table
  allocated: `emit :move, dx, dy`, `throw :E, msg`;
- a tagged table: fields with names, a filter in the pattern
  (`await :Key [k=:escape]`), or data that is kept or passed on whole:
  `emit :Key [k=:escape, mod=:shift]`.

The optional target after `@` determines the scope of the broadcast:

- no target: the current task
- `:parent`: parent task, or the pool of the task, if it lives in one
- `:global`: all tasks
- `t: task` or `ts: tasks`: the given task or pool, which is also the
  place of the event (see [Events at a place](#events-at-a-place)); `@pub`
  is the place of the current task
- `b: native`: a [native value](#native-literals), a place that holds
  nothing: only who awaits at it sees the event
- `x: table` or `x: bytes`: a table (a vector too) or mutable bytes, a place
  that holds nothing, as a native value
- `n: number`: `n`th level up in the task hierarchy (`0` = current task);
  the levels are the named tasks and the pools: a `watching`, a `par`, or a
  `spawn {}` around the `emit` does not change the level

A tag or a number is a reach, and a value is a place: only an emit at a
place is seen by who awaits at it (`await @t :X`).
`@:task` is an error: the current task is no target, and `@pub` its place.

From a task in a pool, the pool is the first level up, as for `:parent`, so
that `emit @2 (e)` reaches the owner of the pool, the task whose block holds
it, and not the tasks outside of it.

The filters of an emit follow its path: an emit aimed at a task `t` only
traverses `t` and what it holds, so what is above `t` does not filter it: a
muted pool or [mute](#mute) block, a [stage](#solo) with an active `solo`,
or an enclosing [watching](#watching).
Only a mute of `t` itself silences it.
A [context](#context) follows where the task lives instead: an emit aimed at
a task inside a context applies it, from an emitter inside or outside.

An [exception](#exceptions) that a task raises in reaction to an event goes
up the hierarchy of tasks, but only inside the target of the `emit`: a
`catch` there handles it.
If it leaves the target, it is raised at the `emit`, in the task that
emits, as the exception of a call.
So, with `emit @t (e)`, an exception of `t` goes to who emits, not to who
holds `t`; with `emit @:global (e)`, it goes to who holds the task that
raised it, since every task is inside the target.

An `emit` runs to completion before the statement that follows it: every
task that it awakes reacts, and the reactions that they cause also end,
before the emitter goes on.
So, when some work must happen in a fixed order inside each step of time,
whatever the order in which the tasks were spawned, one task emits an
event per phase, in order:

```
task Pingu () {
    loop on :move { <...> }     ;; first, every pingu moves
}
task Trap () {
    loop on :check { <...> }    ;; then, every trap looks at them
}
spawn Trap()                    ;; spawned first, it still checks after the moves
spawn Pingu()
loop on :frame {
    emit :move
    emit :check
}
```

An `emit` may also end the task that runs it, and what follows the `emit` in
that task is lost.
So an effect that emits to several tasks, one at a time, runs in a task of
its own, in a pool outside them, and not in a function: the ship below drops
a bomb that hits all the ships near it, itself too, and the blast goes on
after its ship ends:

```
pin ships  = tasks()
pin blasts = tasks()

task Blast (x) {
    loop s in ships {
        if math.abs(s.x - x) < 50 {
            emit @s :hit                ;; may end who spawned the blast
        }
    }
}

task Ship (x) {
    set pub.x = x
    watching :hit {
        loop on :bomb {
            spawn @blasts Blast(x)      ;; Blast(x) as a function would
        }                               ;; stop at the ship itself
    }
}
```

An event that is a [pinned value](#pin), or that holds one, can only reach
tasks that live inside the block of the value.
Otherwise, a task could keep the event after the block reclaims it.
Therefore, it is an error to emit such a value to `:global`, to `:parent`,
or to a task attached outside its block.
The exception is a value pinned in the outermost block of the program, in
which all tasks live.

An event is shared by the tasks that receive it, which may keep it after the
`emit` returns.
The values after the head follow the same rules as the head: they are
shared, and the same limits of pinned values hold for each one.
Therefore, no block owns an unpinned value that is emitted: it is reclaimed when
no task refers to it any longer, and a task that receives it cannot pin it.
A task keeps the event in a `val`, as in `val e = await(:X)`.

Examples:

<!-- exs/exp-27-emit.atm -->

```
task T () {
    pin x = spawn X()
    val e = <...>
    emit @:global (e)   ;; global broadcast
    emit (e)            ;; restricted to `T`
    emit @pub (e)       ;; restricted to `T`, and at its place
    emit @x (e)         ;; restricted to `x`, and at its place
}
```

### Mute

A `mute` silences a task or block: what is muted disregards the
[emits](#emit) that match its pattern, and never awakes on them:

```
Mute : `mute´ [`<´ Patt `>´] Expr `(´ Expr `)´
     | `mute´ [Patt] `on´ TAG Block
```

The pattern is an [await pattern](#await) that names the events
silenced: `<:X>` silences only `:X`, `<!:X>` all but `:X`, and no
pattern silences every event, the time included. Before `on` the pattern
may be bare, as in `mute :X on :T {...}`; in the first format it needs
`<` and `>`, since `mute t(b)` is the task and its boolean.

By default, tasks and blocks are not muted, thus reacting to all events.

In the first format for tasks, a mute expects the task and a
[boolean](#types--values), which is handled as follows:

- `true`: the task disregards further emits that match the pattern
- `false`: the task considers further broadcasts again (with no pattern)

The target may also be a [pool](#tasks), as in `mute ts(true)`: the pool is
muted as a whole, also for the tasks spawned into it afterwards.
An emit aimed at a task inside it does not traverse the pool, and is not
silenced, as with a [solo](#solo).

In the second format for blocks, a mute spawns and awaits a block as a
[transparent task](#tasks).
It also specifies a [tag](#literals) to mute the block when matching an
[emit](#emit).
The emit must be in the format `emit(<tag> [<boolean>])`: `true` mutes
the block, and `false` gives it the events back.
An emit aimed at a task inside a muted block does not traverse the block,
and is not silenced, as with a muted pool.

What is muted gets no clock: its timers stop, and go on from where they
were when it is given the events back, with a zero tick that lets them
report again.

A mute emits `:mute [true]` to its target right before silencing it, and
`:mute [false]` right after giving it the events back (after the zero
tick), so that the target may react, as to pause and resume a sound.
For a `mute on` block, the target is the block.
Any mute counts, with or without a pattern, of a task, a pool, or a block,
but only the changes: a target already covered by another mute above it
receives neither event.
The event reaches the whole target, as any [emit](#emit), except what
another mute covers inside it, whatever its pattern.
A [solo](#solo) that captures the events is not a mute and emits neither.
If a reaction to `:mute [true]` terminates or aborts the target, there is
nothing left to silence, but the target still counts as muted, for a
`mute t(false)` to come; if the reaction mutes the target, the mute is an
error.

Examples:

<!-- exs/exp-28-mute.atm -->

```
task T () {
    await :X
    print :ok
}
pin t = spawn T()
mute t(true)
emit :X         ;; event ignored
mute t(false)
emit :X         ;; --> ok
```

```
task Sound () {
    loop {
        val e = await :mute
        print(e[0])          ;; --> true, false
    }
}
pin s = spawn Sound()
mute s(true)
mute s(false)
```

```
spawn {
    mute on :T {
        loop {
            val e = await(:E)
            print(e[0])          ;; --> 1 3
        }
    }
}
emit :E [1]
emit :T [true]
emit :E [2]
emit :T [false]
emit :E [3]
```

```
spawn {
    mute <!:Draw> on :Ok {
        par {
            loop on :Tick {
                print :tick     ;; ignored during :Ok=true
            }
        } with {
            loop on :Draw {
                print :draw     ;; responsive during :Ok=true
            }
        }
    }
}
emit(:Ok [true])
emit(:Tick)         ;; (nop)
emit(:Draw)         ;; --> draw
```

### Solo

A `solo` takes the events that match its pattern: while its block runs,
only the block reacts to them, inside the nearest `stage` above it:

```
Solo : (`stage´ | `solo´) [Patt] Block
     | (`stage´ | `solo´) [`<´ Patt `>´] `,´ (Spawn | Tasks)
```

The pattern is an [await pattern](#await), bare or between `<` and `>`;
with none, every event. Both spawn and await their block as a
[transparent task](#tasks), as a `mute on`. A `stage` lends to the
solos below it the events that match its pattern. A `solo` takes the
nearest `stage` above it in the tree of tasks, which may be in another
task, as a modal that is spawned deep inside what it silences. A `solo`
with no `stage` above it raises `invalid solo : expected enclosing
stage`.

A `mute` and a `solo` are duals: a `mute` silences a task or block that
is known, from outside it; a `solo` is said by the block that will
receive, which needs to know nothing of what it silences.

While a `solo` is active, an emit that traverses its `stage`, and that
matches the patterns of both, only follows the path down to the `solo`,
and then the whole block of the `solo` (its trails, its tasks and the
pools it declares). The rest of the subtree of the `stage` does not see
the event, nor do the trails on the path; outside the `stage`, nothing
changes. An emit that does not traverse the `stage`, as one aimed at a
task below it, is not captured.

The solos of a `stage` form a stack: the most recent one whose pattern
matches the event captures it, and its end gives the events back to the
previous one. A `solo` that captures the time (as `<!:draw>`) stops the
timers outside it, which go on from where they were (the pause of a
game). A clock event is a number, so a `solo` that leaves the time
running excludes it, as in `solo <!:draw && !:number>` (a modal over a
GUI with a clock). A `solo` evaluates to the value of its block.

With a comma, the task or the pool that the command creates is itself the
`stage` or the `solo`, for its whole life, and its reference is kept, as in
`pin m = solo <:key>, spawn Modal()`, which a block around the spawn would
lose:

- `solo, spawn T(...)` and `solo, spawn {...}`: the task takes the events
  from the nearest `stage` above where it lives, until it ends.
- `solo, tasks(n)`: the pool takes them as a whole while it exists, even
  empty, as a `mute` of a pool silences it as a whole.
- `stage, spawn T(...)` and `stage, tasks(n)`: the task or the pool is the
  `stage` of the solos below it.

The stack of a `stage` is ordered by activation: a `solo` that ends leaves
it from wherever it is, and the others keep their order.
A `solo` with no `stage` above where the task would live raises the error
before the task is created.

Examples:

```
spawn {
    stage {
        par {
            loop e on :key {
                print("behind", e[0])    ;; deaf while the modal is open
            }
        } with {
            await :open
            solo :key {
                loop e on :key {
                    print("modal", e[0])
                    until e[0] == :esc
                }
            }
        }
    }
}
emit :key [:a]      ;; --> behind :a
emit :open
emit :key [:b]      ;; --> modal :b
emit :key [:esc]    ;; --> modal :esc
emit :key [:c]      ;; --> behind :c
```

### Context

A context sets a state of a library (a canvas, a layer, a color) while the
code that lives in it runs, and restores it before any other code runs.
A context is a value, `:Context [enter=f, leave=g]`, bound by `context` to a
block or to what a command creates, or defined in place by a `context` block:

```
Context : `context´ [`<´ Patt `>´] Block                        ;; in place
        | `context´ [`<´ Patt `>´] Expr Block                   ;; bound block
        | `context´ [`<´ Patt `>´] Expr `,´ (Spawn | Tasks)     ;; at creation
Enter   : `:enter´ (Block | Lambda)         ;; in the block of a context
Leave   : `:leave´ (Block | Lambda)         ;; in the block of a context
```

In a context value, `enter` sets the state and returns what `leave` needs to
restore it; `leave` receives that value, and is optional.
`context X` binds the value `X`:

- `context X {...}`: the block, which runs as a [transparent task](#tasks),
  as in a [mute](#mute) block.
  What an `await` of the block starts lives in the context too, as in
  `context X { await T(...) }`.
- `context X, spawn T(...)` and `context X, spawn {...}`: the task spawned,
  whose reference is kept, as in `pin t = context X, spawn T()`.
- `context X, tasks(n)`: the pool, and so every task spawned into it.

The identity of a context is its value: tasks, pools and blocks bound to the
same value share one context, and the state is not switched between them.
A value bound again inside itself applies once.

A `context` block defines a context in place, for its own block, which runs
as a transparent task.
Its sections `:enter` and `:leave` give the two functions: `:leave` receives
what `:enter` returned, as `it` or as its parameter (`:leave \(old) {...}`).
They see the variables of the block declared before them.
The context applies from where `:enter` executes: code of the block before it
runs without the state.
`:leave` runs, when the block ends, with its [defers](#defer), in the reverse
order of declaration; a block that ends before its `:enter` runs neither.
Outside the block of a context, `:enter` and `:leave` are plain tags.

The runtime calls `enter` before it resumes a task or block that lives in the
context, and `leave` before code outside the context runs again: an `emit`
from inside, the end of a traversal of an `emit`, or the context itself
terminating.
Where a task lives decides its context, not where it was spawned from: the
tasks of a pool declared inside a context run inside it, and a task spawned
from inside a context into a pool declared outside does not, unless the pool
or the task is bound itself.
Contexts nest: the inner one is entered after the outer one, and left before
it.
An [emit](#emit) aimed at a task that lives in a context applies the context,
whether the emitter is inside it or outside: `enter` runs before the task
reacts, and `leave` after.

The pattern is an [await pattern](#await), between `<` and `>` as in the
first format of a [mute](#mute), since an expression may follow.
With a pattern, the context applies only while the traversal of an emit that
matches it resumes code inside: for other emits, and outside an emit (the
first reaction of the block, an `abort` from code), the code inside runs as if
the context were not there.
With no pattern, every event applies it.

The switch is lazy: two tasks of the same context that awake in a row, such
as the tasks of a pool, call `enter` and `leave` only once around both, and an
event that awakes no task in the context calls neither.

Code inside that changes the state itself keeps the change only until it
awaits: when it awakes, `enter` runs again and sets the state of the context.
A context cannot set a state for code outside it to see.

An error in `enter` or `leave` is raised in the task being resumed, or in the
code that resumed it.
It is an error to `emit`, `spawn`, `abort` or `mute` inside `enter` or
`leave`, also from a function they call, and to bind a value that is not a
`:Context` or whose `enter` or `leave` is not a function.

Examples:

```
var layer = :world
func set_layer (l) {        ;; returns the previous layer
    val old = layer
    set layer = l
    old
}
spawn {
    context {
        :enter { set_layer(:panel) }
        :leave { set_layer(it) }
        loop on :draw {
            print(layer)    ;; --> :panel
        }
    }
}
spawn {
    loop on :draw {
        print(layer)        ;; --> :world
    }
}
emit :draw
```

A library gives the value, which is bound to a task, a pool and a block:

```
func in_layer (l) {
    :Context [enter=\{ set_layer(l) }, leave=\(old) { set_layer(old) }]
}
val panel = in_layer(:panel)
context panel, spawn Button(...)        ;; a task
pin items = context panel, tasks()      ;; every task of the pool
spawn {
    context panel {                     ;; a block
        loop on :draw {
            print(layer)                ;; --> :panel
        }
    }
}
val v = context panel {                 ;; the dialog, not the code after
    await Dialog()
}
```

With a pattern, the state is set once per `:draw`, and the screen can be
cleared right after it is set:

```
context <:draw> {
    :enter { ray.begin_texture_mode(target) ; ray.clear(GREEN1) }
    :leave { ray.end_texture_mode() }
    loop {
        ...                 ;; the screens, which draw into the texture
    }
}
```

`enter` runs again in the same `:draw` only when code inside runs code outside
(an `emit`, a `spawn` into a pool outside, an `abort` or a `mute`).

With a pattern, the state is set only to draw: the watching of each coin, the
clock and the keys run without it.
The pool is declared outside and shares the context of the tiles:

```
val world = ray.ctx.mode2d(0, 0, 0, 0, 0, SCALE)
pin coins = context <:draw> world, tasks()
context <:draw> world, spawn {
    loop on :draw { tiles() }
}
loop c in cs {
    spawn @coins Coin(c)
}
await :all coins
```

### Parallel

The parallel statement spawns multiple [transparent tasks](#tasks) until they
rejoin according to its optional suffix tag:

```
Par : `par´ [`:all´ | `:any´] Block { `with´ Block }
```

A `par` never rejoins, even if all tasks terminate.

A `par :all` rejoins only after all tasks terminate.
It evaluates to the first return value of each terminating task.

A `par :any` rejoins as soon as any task terminates, aborting the others.
It evaluates to the return values of the terminating task.

A branch ends with the value of its last expression, which is the value
that the `par` gives.
A [`return`](#return) inside a branch does not end the branch: it leaves the
whole enclosing task, such that the code after the `par` does not run:

```
val dx, dy = par :any {
    loop on :step { ... }
} with {
    val e = await :collision.enter -> filter \{ ... }
    (e.x, e.y)          ;; not `return (e.x, e.y)`, which skips `explode`
}
explode(dx, dy)
```

Examples:

<!-- exs/exp-31-parallels.atm -->

```
par {
    loop on 1s {
        print("1 second has elapsed")
    }
} with {
    loop on 1min {
        print("1 minute has elapsed")
    }
} with {
    loop on 1h {
        print("1 hour has elapsed")
    }
}
print("never reached")
```

```
val v = par :any {
    await 1s
} with {
    await :X
    print(":X occurred before 1 second")
    :ok
}
print(v)        ;; --> ok
```

```
val x,y = par :all {
    await :X
} with {
    await :Y
}
print(x, y)     ;; --> X, Y
```

#### Watching

A `watching` spawns and awaits a block as a [transparent task](#tasks) until an
[await pattern](#await) is satisfied, which aborts the block:

```
Watching : `watching´ Patt Block
```

[Pipes](#pipes-after-a-pattern) may follow the pattern:
`watching :X -> drop(2) {...}` aborts the block at the third `:X`.

A `watching` evaluates to a boolean plus values, as a [catch](#exceptions)
does:
If its block terminates, it evaluates to `true` plus the values of the block.
If the pattern is satisfied first, it evaluates to `false` plus the values
of the pattern, as an [await](#await) gives them.
A single destination, as in `val ok = watching ...`, takes only the boolean.

A `watching P { B }` is equivalent to a `par :any` as follows, except for the
boolean, which a [`par :any`](#parallel) does not give:

```
par :any {
    await P     ;; false, plus this value
} with {
    B           ;; true, plus these values
}
```

If the pattern is satisfied in the same reaction in which the block
terminates, the pattern comes first, and the `watching` evaluates to `false`.

Examples:

<!-- exs/exp-30-watching.atm -->

```
watching 1s {
    loop on :X {
        print("one more :X occurred before 1 second")
    }
}
```

```
val ok, v = watching 5s {
    await :reply
}
if ok {
    print("reply", v)       ;; :reply occurred before 5 seconds
} else {
    print("timeout")
}
```

### Goto

A label names a point of a block, and a `goto` jumps to labels.
They are statements, in the body of a task or of a function:

```
Label : `::´ ID `::´ [(`->´ | `-->´) `emit´]
Goto  : `goto´ Expr
```

A label is written by hand as a *goto tag*, `::x::`, which is also an
expression: a value of type `:tag.goto`.
It prints, and `data.dump` writes it, as `::x::`, and `data.load` reads it
back; `::x:: ?? :tag` holds, and `::x::` is not equal to `:x`.
A plain tag, as `:x`, never names a label: `goto :x` is an error.

The goto tag `::done::` names the end of a task: `goto ::done::` is
`return` with no value, so the task ends with `nil`, its `defer`s run, and
`await @t ::done::` (as `await t`) wakes.
It is valid in a task only, wherever a `return` is, and takes no elements.
The label `::done::` may also be written by hand, as the last statement of
the body of a task, where the task ends anyway: it marks the end that a
`goto ::done::` jumps to.
Anywhere else, and marked (`::done:: -> emit`), `done` is reserved.

The value of a `goto` is the path of the jump, which is data: `nil`, which
does not jump, a goto tag, or a pair of a goto tag and the table of the
elements of the blocks of the statement after its label:

```
Path : `nil´ | GTAG | `[´ GTAG `,´ `[´ { Elem `,´ } `]´ `]´
Elem : `true´ | GTAG | `[´ GTAG `,´ `[´ { Elem `,´ } `]´ `]´
GTAG : `::´ ID `::´
```

A path is meant to be saved with [`data.dump`](#load-and-dump), and used
later to resume a task at the point where it was:

```
task Mission (m) {
    goto m.at                   ;; nil: from the start
    await :Land
    ::active::
    par :any {
        await :Visit
        ::back::
        await :Return
    } with {
        await :Abort
    }
}
spawn Mission([at = [::active::, [::back::, true]]])   ;; at `await :Return`
```

The first label of a path is a label that the `goto` sees: of its own block,
before or after it, or of a block around it, in the same task or function.
A jump to a label of a block around the `goto` leaves the blocks in between
first, as an [`escape`](#escape) does: their `defer`s run, and their tasks are
aborted, the other branches of a `par` included.
A jump never leaves a task or a function.

A label names the statement that follows it, if that statement has blocks:
a level.
The path goes into its blocks with a table of one element per block:

| Level                                               | Elements          |
|-----------------------------------------------------|-------------------|
| `par`, `par :any`, `par :all`                       | one per branch    |
| `watching`                                          | one: its body     |
| `do`, `loop` with no names, `catch`                 | one: its block    |
| `if`, `ifs`, `match`                                | one: any body     |
| `mute on`, `stage`, `solo`, `context`, `spawn {...}` | one: its block    |

An element is `true`, which starts its block from the beginning, or the path
of a label of that block.
A goto tag alone, as `::active::` or `[::active::]`, is the same as its
pair with all elements `true`.
The label before a level is optional.
With no label before it, no path goes into its blocks: only a `goto` inside
them reaches their labels, `??` sees them, and `data.at` is an error while a
trail is at one of them (`invalid path : incomplete path`):

```
task Badguy () {
    await :Spawn
    par {
        ::walk::                ;; no label before the par
        await :never
    } with {
        await :never
    }
}
pin b = spawn Badguy()
emit :Spawn
print(b ?? ::walk::)            ;; --> true
data.at(b)                      ;; --> error: incomplete path
```

The body of a `loop` with names is one: a path does not go into it, and only a
`goto` inside it reaches its labels.
The name of a label is any name, a keyword included: `::in::`,
`goto ::in::`.
It is unique in its whole task or function, also in blocks that do not see
each other; a nested task or function has its own labels.

The statement of a label runs from its start, but for the blocks that the
path goes into:
the `goto` skips the condition of an `if`, the pattern of a `watching` is
awaited again, a branch of a `par` with a label starts at it, and one with
`true` starts from its beginning.
The condition of a `catch` is evaluated again.

A jump does not skip a declaration (`val`, `var`, `pin`, `defer`, a `spawn`
statement, a `spawn {...}`, or a named function), unless the label ends its
block.
A label with a declaration before it, in its block, is not entered from
outside (`invalid goto : ::x:: is out of reach`); no `goto` needs to reach
it, since it is still a state for `??`, `await @t` and `data.at`.
A jump back crosses `val` and `var` only: they end, and are declared again, as
in the next step of a `loop`.
What a jump skips is the programmer's to keep: in the parameters, or in what
was declared before the `goto`.

The function `data.at(t)` gives the path to where the task `t` is, from the
last label that each of its trails passed, or `nil` if none, or `::done::` if
`t` has ended: the end of a task is its last label, and `done` is not a
valid label.
`data.at(t, p)` gives whether `t` is at the path `p`: a label of the path of
`t`, at any depth, is the label of `p`, and each element of `p` that is not
`true` holds in that element.
`t ?? ::x::` is its short form, with a goto tag only: `::x::` is in the path
of `t`, in any branch and at any depth.
`data.at(t)` is the path that a `goto` restores: below a label that is not
entered from outside, it gives `true` for the level above it, which runs again
from its start.
`data.at(t, p)` and `??` see where `t` is, those labels too.
A name that is no label of the task is an error, and a task that ended is
at `::done::` only:

```
task Guard () {
    ::cycle::
    loop {
        ::idle::
        await :Seen
        ::chase::
        await :Lost
    }
}
pin g = spawn Guard()
emit :Seen
print(g ?? ::chase::, g ?? ::cycle::, g ?? ::idle::)   ;; --> true  true  false
```

A label of the body of a task marked `::x:: -> emit` is also a place to
await, `await @t ::x::` (see [Events at a place](#events-at-a-place)); any
label, marked or not, is a state for `??` and `data.at`.
A block that ends takes its trail back to its last label before the
statement, which a `goto` runs again from its start; the outermost block of a branch keeps its
last label, so that a branch of a `par :all` that ended with a label stays
ended.
The body of a `loop` with names gives the label before the loop.
A save is `data.dump(data.at(t))`, and a load gives it to the `goto` of the
task:

```
pin t = spawn Mission([at=nil])
emit :Land
emit :Visit
val s = data.dump(data.at(t))       ;; [::active::, [::back::, true]]
pin u = spawn Mission(data.load("[at=" ++ s ++ "]"))
```

A clock, an `&&`, or a pipe of a pattern await again from their start.

Errors:

- `invalid goto : unknown label ::x::`: also `goto ::done::` outside a task
- `invalid goto : ::x:: is out of reach`: a declaration between the `goto`
  and the label, or before a label of a level
- `invalid goto : unexpected elements for ::x::`, `invalid goto : ::x::
  expects 2 elements`, `invalid goto : expected a goto tag or true`,
  `invalid goto : expected a table of elements`,
  `invalid goto : expected a goto tag`: also a plain tag, as `:x`
- `invalid ?? : ::x:: is no label of the task` (also `data.at`, `await`),
  `invalid ?? : expected task`, `invalid ?? : unexpected path : use data.at`
- `invalid goto : ::x:: is in a level with no label`: the path goes into
  a level with no label before it
- `invalid path : incomplete path` (`data.at`): a trail is at a label of a
  level with no label before it
- `invalid label : 'done' is reserved` (also `'void'`)
- `invalid label : 'x' is already declared`: another label of the task or
  function has the same name
- `invalid label : unexpected defer` (or `lambda`, `enclosing block`): a
  label or a `goto` is not valid inside a `defer`, a lambda of an `if`, or a
  block of an expression

Examples:

```
func fact (n) {
    var acc = 1
    var i = n
    ::lp::
    if i > 1 {
        set acc = acc * i
        set i = i - 1
        goto ::lp::             ;; back
    }
    acc
}
print(fact(5))                  ;; --> 120
```

```
task Door (d) {
    goto d.at
    ::opening::
    loop {
        await :tic
        set d.height = d.height + 1
        until d.height == d.top
    }
    ::closing::
    loop {
        await :tic
        set d.height = d.height - 1
        until d.height == 0
    }
}
spawn Door([at=::closing::, height=3, top=8])   ;; a saved door
```

# STANDARD LIBRARIES

Atmos provides a small set of libraries, which are modeled after the
[Lua libraries][lua-libraries] with the same names.
The main difference is that all positions, in strings and in vectors, start at
`0`.

The [basic functions](#basic-functions) are always available: `print`,
`type`, `tag`, `assert`, `raw` and `_G`.
Each library is a *standard module*, which a file [imports](#import) by its
name, with no quotes, before it uses it:

```
import iter                     ;; declares `iter`
import math, vector             ;; declares `math` and `vector`
val it = import iter            ;; the same module, under another name
```

The standard modules are `math`, `bit`, `string`, `vector`, `iter`, `io`,
`os`, `to`, `is` and `data`.
A standard module is a table with functions, the same table at each `import`
in any file, built at its first `import`: a program pays only for the
modules it imports.
Its name is not a variable until a file imports it, so that a program that
does not import `to` may name a variable `to`.
A file that imports a module and also uses its name for something else
imports it under another name: `val conv = import to`, then `conv.string(v)`,
next to a parameter `to`.
The examples of this manual assume that the modules they use are imported.

[lua-libraries]: https://www.lua.org/manual/5.4/manual.html#6

## Basic Functions

- `_G`: a table of the program, seen by every file and
  [module](#import) with no declaration
- `print(...)`: prints its arguments, separated by tabs, each with
  [`to.string`](#to) (a table with its contents); it is open, since the
  clauses of `to.string` apply, and `raw.print` is its native form
- `type(v)`: the type of `v` as a tag: `:nil`, `:boolean`, `:number`,
  `:bytes`, `:tag`, `:table`, `function`, `task`, `xtask`, `tasks`, `native`, or
  `slice`.
  A number has its kind as a subtype: `number.integer` or `number.float`, a
  native value `native.resource` or `native.pointer`, and
  a slice the kind of its base: `slice.table` or `slice.bytes`.
  The type of a value is constant: the state of a task is
  `data.status(t)` (`:running`, `:running.stacked`, `:awaiting`, `:done`,
  `:done.aborted`) or `t ?? ::done::`,
  and a [void value](#void-values), whose block terminated, keeps its type
  and is tested with `v ?? ::void::`.
  A type is tested with `??` or [`is.type`](#is), which accept the subtypes:
  `v ?? :xtask`, `1 ?? :number`
- `tag(v)`: the [tag](#hierarchical-tags) of `v`, or `nil`
  for no tag; a native has its C kind as its tag; a tag is its own tag
  (`tag(:x)` is `:x`), so `tag(e)` names an event that is a tag or a
  tagged table alike
- `tag(v, t)`: changes the tag of the table, task instance or pool `v` to
  `t`, a tag or `nil`, and evaluates to `v`; any other value raises an
  error (`invalid tag : a function keeps the tag of its creation`)
- `raw`: the native form of each open function of the runtime,
  `raw.print`, `raw.to.string`, `raw.to.number`, `raw.to.vector`,
  `raw.to.table`, `raw.to.tag`, `raw.to.bytes` and `raw.to.stringf`, which
  apply no clause of the program at any depth (`raw.to.string` writes the
  elements of a table natively too), and so are frozen functions;
  and also `raw.equal(a, b)`, the identity of `a` and `b`: the `==` with no
  check of a constructor (`raw.equal([], [])` is false, where `[] == []` is
  a compile error); `==` itself is not open
- `assert(v [, msg])`: raises an error with `msg` if `v` is falsy, and
  evaluates to its arguments otherwise

## To

The library `to` converts values.
Each function is open: [clauses](#clauses) may extend it for a tag, and its
native form is in `raw.to`.

- `to.string(v)`: converts `v` to a string; `print` and `to.stringf`
  (`%s`, but for a tag, and `%t`) use it.
  The result is always a [constant](#constants-and-frozen-values) string: a
  constant string is itself, a mutable or frozen one gives a constant copy,
  and any other value a new constant string; a mutable text is
  `data.copy("")` followed by `set s ++= to.string(v)`.
  A table is written with its tag and its fields, sorted by key, each with
  `to.string` (so a clause applies inside too), a string between quotes and
  a tag with its colon: `:T [1, 2, k="x", s=:on]`; a key that is a string is
  written `@("k")=`.
  A key of another type (a boolean, a table, a task) follows the sorted
  ones, written `@(k)=` with `to.string` of the key.
  A table shared by two fields is written at each place; a table that is
  already on the path from the root (a cycle) is written `<cycle>`.
  Data nested more than 5000 levels deep gives the error
  `invalid string : too deep`, as `data.copy` (`invalid copy : too deep`)
  and `data.freeze` (`invalid freeze : too deep`).
  A function, a task or a native is written as its type and address
- `to.number(v)`: converts `v` to a number, or evaluates to `nil` if `v` is
  neither a number nor a string with a number, written as a
  [literal](#literals) (`to.number("0740")` is `740`)
- `to.number(v, t)`: converts `v` as `to.number(v)`, then to the type of the
  tag `t`, one of `:number`, `:number.integer` and `:number.float`
  (any other raises an error):
  `:number.integer` gives the integer equal to the number, or `nil` if it has
  a fraction or does not fit the integer of the build (as `math.tointeger` of
  Lua): `to.number(2.7, :number.integer)` and
  `to.number(1e300, :number.integer)` are `nil`, and
  `to.number("2.0", :number.integer)` is `2`;
  `:number.float` gives the float equal to it
  (`to.number(2, :number.float)` is `2.0`);
  `:number` leaves it as it is.
  It does not round: `//` truncates towards zero, such that
  `to.number(x // 1, :number.integer)` is the `(int)x` of C
- `to.string(t, true)`: the name of the tag `t`, with no colon
  (`to.string(:x, true)` is `"x"`); a tag inside a text is written with
  `to.stringf("%s", t)`
- `to.stringf(fmt, ...)`: formats its arguments as `printf` in C, with the
  conversions `%d` `%i` `%u` `%x` `%X` `%o` `%c` (integers), `%f` `%e` `%g`
  (numbers), `%s` (any value, as `to.string`, but a tag by its name, with
  no colon, as `to.string(t, true)`), `%t` (a tag, with its colon, as
  `to.string`; an error on any other value), and `%%`.
  Only a tag at the top is written by its name: `%s` of a table writes the
  tags inside with their colons.
  This is the way to put a tag inside a text, since `++` refuses a tag:
  `to.stringf("%s %.1f", u.character, u.hp)`.
  `%s` applies the clauses of `to.string`; `raw.to.stringf` applies none
- `to.tag(s)`: the [tag](#hierarchical-tags) written in the string `s`, with
  its colon, as `to.string` writes it: `to.tag(":x")` is `:x`
- `to.tag(s, :name)`: the tag whose name is the string `s`, made of letters,
  digits, `_` and `.`: `to.tag("x", :name)` is `:x`, and
  `to.tag("a.b", :name)` is `:a.b`, a subtype of `:a`
- `to.tag(s, :hash)`: the tag of any text, named `h` and the 16 hex digits of
  its 64-bit FNV-1a hash: `to.tag("img/a.png", :hash)` is
  `:h5e9e943b2565fff5`. The same text always gives the same tag, in any run
  and platform, so it can be dumped and loaded; the text itself is not kept.
  It is the key of a dictionary by text: convert once, where the text comes
  in (`val key = to.tag(path, :hash)`), then use `key`.
  A string with no colon (with no mode), a name that is not plain (with
  `:name`), an empty string, another mode, or a value that is not a string
  is an error.
  In C, `a_tagz` and `a_tagn` of a name that is not plain stop the program
  (`invalid tag : expected a name`), as a stack overflow does
- `to.vector(xs)`: a new [vector](#vector) with the members of `xs`, in the
  order of a loop, at the keys `0`, `1`, `2`...: of an [iterator](#iter), the
  first value of each step, as `xs -> vector -> run` (its
  snapshot); of a collection, its values
- `to.bytes(xs)`: new [bytes](#bytes) with the members of `xs`, as
  `to.vector` takes them, in the order of the walk, each an integer `0` to
  `255`: the inverse of `to.vector` of bytes (`to.bytes([72, 105])` is
  `Hi`, while `to.string([72, 105])` is `[72, 105]`)
- `to.table(xs)`: a new table with `t[k] = v` for each step `k, v` of `xs`,
  as `loop k, v in xs` gives them; of an iterator, as
  `xs -> table -> run`, where a step with one value is an error;
  of a pool or a number, a member `k` sets `t[k] = k`

`to.vector` and `to.table` take an optional destination, a table, as their
last argument: `to.vector(xs, t)`, `to.table(xs, t)`.
They write into it as the walk goes, with no snapshot, as a loop that assigns
to the keys of a table, under the same rule: a chain over `t` itself that
writes ahead of what it still reads is undefined (filtering or mapping `t`
into itself is not, since the writes never pass the reads).
At the end, `t` keeps only what was written: `to.vector` clears its indexes
after the count and keeps its other keys, and `to.table` clears every key it
did not write.

Examples:

```
var func to.string (v :Vec) { "(" ++ v.x ++ "," ++ v.y ++ ")" }
print(:Vec [x=1, y=2])                          ;; --> (1,2)
print([3, 0, 5] -> iter.v -> filter \{ it > 0 } -> to.vector)   ;; [3, 5]
print([a=1, b=0] -> iter.kv -> filter(\(_, v) { v > 0 }) -> to.table)   ;; [a=1]
pin es = [[hp=3], [hp=0], [hp=5]]
es -> iter.v -> filter \{ it.hp > 0 } -> to.vector(es)   ;; es is [[hp=3], [hp=5]]
```

## Math

- `math.floor(x)`, `math.ceil(x)`: rounds `x` down or up to an integer
- `math.abs(x)`: the absolute value of `x`
- `math.min(...)`, `math.max(...)`: the smallest or largest argument
- `math.clamp(v, min, max)`: `v` limited to `[min, max]`, that is, `min` if
  `v` is smaller, `max` if it is larger, and `v` otherwise; the value comes
  first, as in `x -> math.clamp(0, 100)`; a `min` larger than `max` raises
  `invalid argument to 'clamp' : empty interval`
- `math.sqrt(x)`, `math.exp(x)`, `math.log(x)`: as in C
- `math.sin(x)`, `math.cos(x)`, `math.tan(x)`, `math.asin(x)`, `math.acos(x)`:
  as in C, in radians
- `math.atan(y, x)`, `math.atan2(y, x)`: the angle of the point `(x, y)`, in
  radians; in `math.atan`, `x` is optional and defaults to `1`
- `math.pow(x, y)`: `x` to the power of `y`, as a float
- `math.random()`: a random float in `[0,1)`
- `math.random(n)`: a random integer from `0` to `n-1`
- `math.random(a, b)`: a random integer from `a` to `b-1`; unlike Lua's
  `math.random(m, n)` and former versions of Atmos, `b` is excluded, as in a
  range: `math.random(0, 1)` is always `0`, and a coin is `math.random(0, 2)`
  (`etc/review-ranges.py` lists the calls of a project to review)
- `math.random(v)`: an element of the vector `v` (a table with positions
  `0` to `#v-1`, or a [slice](#slices) of one), at random, as
  `v[math.random(#v)]`, from the same generator:
  `math.random([1,-1])`, `math.random &[true,false]`,
  `math.random([:red,:green,:blue])`; an empty vector raises
  `invalid argument to 'random' : empty vector`, and a table with keys of
  its own, bytes, or any other value, an error as
  `invalid argument to 'random' : expected number or vector : got dictionary`
- `math.randomseed(n)`: sets the seed of the random numbers, which then are the
  same at each run; with no `n`, a seed of its own (from the time, the clock
  and an address), so that the numbers differ at each run, as in Lua 5.4;
  with no call, the numbers start the same at each run;
  [`iter.random`](#iter) uses the same algorithm, each with its own state
- `math.huge`: the infinity
- `math.pi`: the value of π

## Bit

The bitwise operations, on integers (a float with an integer value counts as
that integer; any other value raises an error, as
`invalid argument to 'bit.and' : expected integer`):

- `bit.and(a, b)`, `bit.or(a, b)`, `bit.xor(a, b)`: the and, the or, and the
  exclusive or of the bits of `a` and `b`
- `bit.not(a)`: the complement of the bits of `a` (`bit.not(0)` is `-1`)
- `bit.shl(a, n)`, `bit.shr(a, n)`: `a` shifted `n` bits to the left or to the
  right; `bit.shr` preserves the sign (`bit.shr(-8, 1)` is `-4`), a negative
  `n` shifts to the other side, and a shift of the size of an integer or more
  gives `0` (or `-1`, for `bit.shr` of a negative `a`)

A direct call, as `bit.and(x, 0xFF)`, is compiled to the operation itself,
with no call; `bit.and` as a value, as in `iter.fold(s, 0, bit.or)`, is a
function of the library.
The functions of `bit` take no [clauses](#clauses)
(`invalid clause : bit.and takes no clauses`).
They replace the operators `&` `|` `^` `~` `<<` `>>` and their compound
assignments, which are errors that name their function
(`invalid operator '&' : use bit.and(a, b)`);
`etc/mig-bit.py` rewrites a project.

```
bit.and(0xF0, 0x3C)             ;; --> 48
bit.or(bit.shl(1, 4), 1)        ;; --> 17
bit.and(x, 1) == 0              ;; x is even
set flags = bit.or(flags, F)    ;; not `set flags |= F`
```

## String

The library `string` reads [bytes](#bytes) as text.
The operations on sequences, for bytes and tables alike, are in
[`vector`](#vector).

A text is formatted by [`to.stringf`](#to), as `string.format` of Lua.

- `string.upper(s)`, `string.lower(s)`: converts the letters in `s`, as new
  bytes

Two texts are ordered by [`is.order`](#is), byte by byte unsigned, a prefix
first (`<` does not take strings).

The words of a text are its [`vector.slices`](#vector) by a blank, less the
empty pieces.

Examples:

```
to.stringf("%5.2f|%s", 3.14159, :ok)        ;; " 3.14|ok"
to.stringf("%s|%t", :class.ranger, :x)      ;; "class.ranger|:x"
string.upper("ok")                          ;; OK
is.order("ab", "b")                         ;; :lt
vector.sort(ns, \(a, b) { is.order(a, b) == :lt })
                                            ;; ns sorted by name
(" one  two ", " ") -> iter.slices -> filter \{ #it > 0 } -> to.vector
                                            ;; ["one", "two"]
```

## Iter

The library `iter` makes and walks *iterators*.
An iterator is a function `F` with no arguments that gives its values at each
call; it keeps its own position, so it is used once.
At the end it gives `nil` (no value, a first value `nil`, or `nil, :done`),
and the end again at each later call.
An iterator with no value yet gives `nil, :todo`: the one that consumes it
calls it again (an iterator fed by a thread, or by events).
A [loop](#loop) walks an iterator by calling `F()`: `loop x in F {...}`
takes the first value of each call, and `loop a, b in F {...}` the first
two; after `nil, :todo`, it calls again.

All of `iter` is in one module, and lazy: nothing is computed until a loop or
`iter.run` calls the iterator.
Its functions are:

- *sources*, which make an iterator from a value; the source is always
  explicit: any other function of `iter` given a collection raises an error
- *pipes*, which make an iterator from another; each gets exactly what the
  previous one gives, and passes `nil, :todo` on
- *sinks*, pipes that give one value at the end (`count`, `sum`,
  `vector`...)
- `iter.run(F)`, the one loop: it calls `F` until its end, again after
  `nil, :todo`, and evaluates to the values of the last step (`nil` if none)

Each function that `iter` makes has the [tag](#hierarchical-tags) of its kind:
`:iter.source`, `:iter.pipe`, or `:iter.pipe.sink` (a sink is a pipe), so
`F ?? :iter` tests an iterator of `iter`, and an error names it: a sink used
as a value, with no `-> run`, raises `expected number : got function
:iter.pipe.sink`.
A function of another library joins a chain the same way, with the tag of its
kind: `func evens :iter.pipe (F) { F -> filter \{ it % 2 == 0 } }`.
An iterator with no tag, any function with no arguments, works as well.

The iterator comes first, so that a [pipe](#pipes) chains them, and the
chain reads in the order of the data: the value comes first, and its source
is a stage after it:

```
import iter
val ns = es -> iter.v -> filter \{ it.hp > 0 } -> map \{ it.name }
            -> vector -> run          ;; the names of the live ones
```

After `->` or `-->`, a name that is not declared is a pipe or a sink of
`iter`, and needs no `import`; a lambda as the only argument needs no
parentheses.
A declared name that is also a pipe of `iter` there is an error, such as
`-> vector` after `import vector`, or a function `max` of the program: write
`iter.vector` for the pipe of `iter`, or `(max)` for the declared one, since a
name in parentheses is never the pipe of `iter`.
A source is written in full (`iter.v`, `io.lines`), and several arguments go
to it as a group:

```
import iter
val s = (0, 10) -> iter.range -> sum -> run          ;; 45
val ws = ("a  b", " ") -> iter.slices -> filter \{ #it > 0 } -> vector -> run
```

The events of an [await pattern](#pipes-after-a-pattern) are also a source:
`loop e on :X -> filter \{ it.n > 3 } -> take(2) {...}`.

Sources:

- `iter.kv(x)`: the key and the value of each member of the table, pool or
  string `x`, in the order of a loop (a pool gives only its tasks)
- `iter.k(x)`, `iter.v(x)`: the keys alone, or the values alone
- `iter.iv(t)`, `iter.i(t)`: the index and the value of each element of the
  vector part of `t`, `0` to `#t-1`, holes skipped; or the indexes alone
- `iter.nv(t)`, `iter.n(t)`: the key and the value of each field of `t` whose
  key is not a number; or the keys alone
- `iter.range(n)`, `iter.range(a, b [, s])`: the numbers of a loop over `n` or
  over the range `(a, b, s)`
- `iter.cycle(x)`: the elements of `x` again and again, with no copy; an empty
  `x` gives none (`cycle([x])` repeats `x`)
- `iter.orbit(x, f)`: `x`, `f(x)`, `f(f(x))`..., with no end
- `iter.random([seed [, a, b]])`: the numbers of a pseudo-random generator from
  `seed`, with no end, as [`math.random`](#math) gives them with the same
  bounds (`[0,1)`, `[0,a)` or `[a,b)`); the same seed gives the same numbers,
  and a `nil` seed, or none, is a seed of its own, other at each run, as
  `math.randomseed()` makes (`iter.random(nil, 1, 7)` is dice)
- `iter.slices(v, sep)`: the pieces of the [vector](#vector) `v` between the
  occurrences of the subsequence `sep`, each a [slice](#slices) of `v`, with
  no list and no copy

[`io.lines`](#io) is also a source: one line at each call.
Any function with no arguments that ends with `nil` is an iterator too; to
take part in a chain fed by events, it gives `nil, :todo` while it has no
value, and passes the `:todo` of its own source on.

Pipes (`f` gets the values of each step):

- `iter.map(F, f)`: `f(...)` for each step of `F`; a result `nil` raises an
  error (to leave steps out, `filter` comes first)
- `iter.filter(F, f)`: the steps of `F` for which `f(...)` is truthy
- `iter.take(F, n)`, `iter.take(F, f)`: the first `n` steps, or the steps while
  `f(...)` is truthy (`take(1)` is the first step)
- `iter.drop(F, n)`, `iter.drop(F, f)`: the steps after the first `n`, or from
  the first for which `f(...)` is falsy
- `iter.nth(F, i)`: the step at position `i` (`0`, `1`, `2`...), and then the
  end, as `drop(i) -> take(1)`: `f -> io.lines -> nth(10) -> run` is the
  eleventh line; after a pattern, `await :X -> nth(2)` awakes at the third
  `:X`
- `iter.zip(F1, F2, ...)`: the first value of each, side by side, until one
  ends
- `iter.chain(F1, F2, ...)`: the steps of each, one after the other
- `iter.index(F)`: the position `i` (`0`, `1`, `2`...) before the values of
  each step: `loop i, x in t -> iter.v -> filter(f) -> index {...}`
- `iter.flatten(F [, f])`: the elements of each first value of `F`, or of
  `f(...)` for each step: of an iterator, its first values; of a collection,
  its elements
- `iter.scan(F, acc, f)`: `acc`, set to `f(acc, ...)` at each step, as it goes
  (the steps of a `fold`)
- `iter.dedup(F, mode [, f])`: the steps whose first value (or `f(...)`)
  differs from that of the step before (`mode` `:seq`), or from all the steps
  before (`:all`); the mode is required
- `iter.slide(F, n, s)`: windows of `n` first values in a row, each a new
  vector, the next one `s` values after the start of the last; the step `s`
  is required: with `s` less than `n` the windows overlap (`slide(2, 1)`
  gives `[1,2]`, `[2,3]` over `[1,2,3]`, only full windows), with `s` equal to
  `n` they are blocks (`slide(2, 2)` gives `[1,2]`, `[3]`, the last one
  shorter), and with `s` greater than `n` values are skipped between them
- `iter.group(F [, f])`: the runs of first values in a row with the same key
  (the value, or `f(...)`), each a new vector
- `iter.split(F, sep)`: the first values between those equal to `sep`, each
  piece a new vector
- `iter.join(F [, sep])`: the elements of the vectors that `F` gives one after
  the other, with the elements of `sep` between them; the vectors are of the
  kind of `sep`, or of the first one

Sinks, which give one value when `F` ends, and then the end (`f` gets the
values of each step):

- `iter.count(F [, f])`: how many steps, or how many for which `f(...)` is
  truthy
- `iter.sum(F)`, `iter.mul(F)`: the sum or the product of the first values,
  which are numbers; `0` or `1` if there is none
- `iter.min(F [, f])`, `iter.max(F [, f])`: the least or the greatest first
  value, compared with `<` by itself (numbers) or by `f(...)`; the first
  of those that tie; none if `F` gives none
- `iter.any(F, f)`, `iter.all(F, f)`: whether `f(...)` is truthy for some step,
  or for every step (`true` if there is none); `any` gives `true`, and `all`
  `false`, at the first step that decides; to test that a value is in a set,
  [`is.in`](#is) is shorter
- `iter.fold(F, acc, f)`: `acc`, set to `f(acc, ...)` at each step
- `iter.partition(F, f)`: two new vectors, the first values for which `f(...)`
  is truthy, and the others
- `iter.unzip(F)`: a new vector for each value of the steps, as many as the
  values of the first step (the inverse of `zip`)
- `iter.vector(F)`: a new vector with the first value of each step
- `iter.table(F)`: a new table with `t[k] = v` for each step `k, v`; a step
  with one value is an error

[`to.vector(F)`](#to) is `F -> vector -> run`, and
[`to.table(F)`](#to) is `F -> table -> run`.

An iterator refers to its collection, and follows the rules of a
[closure](#pin): it does not escape the block of a pinned collection.
To keep the values, take a snapshot with `to.vector`, which may be kept and
walked again and across awaits.

Examples:

```
val e = enemies -> iter.v -> filter \{ it.hp <= 0 } -> take(1) -> run
                                                    ;; the first dead enemy, or nil
val es = to.vector(enemies -> iter.v -> filter \{ it.hp > 0 })   ;; the live enemies
val n = enemies -> iter.v -> count \{ it.hp > 0 } -> run  ;; how many
val ls = to.vector("f.txt" -> io.lines -> filter \{ #it > 0 })
loop k in iter.k([x=1, y=2]) { print(k) }           ;; x, y
val d = enemies -> iter.v -> min \{ dist(me, it) } -> run   ;; the closest
("a b c", " ") -> iter.slices -> join("+") -> to.bytes  ;; "a+b+c", no vector between
to.vector((42, 1, 7) -> iter.random -> take(10))    ;; ten dice
```

## Vector

A vector is a [table](#table) with the keys `0` to `#t-1`, or
[bytes](#bytes), a vector of bytes.
A position starts at `0`, and a negative position counts from the end: `-1` is
the last element.

A function of `vector` named by a verb changes the vector in place, and one
named by a noun gives something new.

These functions change the vector in place:

- `vector.insert(t, v)`: appends `v` to `t`, and evaluates to `v`
- `vector.insert(t, i, v)`: inserts `v` at position `i`, shifting up the
  elements from `i` on, and evaluates to `v`
- `vector.clear(t)`: removes all elements of `t`, and keeps its other keys
- `vector.remove(t [, i])`: removes and evaluates to the element at position
  `i`, which defaults to the last, shifting down the elements after it
- `vector.sort(t [, f])`: sorts `t` in place; `f(a,b)` tells if `a` comes
  before `b`, and defaults to `a < b` (numbers: texts are sorted by
  `\(a, b) { is.order(a, b) == :lt }`); the sort is stable; a
  [pool](#tasks) is sorted by its own rule, with the function of the pool
  as the default
- `vector.reverse(t)`: reverses the order of the elements of `t` in place (a
  backward walk with no change is a [range](#iter) with a negative step)

These functions read their vectors, constant, frozen or not, and give a new one of the
kind of their first argument, a table or bytes (a [slice](#slices) is read as
its elements, and gives the kind of its base).
Tables and bytes do not mix, and an element of bytes is an integer `0` to
`255`:

- `vector.find(v, sub [, i])`: the position of the first occurrence of the
  subsequence `sub` in `v`, from position `i` on, and the position just after
  it, so that `vector.slice(v, vector.find(v, sub))` is the occurrence
  (members of tables compared by [`is.deep`](#is)); or `nil`
- `vector.repeat(v, n [, sep])`: `n` copies of `v`, separated by `sep`
- `vector.join(vs [, sep])`: the vectors of `vs` one after the other,
  separated by `sep`; the result has the kind of `sep`, or of the first
  vector without `sep`

These functions give slices of their vector, with no copy:

- `vector.slice(v [, i [, j]])`: the positions of `v` from `i` up to `j`
  excluded, which default to `0` and to `#v`, so that the slice has `j-i`
  elements; the same as `v[i, j]`
- `vector.slices(v, sep)`: a vector with the pieces of `v` between the
  occurrences of the subsequence `sep`, each a slice of `v`

`vector.slices` and `vector.join` build their result at once;
[`iter.slices` and `iter.join`](#iter) are their lazy forms, which
give it one member at a time:

```
vector.slices(v, sep)      ;; to.vector(iter.slices(v, sep))
vector.join(vs, sep)       ;; to.bytes(iter.join(iter.v(vs), sep))
```

Examples:

```
pin t = [3, 1, 2]
vector.sort(t)                      ;; [1, 2, 3]
vector.insert(t, 0, 0)              ;; [0, 1, 2, 3]
vector.remove(t)                    ;; 3
vector.reverse(t)                   ;; [2, 1, 0]

pin cs = []
val c = vector.insert(cs, [x=1])    ;; `cs` owns the table, `c` refers to it
vector.clear(cs)                    ;; []

pin bs = [10, 20, 30, 40]
val ss = bs[1, 3]                  ;; 20, 30, with no copy
set ss[0] = 21                       ;; bs is [10, 21, 30, 40]
vector.sort(bs[0, 3], \(a, b) { a > b })    ;; bs is [30, 21, 10, 40]

vector.find([1,2,3], [2,3])         ;; 1, 3
vector.slice("hello", 1, 4)         ;; ell
vector.slices("a,b,,c", ",")        ;; ["a", "b", "", "c"], slices of the text
vector.join([[1],[2]], [0])         ;; [1, 0, 2]
vector.repeat("ab", 2, "-")         ;; ab-ab
[0, 1, 2] -> iter.v -> map(to.string) -> to.vector -> vector.join("-")   ;; 0-1-2
```

### Slices

A slice is a piece of a vector with no copy: `v[i, j]` or
`vector.slice(v, i, j)` refers to the positions `i` up to `j` excluded of its
*base*, a table or bytes.
Its type is `slice.table` or `slice.bytes`, after its base: `s ?? :slice` is
true, and `s ?? :table` and `s ?? :bytes` are false.

- A read `s[k]` is the element `k` of the slice, `v[i+k]`, or `nil` out of it,
  and `#s`, `s[#]`, a [loop](#loop), the functions of [`iter`](#iter), `print`,
  `++` (a copy) and `??` take a slice as a vector; the functions of
  [`string`](#string) take a slice of bytes as text.
- A write `set s[k] = x` writes its base, `v[i+k]`, so that a change of one
  shows in the other; a constant or frozen base refuses it.
- A slice keeps its positions in its base while the base changes, and its
  length is what the base still has of them: a slice from position `2` of a
  vector of four has one element after `vector.remove(v)`, and none after
  `vector.clear(v)`.
- A slice does not grow nor shrink: `set s[k] = nil`, a write out of it,
  `set s[+]`, `set s ++= x`, and `vector.insert`, `vector.remove` and
  `vector.clear` are errors; `vector.sort(s)` sorts its positions of the base
  in place.
- A slice of a slice is a slice of the same base.
- A slice holds its base as a [closure](#pin) holds what it captures: by its
  count, and, when the base is pinned, it does not leave the block of the pin.
  It may not be frozen (`data.freeze(s)` is an error), nor is it a constant
  (`&s` is an error).
- A slice whose base is [void](#void-values), or that is itself, is void
  (`s ?? ::void::`), and keeps its type.
- A copy is `data.copy(s)`: bytes for a slice of bytes, and a table for a
  slice of a table, deep.
  `data.copy("") ++ s` (bytes) and `[] ++ s` (a table) also copy.
- A [string literal](#indexing) is sliced inside parentheses:
  `("#ff00aa")[1, #]`.

## Input and Output

A file is a [native](#native) value, which closes itself when it is no longer
referenced, or when its [pin](#pin) block terminates.

- `io.open(path [, mode])`: opens a file, with the modes of C (`"r"` if
  absent); evaluates to the file, or to `nil` plus an error message
- `io.close(f)`: closes the file now
- `io.write(...)`: writes its arguments to the standard output
- `io.write(f, ...)`: writes its arguments to the file `f`
- `io.read([f])`: the next line of the standard input, or of the file `f`,
  with no line break; or `nil` at the end
- `io.read([f,] :all)`: all that remains to read, as a single string
- `io.lines(f)`: an [iterator](#iter) over the lines of a file, given as a
  file or as a path: one line at each call, `nil` at the end:
  `loop l in io.lines(f)`

Examples:

```
loop l in io.lines("data.txt") {
    print(l)
}
```

## Operating System

The library `os` has only what standard C gives, so that it is the same in
every environment.

- `os.time()`: the current time, in seconds since the epoch
- `os.date([fmt [, t]])`: the time `t`, in seconds since the epoch (by
  default `os.time()`), as in Lua: formatted as `strftime` of C, with `fmt`
  by default `"%c"` (`os.date("%Y_%m_%d_%H_%M_%S")`); in UTC if `fmt` starts
  with `!` (else the local time); and as a table with the fields `year`,
  `month`, `day`, `hour`, `min`, `sec`, `wday` (`1` is Sunday), `yday` (`1`
  is the 1st of January) and `isdst` if `fmt` is `"*t"` (or `"!*t"`)
- `os.clock()`: the CPU time used by the program, in seconds
- `os.getenv(name)`: the value of an environment variable, or `nil`
- `os.remove(path)`: deletes a file; evaluates to `true`, or to `nil` plus an
  error message
- `os.exit([code])`: terminates the program at once, with no
  [defers](#defer)

## Data

The library `data` deals with values as data: it copies them, freezes them,
and writes and reads them as text.

- `data.copy(v)`: deep copy of `v`, all mutable (also a constant, as
  `data.copy("abc")`); an error if `v` holds a cycle
- `data.freeze(x)`, `data.unfreeze(x)`: freezes and unfreezes `x` in place,
  an exclusive tree (see [Freezing](#freezing))
- `data.dump(v)`: writes a value as data
- `data.load(s)`: reads a value written as data
- `data.loadx([dir,] s)`: reads a value written as data, with names and imports
- `data.at(t)`: the path of a [`goto`](#goto) to where the task `t` is, or
  `::done::` if it ended; `data.at(t, p)`: whether `t` is at the path `p`
- `data.status(t)`: the state of the task `t` in its scope, and whether it
  is muted; an error on a [void](#void-values) task.
  The first value is `:running` when a trail of `t` runs the current code
  (any trail, not only the first), `:running.stacked` when a trail of `t`
  resumed what runs now and waits for it to return (as an emit or a
  spawn of `t` that is in course), `:awaiting`, `:done` when its body
  ended, or `:done.aborted` when it ended in any other way: test the end
  with `data.status(t) ?? :done`, or `t ?? ::done::`, not with `==`.
  The second value is `:muted` when a [mute](#mute) covers `t` (on `t`,
  on its pool, on an enclosing task, or a `mute on` block above it), or
  `nil` (always `nil` for a task that is done):

  ```
  val st, mu = data.status(t)
  ```

### Load and Dump

The function `data.load(s)` reads the value written in the string `s`, and
`data.dump(v)` writes the value `v` as a string that `data.load` reads.
They are meant for data, such as configuration files and saved states, in the
way of JSON.

The value is written with the constructors of the language only:

```
Value : `nil´ | `true´ | `false´
      | [`-´] NUM | CLK | STR | TAG
      | [TAG] `[´ { Entry `,´ } `]´
Entry : [`.´] ID `=´ Value
      | `.´ `[´ Value `]´ `=´ Value
      | Value
```

A clock duration, such as `1h30min`, is a number of microseconds, as in the
language.
A byte between single quotes is also a number, as in the language: `'%'` is
`37`, `'\n'` is `10`, and `'\x41'` is `65`.
It holds exactly one byte: `'ab'`, `''` and `'é'` are errors
(`invalid load : line 1 : a literal between single quotes holds exactly one byte`),
since a string is between double quotes.
A dump writes a byte as its number.

There are no variables, operations, functions, or calls: a text with any of
them is an error.
[Comments](#comments) are accepted.

The result is a regular value, with new tables that can be modified.
An invalid text raises an error with the line of the problem.

A dump is the reverse: `data.load(data.dump(v))` is [structurally equal](#deep-equality)
to `v`.
Only data can be written: `nil`, booleans, numbers, strings, tags, and tables
of them, with no cycles.
Any other value, such as a function or a task, raises an error.
A string is written as a string (`"x"`) and a tag as a tag (`:x`), and each
is read back as it was written; the name of a field (`x=`) is a tag, and a
key that is a string is written `@("x")=`.
The tag of a table is written as `:X [...]`.
A tag in quotes, `:"a b"`, is an error, as in code: a tag of any text is
made with `to.tag(s, :hash)`, whose name is plain.
The key `:tag` is an ordinary field (`tag=`).

To read and write files, combine them with the functions of
[`io`](#input-and-output).

Examples:

```
;; config.atm
:Config [
    title = "Rocks",        ;; a field
    size  = [640, 480],     ;; a vector
    keys  = [ l="A", r="D" ],
    state = :game.paused,
]
```

```
pin f = io.open("config.atm")
val c = data.load(io.read(f, :all))
print(c ?? :Config, c.title, c.size[0])      ;; --> true, Rocks, 640
print(data.load("[1, [2, 3]]")[1][0])            ;; --> 2
```

```
val s = data.dump(:Pos [x=10, y=20, "a"])
print(s)                                    ;; --> :Pos ["a", x=10, y=20]
io.write(io.open("pos.atm", "w"), s)        ;; saves it
```

### Load with Names

The function `data.loadx(s)` reads what `data.load` reads, and also accepts
definitions of names before the value:

```
Text  : { Def } Value
Def   : ID `=´ Value
      | `import´ STR
Value : ... | ID
```

A definition `ID = Value` gives a name to a value.
The value that has no name is the result, and nothing may follow it.
A name holds any value, such as a number or a table, and is used wherever a
value is expected: as a positional entry, as the value of a field or of a key,
or as the result itself.
A name may have any identifier, except `nil`, `true`, `false`, and `import`.

Each use of a name is a copy of its value.
Therefore, the result is the same that `data.load` gives for the text with each
name replaced by its value: the names do not exist in the result, and no table
is shared between two uses.

A definition may use the names defined before it, and not itself.
A name that is not defined is an error with the line of the problem.

The first definition of a name wins: a later definition of the same name is
read and ignored.

An `import` reads the definitions of another file, as if they were written in
its place: unlike the `import` of a [module](#import), it is open, and the
names of the file are those of the text.
The imported file only has definitions and other imports, with no value of its
own.
A file is only imported once: other occurrences have no effect.

The file name is relative to the directory `dir` in `data.loadx(dir, s)`, or to
the current directory in `data.loadx(s)`.
Inside an imported file, the name is relative to that file.
An error inside an imported file shows its name before the line.

Since the first definition wins, the definitions of an imported file are
defaults: a text replaces one of them by defining the name before the
`import`.
A definition after the `import` has no effect on the name, nor on the names
that the file has already built with it.

There are still no operations, functions, or calls: a text with names is data.
A text may grow much larger when it is read, since a name may be used many
times: `data.loadx` is meant for texts that the program trusts, and `data.load` for
any other.

The function `data.dump` writes no names: a value that was read with names is
written in full.

Examples:

```
;; slides.atm
TITLE = [ color=[fg=:blue], anchor=:C ]
LOGO  = :image ["logo.png", style=TITLE]

:Slides [
    :Slide [ :text ["Cultura", style=TITLE], LOGO ],
    :Slide [ LOGO ],
]
```

```
pin f = io.open("slides.atm")
val s = data.loadx(io.read(f, :all))
print(s ?? :Slides, (s[1][0]).style.anchor)   ;; --> true, C

val v = data.loadx("T = [1]  [T, T]")
set v[0][0] = 9                               ;; each use is a copy
print(v)                                  ;; --> [[9], [1]]

data.loadx("[T]")          ;; error: invalid load : line 1 : undefined name : T
```

```
;; decks/theme.atm
BLUE  = :blue
TITLE = [ color=BLUE, anchor=:C ]
```

```
;; decks/talk.atm
import "theme.atm"
:Slides [
    :Slide [ :text ["Cultura", style=TITLE] ],
]
```

```
pin f = io.open("decks/talk.atm")
val s = data.loadx("decks", io.read(f, :all))  ;; imports decks/theme.atm
print((s[0][0]).style.color)                  ;; --> blue
```

```
;; decks/red.atm
BLUE = :red             ;; replaces the BLUE of the theme
import "theme.atm"
TITLE                   ;; --> [anchor=C, color=red]
```

## Is

The library `is` holds the questions about values, each with the value
first: `is.f(a, b)` reads "`a` is f of `b`".
The equivalence operator [`??`](#equivalence) is [`is.match`](#is).

Two are primitive:

- `is.deep(a, b)`: deep equality: `a` and `b` are the same value
  (`raw.equal`), or have the same type and are strings with the same bytes,
  or tables with the same tag and the same fields, each `is.deep`
- `is.void(v)`: the block of `v` terminated (a [void value](#void-values)),
  as `v ?? ::void::`

```
is.deep([1,[2]], [1,[2]])       ;; --> true
is.deep(:T [x=1], [x=1])        ;; --> false (different tags)
is.deep([.[k1]=1], [.[k2]=1])   ;; --> false (two tables k1, k2 as keys: not the same key)
```

The others are defined with them and with `<=` of
[tags](#hierarchical-tags) (`:x.y <= :x`), as follows.

`is.type(v, x)`: `x` is the [type](#basic-functions) of `v`, or a dot prefix
of it:

```
func is.type (v, x) {
    (type(x) == :tag) && (type(v) <= x)
}
```

`is.tag(v, x)`: `v` has a tag, and `x` is it or a dot prefix of it:

```
func is.tag (v, x) {
    (type(x) == :tag) && (tag(v) != nil) && (tag(v) <= x)
}
```

`is.under(a, b)`: `a` is a structural subtype of `b`: a tag under a dot
prefix, strings with the same bytes, a table with at least the fields of `b`
and a tag under its tag, and any other value `a == b`:

```
func is.under (a, b) {
    ifs {
        a == b              => true
        type(a) != type(b)  => false    ;; (integer and float are numbers)
        type(a) == :tag     => a <= b
        type(a) == :bytes   => is.deep(a, b)
        type(a) == :table   => ((tag(b) == nil) || is.tag(a, tag(b))) &&
            (b -> iter.kv -> all(\(k,v) { is.under(a[k], v) }) -> run)
        else                => false
    }
}
```

`is.over(a, b)`: `a` is a structural supertype of `b`:

```
func is.over (a, b) {
    is.under(b, a)
}
```

The order is partial: `[x=1]` and `[y=1]` are unrelated, so that
`is.over(a, b)` is not `!is.under(a, b)`.

`is.match(v, x)`: the function of `v ?? x`, a type, a tag or a subtype, the
end of a block, or a [label](#goto) of a task:

```
func is.match (v, x) {
    ifs {
        x == ::void::         => is.void(v)
        type(x) == :tag.goto  => data.at(v, x)
        else                  => is.type(v, x) || is.tag(v, x) || is.under(v, x)
    }
}
```

`is.in(v, t)`: `v` is a member of `t`: in a table, `is.match(v, x)` for a
value `x`, or for a key `x` that is not a number; in a pool, one of its tasks;
in a number `n`, an integer from `0` to `n-1`.
It is the test of membership in a set, as `is.in(it.key, [:F, :Space])`, or in
a set of categories, as `is.in(e, [:Enemy, :Item])`.

`is.order(a, b)`: the order of `a` and `b`, `:lt`, `:eq` or `:gt`, or `nil`
if they have none (as two values of different types):

```
func is.order (a, b) {
    ifs {
        is.deep(a, b)         => :eq
        type(a) != type(b)    => nil    ;; (integer and float are numbers)
        type(a) == :number    => (a < b) && :lt || (a > b) && :gt || nil
        type(a) == :bytes     => ...    ;; byte by byte unsigned, a prefix first
        type(a) == :tag       => (a < b) && :lt || (a > b) && :gt || nil
        type(a) == :table     => is.under(a, b) && :lt || is.under(b, a) && :gt || nil
        else                  => nil
    }
}
```

Examples:

```
is.type(1, :number)                     ;; --> true
is.type(1, :number.float)               ;; --> false
is.tag(:Pos.Abs [], :Pos)               ;; --> true
is.under([x=1, y=2], [x=1])             ;; --> true
is.under(:Enemy.Boss [x=1], :Enemy [])  ;; --> true
is.under([x=1], [x=:number])            ;; --> false (a field is a value)
is.under("ab", "ab")                    ;; --> true (the same bytes)
is.over(:x, :x.y)                       ;; --> true
is.match(:Key.F [], :Key)               ;; --> true (as :Key.F [] ?? :Key)
is.in(:x, [x=10, y=20])                 ;; --> true
is.in(:Key.F, [:Key, :Mouse])           ;; --> true
!is.in(1, [10,20,30])                   ;; --> true
is.order("ab", "b")                     ;; --> :lt
is.order(:x.y, :x)                      ;; --> :lt
is.order(:x, :y)                        ;; --> nil
is.order(1, "a")                        ;; --> nil
```

### Cycles

`is.deep` and `is.under` (and so `is.over`, `is.match`, `is.in` and `??`) walk tables
that may hold cycles.
On the way down, they keep the pairs of tables being compared; a pair met
again on its own path is a cycle, and holds.
Any difference shows elsewhere on the walk, so that two values are equal when
no finite inspection tells them apart:

```
pin a = [n=1]
set a.me = a
pin b = [n=1]
set b.me = b
is.deep(a, b)       ;; --> true
a ?? b               ;; --> true
set b.n = 2
is.deep(a, b)       ;; --> false
```

# SYNTAX

We use a BNF-like notation to describe the syntax of expressions in Atmos.
As an extension, we use `X*` to mean `{ X ',' }`, but with the leading `,`
being optional; and a `X+` variation with at least one `X`.

```
Mod  : `val´ | `var´ | `pin´ [`val´ | `var´]
Pars : [[Mod] ID {`,´ [Mod] ID}] [`,´ `...´]

Prog  : { Expr [`;´] }
Block : `{´ Prog `}´
Expr  : `do´[TAG]  Block                            ;; explicit block
      | `do´ `(´ Expr `)´                           ;; expression as statement
      | `escape´ Expr+                              ;; escape from block
      | `defer´ Block                               ;; defer statements
      | `defer´ `{´ `:exit´ Block `}´
      | `test´ Block                                ;; test block
      | `::´ ID `::´ [(`->´|`-->´) `emit´]          ;; label
      | `goto´ Expr                                 ;; jump to labels

      | Mod ID* [`=´ Expr+]                         ;; local declarations
      | Expr `where´ `{´ (ID* `=´ Expr)* `}´        ;; where clause
      | [Mod] (`func´|`task´) ID [TAG]              ;; declaration
               `(´ Pars `)´ Block
      | (`func´|`task´) ID {`.´ ID} [TAG]           ;; a field
               `(´ Pars `)´ Block
      | `return´ Expr*                              ;; return from function
      | `import´ STR                                ;; import a file
      | `import´ (`task´ | `do´) STR                ;; a file as a task or a block
      | `import´ ID {`,´ ID}                        ;; import standard modules
      | `unpin´ Expr                                ;; take out of its place

      | `set´ Expr* `=´ Expr+                       ;; assignment
      | `set´ Expr OP`=´ Expr                       ;; compound assignment
      | `set´ `:out´ Expr `=´ Expr                  ;; a task of an inner block

      | `nil´ | `false´ | `true´                    ;; literals
      | TAG | NUM | STR | CLK | NAT
      | ID                                          ;;  identifiers

      | [TAG] `[´ Key_Val* `]´                      ;; table
      | [TAG] `&´ `[´ Key_Val* `]´                  ;; constant table
      | `&´ Expr                                    ;; checks a constant
            Key_Val : `.´ `[´ Expr `]´ `=´ Expr
                    | [`.´] ID `=´ Expr
                    | Expr

      | (`func´|`task´) [TAG] `(´ Pars `)´ Block    ;; anon function/task
      | `\` [TAG] [ID | `(` Pars `)´] Block         ;; lambda notation

      | `pub´                                       ;; running task
      | `tasks´ `(´ [Expr] `)´                      ;; tasks pool
      | `abort´ Expr                                ;; abortion

      | OP Expr                                     ;; pre ops
      | Expr OP Expr                                ;; bin ops
      | `(´ Expr+ `)´                               ;; parenthesis

      | Expr `.´ ID                                 ;; table field
      | Expr `[´ Expr `]´                           ;; index t[e] t[0] t[i]
      | Expr `[´ (`#´ | `+´) `]´                    ;; tip index t[#] t[+]
      | Expr `[´ Expr `,´ (Expr | `#´) `]´          ;; slice t[i, j] t[i, #]

      | Expr `(´ Expr* `)´                          ;; call
      | Expr Atom                                   ;; single-atom call
      | Expr (`<--` | `<-` | `->` | `-->` ) Expr    ;; pipe calls

      | `if´ Expr (Block | `=>´ Lambda)             ;; if block
            [`else´ Block]
      | `if´ Expr `=>´ Expr [`=>´ Expr]             ;; if expr

      | `ifs´ `{´ {Case} [Else] `}´                 ;; ifs
            Case :  Expr  `=>´ (Expr | Block | Lambda)
            Else : `else´ `=>´ (Expr | Block)

      | `match´ Expr `{´ {Case} [Else] `}´          ;; match
            Case :  (Lambda | Expr)  `=>´ (Expr | Block | Lambda)
            Else : `else´ `=>´ (Expr | Block | Lambda)

      | `loop´ Block                                ;; infinite loop
      | `loop´ ID Block                             ;; numeric infinite loop
      | `loop´ ID* `in´ Expr Block                  ;; iterator loop
      | `loop´ ID* `on´ Patt Block                  ;; event loop

      | `break´ Expr*                               ;; loop break
      | `until´ Expr+
      | `while´ Expr+
      | `skip´ [Expr]                               ;; loop skip

      | `throw´ Expr*                               ;; throw exception
      | `catch´ Expr Block                          ;; catch exception

      | `spawn` [At] Expr `(´ Expr* `)`             ;; spawn task
      | `spawn´ [At] Block                          ;; spawn block

      | `await´ Patt                                ;; await pattern
      | `emit´ [At | `@´ `pub´] Expr                ;; emit event

      | `mute´ [`<´ Patt `>´] Expr `(´ Expr `)´       ;; mute task
      | `mute´ [Patt] `on´ TAG Block                ;; mute block
      | `stage´ [Patt] Block                        ;; stage block
      | `solo´ [Patt] Block                         ;; solo block
      | (`stage´ | `solo´) [`<´ Patt `>´] `,´         ;; stage or solo
            (Spawn | Tasks)                         ;; at creation

      | `par´ [ `:all´ | `:any´ ]                   ;; parallel
            Block { `with´ Block }
      | `watching´ Patt Block                       ;; watching pattern block
      | `context´ [`<´ Patt `>´] Block              ;; context block
      | `context´ [`<´ Patt `>´] Expr Block         ;; bound context block
      | `context´ [`<´ Patt `>´] Expr `,´           ;; bound at creation
            (Spawn | Tasks)


At    : `@´ (`(´ Expr `)´ | NUM | ID)   ;; @-qualifier (place: pool/target)

Patt  : (Bare | `<´ Full `>´)           ;; bare or full pattern,
            { `->´ Expr }               ;;   with pipes after it
Bare  : [`:any´|`:all´] Expr            ;; bare: one primary
      | [`:any´|`:all´] Place           ;;   or an event at a place
Full  : Full `||´ Full                  ;; <> combinators, by precedence
      | Full `&&´ Full
      | `!´ Full
      | (`:any´|`:all´) Expr
      | [`:any´|`:all´] Place
      | `<´ Full `>´
      | Expr
Place : `@´ (ID | `pub´ | `(´ Expr `)´) TAG [`[´ Key_Val* `]´]

ID    : [A-Za-z_][A-Za-z0-9_]*      ;; variable identifier
TAG   : :[A-Za-z0-9_\.]+            ;; tag
NUM   : [0-9][0-9A-Za-z\.]* | '.'   ;; number, or one byte
STR   : ".*"                        ;; string
CLK   : ([0-9\.]+(us|ms|s|min|h|day))+  ;; duration
NAT   : `.*`                        ;; native code
```

## Ambiguities

Every program has a single parse, but a few constructs resolve in a way that
may surprise a naive reading:

| #                 | case                  | what it is              | what it is **not**       |
|-------------------|-----------------------|-------------------------|--------------------------|
| [await](#await)   | `await 20min + 1s`    | error: use parenthesis  | `(await 20min) + 1s`, `await(20min + 1s)` |
| [await](#await)   | `<a > b>`             | error: use parenthesis  | `<(a > b)>`              |
| [await](#await)   | `await T(a) <- x`     | error: use parenthesis  | `await T(a, x)`, `(await T(a)) <- x` |
| [table](#table)   | `:X` ⏎ `[]`           | `:X ; []`               | `:X []`                  |
| [calls](#calls)   | `f` ⏎ `(x)`           | `f ; (x)`               | `f(x)`                   |
| [calls](#calls)   | `f :X []`             | `f(:X [])`              | `f(:X)([])`               |
| [calls](#calls)   | `f x + 1`             | error: use parenthesis  | `(f x) + 1`, `f(x + 1)`  |
| [calls](#calls)   | `1 + f x`             | error: use parenthesis  | `1 + (f x)`              |
| [calls](#calls)   | `f t.x`               | `f(t.x)`                | `f(t).x`                 |
| [calls](#calls)   | `f -x`                | `f - x`                 | `f(-x)`                  |
| [calls](#calls)   | `f &[1]`              | `f(&[1])`               | `bit.and(f, [1])`        |
| [calls](#calls)   | `f &x`                | error: no binary `&`    | `f(&x)`, `bit.and(f, x)` |
| [calls](#calls)   | `f x, y`              | `f(x), y`               | `f(x, y)`                |
| [calls](#calls)   | `f g x`               | error: use parenthesis  | `f(g(x))`, `f(g)(x)`     |
| [operations](#operations) | `x` ⏎ `-1`    | `x - 1`                 | `x ; -1`                 |
| [pipes](#pipes)   | `x<-y`                | `x(y)`                  | `x < (-y)`               |
| [concatenation](#concatenation-in-place) | `a++>b` | `a ++> b`  | `(a ++) > b`             |
| [tasks](#tasks)   | `spawn :X [T][0]()`    | `spawn (:X [T])[0]()`    | `spawn :X ([T][0])()`     |
| [lambda](#lambda) | `\-`                  | `\(a,b){ a - b }`       | `\(a){ -a }`             |
| [return](#statement-arguments) | `return` ⏎ `f()` | `return ; f()`         | `return f()`             |
| [return](#statement-arguments) | `return (a+1)*2` | `return ((a+1)*2)`     | `(return (a+1)) * 2`     |
| [return](#statement-arguments) | `[return a, b]`  | `[return (a, b)]`      | `[(return a), b]`        |
| [locals](#local-variables) | `val x = 1, y`      | `val x = (1, y)`        | `(val x = 1), y`         |
| [indexing](#indexing) | `f [1]`             | `f[1]`                 | `f([1])`                  |
| [indexing](#indexing) | `t` ⏎ `[0]`         | `t ; [0]`              | `t[0]`                    |
| [indexing](#indexing) | `[a [0], b]`        | `[a[0], b]`            | `[a, [0], b]`             |
