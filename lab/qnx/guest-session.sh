# Sourced in the lab serial shell after QNX startup.
export PATH=/data/iris:$PATH
export LD_LIBRARY_PATH=/data/iris/lib:$LD_LIBRARY_PATH
export TERM=qansi
export IRIS_DATA_DIR=/data/iris-state

if ! irisctl status --json >/dev/null 2>&1; then
    iris-analyzerd --data-dir "$IRIS_DATA_DIR" >/tmp/iris-analysis.log 2>&1 &
    iris_lab_daemon=$!
    for iris_lab_retry in 1 2 3 4 5; do
        if irisctl status --json >/dev/null 2>&1; then break; fi
        if ! kill -0 "$iris_lab_daemon" 2>/dev/null; then break; fi
        sleep 1
    done
    unset iris_lab_retry iris_lab_daemon
fi
if irisctl status --json >/dev/null 2>&1; then
    iris
else
    printf '%s\n' 'IRIS analysis service did not start. Check /tmp/iris-analysis.log.' >&2
fi
printf '%s\n' 'IRIS lab: type iris to reopen the dashboard or shutdown to stop the VM.'
