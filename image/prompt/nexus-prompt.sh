# /etc/profile.d/nexus-prompt.sh -- a prompt you can find (0.2.15; ~ for
# /var/home, 0.2.24).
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

# 0.2.24, the Acer (30 Nov): the prompt said /var/home/davidosdas, not
# ~. On the image /home is a link to /var/home, so a terminal can start
# in either spelling of the home folder, and bash's \w shortens only the
# one in $HOME. __nexus_pwd shortens both: $HOME, and its /home <->
# /var/home twin. Anything else (/var/homework, /home/someone-else) is
# shown as it is.

[ -n "${BASH_VERSION:-}" ] || return 0
case $- in *i*) ;; *) return 0 ;; esac

case "${PS1-}" in
    '[\u@\h \W]\$ '|'\s-\v\$ ')
        __nexus_pwd() {
            local here="${PWD}" home="${HOME%/}" twin="" base
            case "${home}" in
                /var/home/?*) twin="${home#/var}" ;;
                /home/?*) twin="/var${home}" ;;
            esac
            for base in "${home}" "${twin}"; do
                [ -n "${base}" ] || continue
                if [ "${here}" = "${base}" ] || [ "${here#"${base}"/}" != "${here}" ]; then
                    printf '%s' "~${here#"${base}"}"
                    return
                fi
            done
            printf '%s' "${here}"
        }
        PS1='\n\[\e[1;36m\]\u@\h\[\e[0m\] \[\e[1;34m\]$(__nexus_pwd)\[\e[0m\]\n\[\e[1;32m\]❯\[\e[0m\] '
        ;;
esac
