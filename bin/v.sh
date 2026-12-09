#!/bin/sh
#
# Visual Assistant shell
#
# startup script
# Version for GNU/Linux
# installed as /usr/bin/v

# set -x;# debug this script, if uncomment
#-------
# compatible locale setup for old 8-byte cyrillic encoding,
# only 2 categories needed: CTYPE and COLLATE
#export LC_ALL=
#export LANG=en_US.ISO8859-1
#export LC_CTYPE=ru_RU.KOI8-R
#export LC_COLLATE=$LC_CTYPE

#-------
# Please, refer to man vash.1
# for full description of environ-based setup parameters
# also available via online setup page (on key 9 or F9)
#
# there some example:
#
# h     history will be saved in file
# S     history will be synced, or saved on exit if not specified
# p     key help panel bar on
# lNN   lines for filename menu from "2" to "maxlines-2",
#       default 10 if not specified
#
#VASH=l10pshcm
#VASH=

#debug:
# make sure '~/bin' in PATH;
# ln -s `pwd`/vashbin/v.debug.sh ~/bin/vd;
# vd;
#
# usefull environment for debug:
# VISI_IOS=800          interval between printing characters, in msec
# VASH_DEBUG=1		extra prompt before attaching gdb or eclipse,
# 			prints PID of vash process

#-------
# setup generic usage look:
# VASH_LABEL:
#   label for identification - tty, whoami, hostname
#
# hint, since vash-1.26.4:
# if last symbol in VASH_LABEL is ':' (colon),
# vash will append current working directory

if [ x"${VASH_LABEL}" = x ]; then
    case l"$LOGNAME" in
    l)  case u"$USER" in
    	u)      user='' ;;
    	u*)     user="$USER" ;;
    	esac
    	;;
    l*)     user="$LOGNAME"
    	;;
    esac
    ttyfull=`tty`
    tty=`echo $ttyfull|sed -e 's-/dev/--'`
    #uname=`uname -n || hostname | sed -e 's/\..$*//' 2>/dev/null`
    uname=`hostname -s`
    VASH_LABEL="$tty $user@$uname:"
    export VASH_LABEL
fi

# variables, supported via rc(config) files, like .vashstd:
# substituted in .ashstd:
# #e - EDITOR, #m - PAGER
if [ x${EDITOR} = x ]; then
    EDITOR=vi; export EDITOR
fi

if [ x${PAGER} = x ]; then
    PAGER=less
    export PAGER
    LESS=-qmeXR
    export LESS
fi
# ~/.bashrc aliases
# only working if 'sh -c <command>'
# (for example invoke vash command ends with ';')
#
# make sure your .bashrc contains option: 
#	shopt -s expand_aliases
# https://emacs.stackexchange.com/questions/3447/cannot-set-terminal-process-group-error-when-running-bash-script

if [ x"$SHELL" != x -a x`basename $SHELL` = xbash ]; then
	BASH_ENV="$HOME/.bashrc"
	export BASH_ENV
fi

#stty kill '^u'

#PS1='vash % '; export PS1

if [ x${VASH} = x ]; then
	# list available option: vash -h
    VASH="+swpTHS"

    # X11 window manager decoration on xterm window
    onxterm=0
    if [ x$DISPLAY != x ]; then
        onxterm=1
    fi
    case $TERM in
    xterm*|vs100*|iris-*)
        onxterm=1;;
    screen*|tmux*)
        onxterm=0;;
    esac
    VASH=p$VASH
    if [ $onxterm -eq 1 ]; then
    	VASH=x$VASH
    fi

    # append clock on hardware console screen
    case $TERM in
    console|linux|pc*|vs100*|AT386)
    	VASH=c$VASH
    esac

    export VASH
fi

# history log saving is disabled by default
#if [ -z "$VASH_LOG" ]; then
#    export VASH_LOG=
#fi

exec vash "$@"
