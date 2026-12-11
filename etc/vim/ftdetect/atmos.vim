" Atmos sources, and the build files of a program (main.cfg, env.cfg),
" which are Atmos data: a table with comments ;; and tags.
autocmd BufRead,BufNewFile *.atm setfiletype atmos
autocmd BufRead,BufNewFile *.cfg
    \ if getline(nextnonblank(1)) =~ '^\s*\%(;;\|\[\)' | set filetype=atmos | endif
