# TL17-BH · Отдельные программы для проверки Live

Добавлен перенос из проверенной сборки того же SHA. Только три пользовательских ELF и сопутствующие материалы проходят через список разрешённых путей. Программы размещаются в data/n150-va с режимом 0755, без глобальной регистрации и без изменений UserBootscript. Образу не передаются второй драйвер и тестовый аппаратный поставщик. Проверяются SHA-256, режим, владелец и зависимости. Тест поверхностей CPU включает объект из библиотеки app_server с импортами open и __ioctl и проверяет нулевое количество запросов.

```bash
m=experiments/run002/boot/media
rev=a983ff879a1ba32b473c983e5f48787da7524d53
digest=e12398ba6fa284eddeaa05189c06d7feb0a53d81623b10d72b60836dc6999b0e
python3 -B "$m/test_current_run.py" comp18.zip "$rev" "$digest"
python3 -B "$m/test_private_va.py" comp18.zip "$rev" os "$digest"
python3 -B "$m/test_probes.py" comp18/native-components "$rev"
bash tests/run002-va-query/check-renku-headers.sh os
bash tests/run002-va-query/check.sh ff-sdk libva
bash experiments/run002/integration/check-host.sh
```

Получено rc=0 на всех командах. Проверка запроса на Linux использует подмену доступа к устройству. Подлинные ответы VCS и выполнение в RenkuOS здесь не подтверждены. Старый №18 служит для проверки процедуры переноса, не заменяет компонентный архив новой ревизии.
