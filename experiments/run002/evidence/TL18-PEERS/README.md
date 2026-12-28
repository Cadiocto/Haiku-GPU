# TL18 · Проверка опубликованного дерева и временной остановки BCS

Дерево для файлов p-* получено через git archive 60c968ef899aad62dc3be98414242822eb728d7b. Каждый код возврата равен 0.

* p-bcs — bash experiments/run002/run-bcs0-host-tests.sh
* p-full — bash experiments/run002/run-host-tests.sh
* p-stage — N150_CHECK_DESKTOP=1 python3 -B tests/run002-tl17/live-inputs.py "$H/os-parts" "$H/renku-media"

В пустом рабочем каталоге с копией этих файлов можно проверить исходные отчёты.

```bash
set -euo pipefail
for n in p-bcs p-full p-stage; do
    base64 -d "$n.xz.b64" | xz -d > "$n"
done
sha256sum -c RAW.sha256
```

Отдельные журналы pause относятся к последующему изменению. Успешная остановка остальных движков и получение отображения без LOAD проверены в модели. Исполнение RCS/VCS на ноутбуке не проверялось.
