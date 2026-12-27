# TL14 · независимый повтор эксперимента с общим GT

Источник тестов и демонстрационного diff — дополнение Technical Team Lead
RENKU-N150-TL14-GT-CHECK-RU.zip, SHA-256
146f209aa207554f4d488b302167289bfce0d55ec2bf62f5001792bc242ec25c.
Проверены все 16 записей. Журналы получены заново. Повторять в Linux из
корня репозитория в чистых копиях, g++ 14, UBSan и Python без оптимизации.

```bash
set -euo pipefail
A=$PWD/experiments/run002/evidence/TL14-GT
T=$(mktemp -d)
git clone -q --no-hardlinks --no-checkout . "$T/f6"
cd "$T/f6"
git checkout -q --detach "$(head -1 "$A/baseline.txt")"
test "$(git rev-parse HEAD^{tree})" = "$(sed -n 2p "$A/baseline.txt")"
tail -6 "$A/baseline.txt" | sha256sum --quiet -c -
python3 -B "$A/check-f6.py" observe > "$T/before.log"
gzip -dc "$A/local-model.diff.gz" > "$T/experiment.diff"
git apply --check "$T/experiment.diff"
git apply "$T/experiment.diff"
python3 -B "$A/check-f6.py" strict > "$T/after.log"
python3 -B "$A/compare.py" "$T/before.log" "$T/after.log"
```

Демонстрационный diff предназначен только для копии F6. На текущей
реализации запускать check-f6.py strict без применения патча. Журнал
с результатом HARDWARE_PASSED от тестовой модели не доказывает
работоспособность оборудования.
