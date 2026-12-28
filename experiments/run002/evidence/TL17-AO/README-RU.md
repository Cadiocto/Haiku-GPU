# TL17-AO · Проверка упаковки Live после №119

База abb2f3c9f962850b7223fbffdf7f85ff12dff4ed, Linux x86_64, Debian 13.
Артефакт 18060282794, BCS0-ESP-VERIFY.log подтверждает 52 активных пакета и отказ при libass-0.17.5-2-x86_64.hpkg. BOOTX64.EFI совпал. У №119 выпущена только диагностика.

В отдельной копии базы выполнены команды из корня проекта.

```bash
P=experiments/run002/evidence/TL17-NEXT/isc/TL17-LIVE119-ISC.patch
git apply --check "$P"
git apply --include='tests/*' "$P"
python3 -B tests/run002_live_closure.py LicenseOverlay.test_allowed_pair_both_orders_and_content_audit
# before.log, ожидаемый rc=1, четыре ошибки ambiguous overlay data/licenses/ISC
git apply --include='experiments/*' "$P"
python3 -B tests/run002_live_closure.py -b -v
# trial.log, rc=0, 17/17
```

В рабочей версии дополнительно проверены наличие обоих уведомлений и извлечение исходных байтов. В журнале для каждого члена видны HPKG, тип, режим, путь, длина и SHA-256. Разрешена только указанная пара по точному пути. Проверки загрузчика, автозапуска, активации и остальных наложений сохранены. Оба исходных текста остаются в своих HPKG. В общем каталоге packagefs виден один путь.

```bash
python3 -B tests/run002_live_closure.py -b -v
# after.log, rc=0, 18/18
python3 -B tests/run002-tl17/live-inputs.py "$KIT/reference/host/os-parts" "$KIT/reference/host/renku-media"
# rc=0, проверены исходники упаковки, включая Media Kit и app_server
```

Для следующего ISO выполнить в чистом каталоге вывода из корня проекта.

```bash
python3 -B experiments/run002/boot/check-live-closure.py "$ISO" --notices "$OUT/notices"
sha256sum "$OUT/notices"/ISC.*
```

Сопоставить результаты с ISC_MEMBER, ISC_OVERLAY и RUNTIME_CLOSURE=PASS в BCS0-ESP-VERIFY.log. Нужна проверка всех реальных HPKG, QEMU/OVMF и архива новой сборки. Запуска на ноутбуке не было.
