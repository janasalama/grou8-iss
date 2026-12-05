#!/bin/sh
# run_own.sh: run every test in tests/ on ./iss and compare with what we expect.
# A test folder holds prog.dump, expected.out, expected.exit and, if needed:
#   input.txt         what the program reads from stdin
#   expected.fault    one line that must appear on stderr (FAULT ...)
#   expected.stderr   lines that must all appear on stderr (DUMP_REGS)
#   args.txt          extra command-line options for iss (e.g. --ext-exc; TRACE_FILE = trace output path)
#   expected.trace    the trace file the run must produce (with --trace TRACE_FILE in args.txt)
# Usage: sh tests/run_own.sh (from the repo folder, after make)
pass=0; fail=0
for d in tests/t*/; do
    d=${d%/}; name=${d#tests/}
    inp=/dev/null; [ -f "$d/input.txt" ] && inp="$d/input.txt"
    args=""; [ -f "$d/args.txt" ] && args=$(sed "s#TRACE_FILE#/tmp/own_trace.txt#" "$d/args.txt")   # extra options for iss, e.g. --ext-exc
    ./iss $args "$d/prog.dump" < "$inp" > /tmp/own_out.txt 2> /tmp/own_err.txt
    code=$?
    ok=1
    cmp -s /tmp/own_out.txt "$d/expected.out" || ok=0
    [ "$code" = "$(cat "$d/expected.exit")" ] || ok=0
    if [ -f "$d/expected.trace" ]; then cmp -s /tmp/own_trace.txt "$d/expected.trace" || ok=0; fi
    if [ -f "$d/expected.fault" ]; then grep -qF "$(cat "$d/expected.fault")" /tmp/own_err.txt || ok=0; fi
    if [ -f "$d/expected.stderr" ]; then
        while IFS= read -r line; do grep -qF "$line" /tmp/own_err.txt || ok=0; done < "$d/expected.stderr"
    fi
    if [ $ok = 1 ]; then echo "PASS $name"; pass=$((pass+1)); else echo "FAIL $name"; fail=$((fail+1)); fi
done
echo "$pass passed, $fail failed"
[ $fail = 0 ]
