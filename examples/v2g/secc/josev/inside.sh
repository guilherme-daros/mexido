# Runs inside the container started by run.sh.
car=$1
shift
ip link add v2g0 type veth peer name v2g1
ip link set v2g1 up
ip link set v2g0 up
for _ in $(seq 50); do  # wait until the link-local address may be used
    ip -6 addr show dev v2g0 scope link | grep inet6 | grep -qv tentative && break
    sleep 0.1
done

timeout 60 /secc v2g0 --once "$@" >/tmp/secc.log 2>&1 &
charger=$!
for _ in $(seq 50); do grep -q ready /tmp/secc.log && break; sleep 0.1; done

PYTHONPATH=. NETWORK_INTERFACE=v2g0 LOG_LEVEL=INFO timeout 55 python iso15118/evcc/main.py \
    "iso15118/shared/examples/evcc/iso15118_20/evcc_config_$car.json" >/tmp/car.log 2>&1 &
wait $charger
result=$?
sleep 1
cat /tmp/secc.log
echo "--- car"
grep -E 'ession ended|terminated|Reason|Communication session' /tmp/car.log | cut -c1-300 | tail -3
if grep -E '^(ERROR|CRITICAL)|Traceback|FAILED|WARNING' /tmp/car.log | cut -c1-600 | head -8 | grep .; then
    result=1
fi
[ $result = 0 ] && echo "PASS" || echo "FAIL"
exit $result
