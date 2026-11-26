# /etc/profile.d/nexus-prompt.sh -- a prompt you can find (0.2.15).
#
# The Acer, 25 Nov 2026: Fedora's default `[user@host dir]$`, with no
# colour and no gap, made it impossible to tell where one command's
# output ended and the next began. This is the prompt David uses:
#
#     (blank line)
#     user@host ~/folder          user@host cyan, folder blue
#     ❯                           green, on a line of its own
#
# Only for interactive bash, and only while PS1 is still a default
# (Fedora's `[\u@\h \W]\$ ` or bash's own `\s-\v\$ `): a PS1 set in
# ~/.bashrc runs after this and wins, and so does one set anywhere
# before it. To go back to Fedora's for yourself, put this in ~/.bashrc:
#     PS1='[\u@\h \W]\$ '

[ -n "${BASH_VERSION:-}" ] || return 0
case $- in *i*) ;; *) return 0 ;; esac

case "${PS1-}" in
    '[\u@\h \W]\$ '|'\s-\v\$ ')
        PS1='\n\[\e[1;36m\]\u@\h\[\e[0m\] \[\e[1;34m\]\w\[\e[0m\]\n\[\e[1;32m\]❯\[\e[0m\] '
        ;;
esac
