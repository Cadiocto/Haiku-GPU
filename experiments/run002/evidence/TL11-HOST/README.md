# TL11 · проверка исходников сборки №104

Отдельное дерево 31749a4b5234735be26c9b12354eae5a533e6e64,
Git tree b4fb434828dcd5ad86fb6636424e6f797d72d672. Полные исходные
трассы хранятся в архиве приёмки. full-host.sha256 связывает локальные
журналы с этой точкой. Независимые журналы раннера приложены к Actions.

Из корня репозитория в Linux выполняются команды

```bash
export N150_TL06_LOG="$PWD/bcs-exact-va"
export N150_TL04_LOG="$PWD/bcs-exact-joined" N150_TL05_LOG="$PWD/bcs-exact-windows"
bash experiments/run002/run-bcs0-host-tests.sh
python3 -B experiments/run002/evidence/TL11-HOST/sessions.py . "$N150_TL06_LOG" --full
export N150_TL06_LOG="$PWD/full-exact-va"
export N150_TL04_LOG="$PWD/full-exact-joined" N150_TL05_LOG="$PWD/full-exact-windows"
bash experiments/run002/run-host-tests.sh
bash tests/run002-vtd-native/check-return-regression.sh . 31749a4b
bash tests/run002-vtd-native/check-submission-regression.sh . 31749a4b
python3 -B experiments/run002/evidence/TL11-HOST/guard-cost.py .
```

Контрольные пары на Inherited и Mixed при STOP=0/1 и конечном CTL=0/1
прошли на модели. Отдельно проверены все пять границ записи и случаи
отзыва до и после LOAD. 20 отмен по дедлайну вернули предыдущий корень,
7/7 PTE, соседей, HWSP и доступ к экрану, без объявления retirement.
780 искусственных противоречий привели к защитному удержанию.
Две фикстуры начального legacy на каждом маршруте заблокированы до DMA.

Замер 32 пар на Linux включает тестовые перехватчики и доступ к RAM.
Время пяти вызовов не охватывает подготовку, приём результата и возврат.
Сравнение с 90 мс на Chuwi требует реального теста после приёмки.

## Повтор 945 сессий и подготовка ОС

Для журналов в архиве `host` указаны настоящие локальные пути. Первая
попытка подготовки из неполной истории остановилась на определении hrev.
После получения тегов и истории на неизменном 1bc93cc8 повтор выполнен в
новой рабочей копии. См. os-stage.log и os-live.log. Файлы данной серии
проверяются в этом каталоге командой `sha256sum -c stage.sha256`.

Сессии проверены на дереве 31749a4b с параметром `--full`. Во всех
945 случаях сведены записи обоих анализаторов и отдельная проверка syslog
без панели. Положительные строки HARDWARE_PASSED в трассах являются
входными данными модели. Ядро отдельно не подтвердило ни одну из них.
