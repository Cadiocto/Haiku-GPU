# Воспроизведение проверки №150

Linux x86-64, GCC 14.2, C++17, UBSan, Python 3.12, Git, Bash и coreutils. Вход для повторения зафиксирован в [списке исходных файлов](fixture-list.txt) и [ведомости трасс](traces.sha256). Для программных GL-тестов дополнительно нужны Mesa EGL, llvmpipe, softpipe и ASan. Запускай после проверки материалов в отдельной рабочей копии.

## Основной прогон

В приложенном автономном комплекте выполни `bash replay.sh`. Понадобятся компилятор и системные инструменты. Все входные файлы первого прогона включены. В GitHub тот же прогон доступен через `replay-iris.sh`.

Для запуска из репозитория укажи абсолютные пути в переменных. `BASE` указывает на чистую копию 92cf3520f473ec8bddb990ef7fb2230877f84f25, `I42` на распакованный [CPU-артефакт 18309386362](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52914338388/artifacts/18309386362) с SHA-256 `c62384c1d0600860b9cc85793b1731d45ab1531aa0d27e4147abd6338d64a275`. `R` указывает на папку этого документа.

```bash
bash "$R/replay-iris.sh" "$BASE" "$I42"
```

Сценарий проверяет Git-идентификаторы 113 исходных файлов и SHA-256 24 записей №42, собирает исходный и изменённый варианты во временном каталоге. В файлы рабочей ветки ничего не пишет. Копии из комплекта нужны только для теста, срез не заменяет полную ветку проекта.

1. [check-session.py](check-session.py) использует фактические submit, observe, releaseCompleted и disconnect с моделью владельца. Исходная версия отказывает на №3 после выдачи ресурсов. Предложенная доходит до №6 и отказывает до выдачи. Квитанция и возврат принимаются по одному разу, предыдущий результат сохраняется. Тест завершается успехом при воспроизведении именно этих границ.
2. [check-first-frame.py](check-first-frame.py) проверяет все три режима CPU-захвата, сопоставляет хеши входов, формы запросов и 282 намеренных изменения. Он использует функции проверки №149 в одноразовой копии. Исторический сценарий №149 ожидает старую границу cold-renew, его исходный результат относится к старой ревизии.
3. [check-file.sh](https://github.com/Cadiocto/Haiku-GPU/blob/92cf3520f473ec8bddb990ef7fb2230877f84f25/tests/run002-iris/check-file.sh) с расширением выводит отдельную строку для 20 новых RAM-заданий и восьми несовместимых пар. Серия из 35 отправок в тесте файлового уровня работает с имитатором, она не доказывает 35 завершений на уровне NativeRcsIrisSession.
4. После реализации второго кадра сохрани эти результаты для исходной точки. Сделай отдельный тест успешного выполнения №6 и №7 через изменённый сеанс, с новыми проверками данных и отказов, затем расширяй на №8–35. Одна замена ожидаемого номера отказа недостаточна.

## Дополнительные прогоны

Выполняй на полных снимках GitHub. `PRIOR` указывает на 72003e93feef7169cf0b5983fecc18ff5800cc8c, `LATER` на 350fcb67f825e4932f2253b4995dc9e868c5437e, `PROPOSED` на отдельную копию BASE с применёнными предложениями. `INC` указывает на include Mesa 236dab66a36e8976c4774f49ebf828bec17f6df1. Скрипт проверки архивов принимает оригинальные ZIP [№150](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52928409353/artifacts/18315213858) и [№36](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52928409425/artifacts/18313999588). Нужны unzip и file.

```bash
bash "$R/verify-150.sh" "$BASE" "$NATIVE_ZIP" "$WINDOW_ZIP"
(cd "$BASE" && python3 -B tests/run002-tl18-desktop/check-suite.py)
(cd "$LATER" && bash -n experiments/run002/app_server/N150-Run.sh && python3 -B tests/run002-tl18-desktop/suite-system.py)
bash "$R/check-rotation-routing.sh" "$BASE"
bash "$R/check-paired-direct.sh" "$BASE" "$PRIOR/experiments/run002/app_server/N150ScreenDamage.cpp"
KHRONOS_HEADERS="$INC" SANITIZE=address,undefined bash "$BASE/tests/run002-iris/check-exchange-target.sh" "$PRIOR/experiments/run002/rcs"
python3 -B "$R/check-exchange-lifetime.py" "$BASE" "$INC"
bash "$R/check-abi.sh" "$BASE" "$PROPOSED" "$INC"
python3 -B "$R/check-proposal.py" "$PROPOSED" "$INC"
bash "$R/check-client-150.sh" "$BASE" "$INC"
bash "$R/check-client-150.sh" "$PROPOSED" "$INC"
```

[Проверка Media Kit](VIDEO-REPLAY-RU.md) описывает подготовку FFmpeg SDK. Все результаты этого обзора относятся к хосту и сборочным артефактам. Новых загрузок QEMU, нативного запуска на системе или испытаний N150 в этом цикле приёмки не было.
