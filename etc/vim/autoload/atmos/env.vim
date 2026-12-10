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

" {name: 'sdl', fields: ['window', ..., 'test.key', ...]} of an env.atm,
" or {} when it pins no table.
function! s:api(file) abort
    let t = getftime(a:file)
    if has_key(s:cache, a:file) && s:cache[a:file].time == t
        return s:cache[a:file].api
    endif
    let api = {}
    let lines = readfile(a:file)
    let i = match(lines, '^pin\s\+\h\w*\s*=\s*\[')
    if i >= 0
        let api = {'name': matchstr(lines[i], '^pin\s\+\zs\h\w*'), 'fields': []}
        let outer = ''
        for l in lines[i+1 :]
            if l =~# '^\]'
                break
            endif
            let f1 = matchstr(l, '^    \zs\h\w*\ze\s*=')
            if f1 !=# ''
                call add(api.fields, f1)
                let outer = (l =~# '=\s*\[\s*$') ? f1 : ''
                continue
            endif
            let f2 = matchstr(l, '^        \zs\h\w*\ze\s*=')
            if f2 !=# '' && outer !=# ''
                call add(api.fields, outer . '.' . f2)
            endif
        endfor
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

function! atmos#env#syntax() abort
    if get(g:, 'atmos_no_env', 0) || expand('%') ==# ''
        return
    endif
    let b:atmos_envs = atmos#env#apis(expand('%:p'))
    for a in b:atmos_envs
        " sdl -> . -> draw: the field follows the name, so that it is never
        " taken as a keyword (iup.set); nested fields first (ray.test.key)
        let id = substitute(a.name, '^.', '\u&', '')
        exe 'syn match atmosEnvModule ''\<' . a.name . '\ze\.\h'' nextgroup=atmosEnvDot' . id
        exe 'syn match atmosEnvDot' . id . ' ''\.'' contained nextgroup=atmosEnvApi' . id . ',atmosField'
        if !empty(a.fields)
            let fs = sort(copy(a.fields), {x, y -> (y =~# '\.') - (x =~# '\.')})
            exe 'syn match atmosEnvApi' . id . ' ''\%(' . join(map(fs, {_, f -> escape(f, '.')}), '\|') . '\)\>'' contained'
            exe 'hi def link atmosEnvApi' . id . ' atmosEnvApi'
        endif
    endfor
endfunction
