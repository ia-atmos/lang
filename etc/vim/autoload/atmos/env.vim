" Highlights the API of the environments of a program.
"
" The .cfg of the program (main.atm -> main.cfg, or a main.cfg, in the
" directory of the file or above) lists its environments in `env = [...]`.
" The env.atm of each one ends with its table, which it also pins under a
" name for the program (`pin sdl = [ window = func ..., draw = ..., ]`):
" that name and its fields are highlighted (`sdl.draw`), and a name that is
" not a field is left plain, so that a typo stands out.
"
" Options:
"     let g:atmos_no_env = 1            " no highlighting of environments
"     let g:atmos_env_dirs = ['~/atmos'] " where to look for an environment
"                                        " whose path in the .cfg is missing
"                                        " (a checkout not done), by its name

let s:cache = {}

" The .cfg files that apply to the file, nearest first.
function! s:cfgs(file) abort
    let dir  = fnamemodify(a:file, ':p:h')
    let base = fnamemodify(a:file, ':t:r')
    let ret  = []
    while 1
        for c in [dir . '/' . base . '.cfg', dir . '/main.cfg']
            if filereadable(c) && index(ret, c) < 0
                call add(ret, c)
            endif
        endfor
        if !empty(ret) || isdirectory(dir . '/.git')
            break
        endif
        let up = fnamemodify(dir, ':h')
        if up ==# dir
            break
        endif
        let dir = up
    endwhile
    return ret
endfunction

" The paths in `env = [...]` of a .cfg, relative to its directory.
function! s:envs(cfg) abort
    let src = join(map(readfile(a:cfg), {_, l -> substitute(l, ';;.*', '', '')}), ' ')
    let m = matchstr(src, '\<env\s*=\s*\[\zs[^]]*\ze\]')
    let ret = []
    call substitute(m, '"\([^"]*\)"', '\=add(ret, submatch(1))', 'g')
    return ret
endfunction

" The env.atm of an environment, or ''.
function! s:envfile(cfgdir, path) abort
    let p = a:path =~# '^/' ? a:path : a:cfgdir . '/' . a:path
    let f = simplify(substitute(p, '/*$', '', '') . '/env.atm')
    if filereadable(f)
        return f
    endif
    let name = fnamemodify(substitute(a:path, '/*$', '', ''), ':t')
    for d in get(g:, 'atmos_env_dirs', [])
        let f = expand(d) . '/' . name . '/env.atm'
        if filereadable(f)
            return f
        endif
    endfor
    return ''
endfunction

" The fields of a table that opens at lines[i] and closes at a `]` in the
" first column, at any depth (by indentation, 4 spaces a level), under the
" path `pre` (a list).
function! s:fields(lines, i, pre) abort
    let ret = []
    let stack = []
    for l in a:lines[a:i+1 :]
        if l =~# '^\]'
            break
        endif
        let m = matchlist(l, '^\( *\)\(\h\w*\)\s*=[^=>]')
        if empty(m) || len(m[1]) % 4 != 0
            continue
        endif
        let d = len(m[1]) / 4
        if d < 1 || d - 1 > len(stack)
            continue
        endif
        let stack = d > 1 ? stack[: d-2] : []
        call add(ret, join(a:pre + stack + [m[2]], '.'))
        if l =~# '=\s*\[\s*\%(;;.*\)\=$'
            call add(stack, m[2])
        endif
    endfor
    return ret
endfunction

" {name: 'sdl', fields: ['window', ..., 'output.draw.layer', ...]} of an
" env.atm, or {} when it pins no table: the fields of the pinned table, and
" those set after it (`set pico.ctx = [layer = ...]`, `func pico.f (...)`).
function! s:api(file) abort
    let t = getftime(a:file)
    if has_key(s:cache, a:file) && s:cache[a:file].time == t
        return s:cache[a:file].api
    endif
    let api = {}
    let lines = readfile(a:file)
    let i = match(lines, '^pin\s\+\h\w*\s*=\s*\[')
    if i >= 0
        let name = matchstr(lines[i], '^pin\s\+\zs\h\w*')
        let api = {'name': name, 'fields': s:fields(lines, i, [])}
        let re = '^\s*\%(set\s\+\|\%(val\s\+\|var\s\+\)\=func\s\+\)' . name . '\.\zs[A-Za-z0-9_.]\+\ze\s*\%(=\|:\|(\)'
        for k in range(len(lines))
            let f = matchstr(lines[k], re)
            if f !=# ''
                call add(api.fields, f)
                if lines[k] =~# '^set\s.*=\s*\[\s*\%(;;.*\)\=$'
                    call extend(api.fields, s:fields(lines, k, split(f, '\.')))
                endif
            endif
        endfor
        call uniq(sort(api.fields))
    endif
    let s:cache[a:file] = {'time': t, 'api': api}
    return api
endfunction

" The APIs of the environments of a file (also of an env.atm itself).
function! atmos#env#apis(file) abort
    let files = []
    if fnamemodify(a:file, ':t') ==# 'env.atm'
        call add(files, fnamemodify(a:file, ':p'))
    endif
    let names = []
    for cfg in s:cfgs(a:file)
        for p in s:envs(cfg)
            if p ==# 'clock'
                continue
            endif
            let f = s:envfile(fnamemodify(cfg, ':h'), p)
            if f !=# ''
                call add(files, f)
            else
                " not found: at least the name, from the directory env-NAME
                call add(names, substitute(fnamemodify(substitute(p, '/*$', '', ''), ':t'), '^env-', '', ''))
            endif
        endfor
    endfor
    let ret = []
    for f in uniq(sort(files))
        let a = s:api(f)
        if !empty(a)
            call add(ret, a)
        endif
    endfor
    for n in names
        if n =~# '^\h\w*$' && empty(filter(copy(ret), {_, a -> a.name ==# n}))
            call add(ret, {'name': n, 'fields': []})
        endif
    endfor
    return ret
endfunction

" Highlights `name.field` for the fields of a table: name -> . -> field,
" such that a field is never taken as a keyword (iup.set, is.in), and the
" longest path first (pico.output.draw.layer); a name that is not a field
" stays plain.
function! atmos#env#define(name, fields, group) abort
    let id = a:group . substitute(a:name, '^.', '\u&', '')
    exe 'syn match ' . a:group . ' ''\<' . a:name . '\ze\.\h'' nextgroup=' . id . 'Dot'
    exe 'syn match ' . id . 'Dot ''\.'' contained nextgroup=' . id . 'Api,atmosField'
    if !empty(a:fields)
        let fs = sort(copy(a:fields), {x, y -> len(y) - len(x)})
        exe 'syn match ' . id . 'Api ''\%(' . join(map(fs, {_, f -> escape(f, '.')}), '\|') . '\)\>'' contained'
        exe 'hi def link ' . id . 'Api ' . a:group . 'Api'
    endif
endfunction

function! atmos#env#syntax() abort
    if get(g:, 'atmos_no_env', 0) || expand('%') ==# ''
        return
    endif
    let b:atmos_envs = atmos#env#apis(expand('%:p'))
    for a in b:atmos_envs
        call atmos#env#define(a.name, a.fields, 'atmosEnv')
    endfor
endfunction
