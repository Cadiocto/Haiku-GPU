# Восстановление и проверки

## 1. Контрольные точки

- Репозиторий [Cadiocto/Haiku-GPU](https://github.com/Cadiocto/Haiku-GPU/tree/fix/intel-extreme-n150). Ветка `fix/intel-extreme-n150`. Не перепутай с отдельным проектом OpenIndiana.
- В полном архиве `HEAD.txt` содержит SHA передачи, `CODE.txt` — SHA исходного кода №15. Живой HEAD имеет приоритет после сравнения истории. По GitHub без архива открой `experiments/run002/research/tl18-coordination/lead-144-forward16/`. В этой папке находятся задание, правки, результаты и координаты входов. Найти коммит передачи можно командой `git log -1 --format=%H -- experiments/run002/research/tl18-coordination/RESUME-16-RU.md`.
- `snapshot/` содержит AGENTS.md и четыре полных журнала на дату передачи. `baseline/` — только 75 входных файлов из 3bd0a78d для тестов без сети. Сверка через git hash-object в `records/baseline-git-objects.txt`. Никогда не копируй эти каталоги поверх новой ветки. `records/commits.tsv` и `records/delta-144.tsv` фиксируют историю и дельту.
- `repro/native/` содержит шесть ELF №144 только для чтения анализатором. `reference/` содержит проверенный CPU-артефакт Iris №31 и четыре эталонных RGBA. Заголовки `headers/` взяты из airos-works/mesa 236dab66, см. `records/mesa-headers.txt`. Они нужны только для локального клиента. Остальные зависимости и крупные файлы получает исполнитель из GitHub.
- В доступной копии №15 остались предыдущие входные комплекты и ссылка на временный каталог, которого в текущей среде нет. Непереданные изменения вне GitHub подтвердить невозможно. Если видишь исходный worktree, до любых изменений сохрани staged, unstaged и untracked файлы проекта. Сверь изменения с 3bd0a78d и свежей веткой. Не восстанавливай старые патчи повторно.

## 2. За первые минуты

Распакуй комплект вне каталога Git. Запусти из корня архива на Linux x86_64 с Bash, Python 3, Git, g++17, GNU binutils, coreutils и UBSan. Для второй команды нужен Mesa EGL с llvmpipe и softpipe. Физических устройств не требуется.

```bash
KIT="$PWD"
bash tools/verify.sh --replay
bash tools/software-gl.sh
```

Первая команда проверяет SHA-256, ожидаемый отказ старой сборки, 20 тестов стека, 9 структурных сценариев, трассы, поля Gen12, обе пробные правки на изолированных методах и BView на сохранённом буфере. Вторая компилирует полный Linux-клиент до и после правки, подаёт фактические RGBA в модель BView. Успех воспроизведения старого отказа будет помечен OLD_NATIVE_AUDIT=FAIL. Сохрани настоящий статус при недоступности зависимостей, восполни их или перенеси конкретную проверку на runner. Для разработки не требуется повторять тесты всех предыдущих сборок по порядку.

## 3. Получение исходников

При наличии копии начни с git status, git diff, git diff --cached, git ls-files --others --exclude-standard и git worktree list. Для нового чистого рабочего каталога вне ZIP исполни следующее. Используй свой каталог с достаточным местом.

```bash
WORK=$(mktemp -d)
REPO="$WORK/Haiku-GPU"
OS="$WORK/RenkuSource"
git clone --branch fix/intel-extreme-n150 --single-branch https://github.com/Cadiocto/Haiku-GPU.git "$REPO"
git clone --filter=blob:none --no-checkout https://github.com/RenkuOS/Source.git "$OS"
git -C "$OS" checkout --detach 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
git -C "$REPO" fetch origin fix/intel-extreme-n150
bash "$KIT/tools/start.sh" "$REPO"
git -C "$REPO" diff --stat "$(cat "$KIT/HEAD.txt")"..origin/fix/intel-extreme-n150
```

Если прямой Git недоступен, используй подключение GitHub. Получи commit ветки, tree, сравнение, содержимое файлов на фиксированном SHA, метаданные запусков и артефактов. Сверяй blob SHA локально. Получай только нужные каталоги. Для работы без полной истории перенеси зависящие от неё тесты на runner. Недоступность одного транспорта не должна останавливать работу. Большие исходники, инструментальную цепочку, Mesa, libdrm, FFmpeg и компоненты загружай сам или используй pinned checkout текущего workflow. Сверяй `RenkuOS/Source` с 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d, Mesa с 236dab66a36e8976c4774f49ebf828bec17f6df1, libdrm с 9f0c5d5f31e45fe6e41f219dee4e6b399b8877f6 при неизменных pin в проекте.

## 4. Интеграция и локальный цикл

После чтения правок, проверки актуальности и сохранения предыдущей работы примени только отсутствующие изменения. При изменении тех же строк сделай содержательное слияние. Включи регрессии в тесты основного проекта, обнови проверки зависимых источников и манифесты.

```bash
cd "$REPO"
git apply --check "$KIT"/proposals/*.patch
# Только если обе правки нужны и --check завершился успешно
git apply "$KIT"/proposals/*.patch
git diff --check
python3 -B tests/run002_native_stack_test.py
python3 -B experiments/run002/research/tl18-iris/test-draw-objects.py
bash tests/run002-iris/check-measurements.sh "$OS/headers/os/drivers/PCI.h"
N150_GL_WINDOW_PBOS="$KIT/reference/pbo-rgba.bin" bash tests/run002-bview/check.sh
bash tests/run002-desktop-load/check-window.sh "$OS"
python3 -B tests/run002-tl18-desktop/suite-system.py
python3 -B experiments/run002/research/tl18-coordination/owner-13/test-review-suite.py
python3 -B tests/run002_live_closure.py
python3 -B experiments/run002/boot/media/test_guest_probes.py
python3 -B experiments/run002/boot/media/test_private_mesa.py
ASAN_OPTIONS=detect_leaks=0:quarantine_size_mb=32 bash "$KIT/tools/host.sh" "$REPO" "$OS" --full
```

Не применяй патчи автоматически при повторе. Короткий комплект `tools/host.sh` без --full проводит семь проверок. С --full добавляет два общих набора и требует историю с 43a09ab4df7f9adf9d76eacb4461dc249a09bc44. Он сохраняет отдельные логи, коды и хеш рабочей дельты. На новом срезе эти девять наборов должен выполнить исполнитель. Команды для дополнительных VCS, RCS и staging бери с текущего `.github/workflows/n150-live.yml`. Для `tests/run002-tl18-desktop/check-direct-native.sh` нужен отдельный временный клон ОС после stage-live-media.sh. Не меняй чистый эталон. Поддержи тесты активации, отказа, возврата, медиа, точного вывода и сопоставления смешанной нагрузки.

## 5. GitHub Actions

На данном срезе `.github/workflows/n150-offline-pipeline.yml` запускается push в рабочую ветку. Дождись свободной общей очереди. Для общего нативного прогона включи точный маркер `[desktop session]` в сообщение последнего коммита с реальным изменением, на которое реагирует workflow. Не ставь `[skip ci]` и `[components only]` на этот коммит. Изменения только четырёх журналов, research и evidence не запускают основной pipeline. Отдельный workflow_dispatch n150-live.yml имеет иной путь выполнения. Сверь фактический TL18_PROFILE=1 и N150_NATIVE_MESA=1.

- Чтобы получить совместимый Iris-эталон, включи в тот же интеграционный SHA содержательное изменение клиента трассировки, проверок или манифеста в `experiments/run002/research/tl18-iris/**`. Сверь триггеры `n150-iris-reference.yml` и `n150-window-reference.yml`. Запуски разных workflow с одинаковым номером не взаимозаменяемы.
- Проверь статус по run ID, head_sha и attempt. Stage 5 проверяет `experiments/run002/kernel/verify-native-outputs-bcs0.sh`. После сборки сам скачай новый evidence и повтори `python3 -B tests/run002_native_stack.py "$NATIVE"` для каталога свежих ELF. После первой ошибки продолжи цикл исправления. При изменении кода нужен новый запуск по новому SHA.
- В итоговой ревизии проверь 13 гостевых проб согласно актуальному комплекту, фактическое количество по манифесту, оба запуска QEMU/OVMF на отдельных копиях, модули, хеш ядра внутри BFS, закрытие зависимостей, направленность вращения, журналы и полноту N150-Results.zip. Скачай и проверь сам распакованный Live и его SHA-256, отдельно проверь внешние ZIP.
- Данные прошлых запусков записаны в `records/actions.json`. Для повторного получения только при необходимости используй GitHub Actions или `bash "$KIT/tools/get-artifact.sh" 18239349698 "$WORK/evidence144.zip"`. Нужен авторизованный gh. Архив нативных компонентов №144 имеет ID 18237886850. Не бери его за основу нового ISO. Если артефакт истёк, используй сохранённый вход либо воспроизведи из точного SHA. При отсутствии ZIP в GitHub можно повторить первичный анализ непосредственно на файлах из распакованного `native/` №144.

## 6. Сохранение и передача

Каждый законченный блок публикуй обычным коммитом в fix/intel-extreme-n150 вместе с тестами и всеми четырьмя журналами. Сначала сравни удалённую ветку, используй текущий HEAD как родителя. При работе через API обновляй ref с expected_sha текущего HEAD и force=false, после записи перечитай HEAD и файлы. При расхождении сохрани изменения и совмести версии. Не меняй main.

| Журнал | Что поместить в начало |
| --- | --- |
| RUN-LOG.md | Причина, среда, входной SHA, команды, коды, результат, ссылки на run/job, артефакты и контрольные суммы |
| RUN-STATE.md | Последний возобновляемый шаг, первый открытый сбой, текущая сборка, первая следующая команда, где сохранён незавершённый код |
| PROJECT-STATE.md | Что работает у владельца, что пока только на хосте, что мешает цели, статус допуска к загрузке |
| experiments/run002/QUALIFICATION.md | Отдельно по 2D, композиции, Iris, каждому кодеку, возврату и плавности. Разделяй модель, native, QEMU, физический Live и установленную ОС |

В том же коммите указывай известный входной SHA. Точный SHA коммита изменений и результаты последовавшей сборки внеси следующей записью, не создавая циклической ссылки. Не стирай старую хронологию. Добавляй профильные документы и воспроизводимые доказательства в experiments/run002/evidence/. Держи промежуточную работу восстанавливаемой, особенно перед долгим CI или лимитом чата. Исполнитель не утверждает собственную приёмку.

Для проверки архива с уже одобренного физического теста используй парсер ревизии образа. Сверь SHA с исходниками сборки, а не с более поздним коммитом журналов.

```bash
python3 -B experiments/run002/research/tl18-coordination/owner-13/review-suite.py "$RESULTS" --build "$BUILD_SHA"
```

## 7. Минимальный повтор при потере архива

В каталоге передачи GitHub сохранены текстовые инструкции, правки, исходник проверки методов и логи. Из корня актуального полного клона можно воспроизвести сравнение двух правок без копии ZIP и без изменения рабочей ветки.

```bash
set -euo pipefail
D=experiments/run002/research/tl18-coordination/lead-144-forward16
T=$(mktemp -d)
mkdir -p "$T"/{baseline,tests,proposals}
cp "$D"/proposals/*.patch "$T/proposals/"
cp "$D/tests/check-proposals.py" "$T/tests/"
git archive 3bd0a78d87878d27c47dda4917ed189c31469cff \
  experiments/run002/media/Gen12Av1Wa.h experiments/run002/rcs/iris-client.cpp \
  | tar -xf - -C "$T/baseline"
python3 -B "$T/tests/check-proposals.py"
```

Полный тестовый комплект передан отдельно. Для текущей рабочей ревизии запусти её собственные проверки и сравни их с результатами в records/. Сохранённые в GitHub методы воспроизводят узкую проверку исправлений и не требуют загружать ISO.
