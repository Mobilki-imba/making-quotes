savedcmd_stockfeed.mod := printf '%s\n'   stockfeed.o | awk '!x[$$0]++ { print("./"$$0) }' > stockfeed.mod
