# Examples

```
./atmos --env=clock exs/hello.atm
printf 'one\ntwo\nquit\nthree\n' | ./atmos exs/stdin.atm
```

- `hello.atm`:
    counts ticks during 5 seconds, with the `clock` environment.
- `stdin.atm`:
    an environment written in the program itself, which emits each line of
    the standard input as an event.

Other examples live with their environments, such as the game "Rocks!" in
[`env-pico`][rocks].

[rocks]:    https://github.com/ia-atmos/env-pico/tree/main/exs/rocks
