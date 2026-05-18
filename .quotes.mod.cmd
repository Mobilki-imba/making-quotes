savedcmd_quotes.mod := printf '%s\n'   quotes.o | awk '!x[$$0]++ { print("./"$$0) }' > quotes.mod
