#!/bin/sh
# Types commands into the shell of kernel.bin and checks what it prints. Run by `make test`

# Runs the shell with the first argument as its input and compares its output to the second
check() {
    actual=$(printf "$1" | ./kernel.bin; echo "status $?")
    expected=$(printf "Welcome to sos! Type help to see what you can run\n$2\nstatus 0")
    [ "$actual" = "$expected" ] && return
    printf 'FAILED for input: %s\nexpected:\n%s\nactual:\n%s\n' "$1" "$expected" "$actual"
    exit 1
}

check 'helloworld\nexit\n' 'sos> Hello, world!\nsos> Goodbye'
check 'echo  one\ttwo \nexit\n' 'sos> one two\nsos> Goodbye'
check 'help\nexit\n' 'sos> Commands:\n  help\n  exit\nPrograms:\n  helloworld\n  echo\nsos> Goodbye'
check 'nope\n\n  \nexit\n' 'sos> nope: not found\nsos> sos> sos> Goodbye'
check 'echo one &\necho two& \nexit\n' 'sos> one\nsos> two\nsos> Goodbye'
# The input ends without exit, with and without a newline
check '' 'sos> \nGoodbye'
check 'echo hi' 'sos> hi\nsos> \nGoodbye'
# Only the first 255 characters of a line are used, and the rest is not run as another command
long=$(printf '%0300d' 0)
check "echo $long\nexit\n" "sos> $(printf '%0250d' 0)\nsos> Goodbye"

echo "All shell tests passed"
