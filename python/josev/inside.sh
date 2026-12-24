# Runs inside the container started by run.sh: <car config> <EIM|PNC> <charger codec> <car codec>
car=$1 auth=$2 charger_codec=$3 car_codec=$4
ip link add v2g0 type veth peer name v2g1
ip link set v2g1 up
ip link set v2g0 up
for _ in $(seq 50); do  # wait until the link-local address may be used
    ip -6 addr show dev v2g0 scope link | grep inet6 | grep -qv tentative && break
    sleep 0.1
done
export NETWORK_INTERFACE=v2g0 LOG_LEVEL=INFO PYTHONUNBUFFERED=1

AUTH_MODES=$auth PROTOCOLS=ISO_15118_20_AC,ISO_15118_20_DC timeout 100 \
    python /start.py "$charger_codec" iso15118/secc/main.py >/tmp/charger.log 2>&1 &
charger=$!
for _ in $(seq 200); do grep -qi 'server started\|listening' /tmp/charger.log && break; sleep 0.1; done
timeout 90 python /start.py "$car_codec" iso15118/evcc/main.py \
    "iso15118/shared/examples/evcc/iso15118_20/evcc_config_$car.json" >/tmp/car.log 2>&1
kill $charger
wait $charger 2>/dev/null

[ -n "${VERBOSE:-}" ] && cat /tmp/charger.log /tmp/car.log
result=PASS
check() { grep -qE "$2" "/tmp/$1.log" || { echo "$1 log lacks: $2"; result=FAIL; }; }
version() { [ "$1" = mexido ] && echo 'EXI Codec version: mexido' || echo 'EXI Codec version: [0-9]'; }
check charger "$(version "$charger_codec")"
check car "$(version "$car_codec")"
check charger 'Decoded message .*SessionStopReq'
check car 'Decoded message .*SessionStopRes.*"ResponseCode": ?"OK"'
if [ "$auth" = PNC ]; then
    check charger 'Decoded message .*AuthorizationReq.*"SignatureValue"'
    check car 'Decoded message .*AuthorizationRes.*"ResponseCode": ?"OK"'
fi
# JosEV's AC simulator logs "Both Max ... are set" with the Java codec too.
if grep -hE '^(ERROR|CRITICAL)|Traceback|EXI(En|De)codingError|FAILED|ignature verification failed' \
    /tmp/charger.log /tmp/car.log | grep -v 'Both Max .* power are set, Just one is allowed' | cut -c1-500 | head -8 | grep .; then
    result=FAIL
fi
echo "$result: $car, $auth, charger with $charger_codec, car with $car_codec," \
    "$(grep -c 'Decoded message' /tmp/charger.log) requests"
[ $result = PASS ]
