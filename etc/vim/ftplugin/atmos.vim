" Vim filetype plugin: Atmos

if exists("b:did_ftplugin")
    finish
endif
let b:did_ftplugin = 1

setlocal comments=:;; commentstring=;;\ %s
setlocal formatoptions-=t formatoptions+=croql
setlocal expandtab shiftwidth=4 softtabstop=4
setlocal suffixesadd=.atm

let b:undo_ftplugin = "setl com< cms< fo< et< sw< sts< sua<"
