# Восстановление и запуск · TL17 NEXT

**Сначала** распакуй ZIP в пустой каталог. Папка `snapshot/› содержит полный отслеживаемый срез проекта вместе с точками входа Actions. Здесь нет истории основной ветки. Папка `reference/› содержит вспомогательные данные, небольшие архивы и индексы. Папка `checks/› содержит сохранённые результаты. Команды этого документа запускаются из корня распаковки на Linux x86_64. Если читаешь копию из GitHub без ZIP, возьми обычный checkout ветки и используй из него штатные команды в разделе 4.

## 1. Сверь выдачу и начни локальную работу

Понадобятся Bash, Python 3.10+, GNU coreutils, diffutils, tar, xz, unzip, Git, GCC с C++17 и UBSan, binutils. Для медиатестов нужны библиотеки Mesa с llvmpipe, EGL, GL, X11, libva.so.2 и FFmpeg 7 с libavformat.so.61, libavcodec.so.61, libavutil.so.59. Для анализа HPKG нужен libzstd. Заголовки для этих проверок приложены. Временно исполняемые файлы должны размещаться на разделе с разрешённым выполнением.

```bash
set -euo pipefail
export PYTHONDONTWRITEBYTECODE=1
KIT="$PWD"
T=$(mktemp -d)
bash tools/verify.sh
cat CHECKPOINT.txt
python3 -B tools/check_snapshot.py --export snapshot "$T/work"
bash tools/offline-host.sh prepare
bash tools/native17.sh
bash tools/trial-isc.sh
bash tools/smoke.sh "$T/work"
bash tools/media.sh "$T/work"
(cd "$T/work" && bash tests/run002-rcs-mesa/check.sh "$KIT/reference/host/mesa")
(cd "$T/work" && python3 -B tests/run002-tl17/live-inputs.py "$KIT/reference/host/os-parts" "$KIT/reference/host/renku-media")
```

`tools/verify.sh› проверяет контрольные суммы, версии Git по индексам и содержимому, четыре архива, сопоставление отчётов и исходных версий. Статус FAILURE у №119 ожидается и проверяется. `tools/native17.sh› повторно проверяет ELF и символы без исполнения гостевых программ. `tools/smoke.sh "$T/work" --quick› выполняет лишь три первые группы. Для полного автономного повтора оригинальных Host, Full Host и CP35 с двумя историческими входами используй `bash tools/offline-host.sh all›. Доступны `bcs0›, `full› и `cp35› по отдельности. Временный репозиторий не имеет удалённой ветки и удаляется после тестов. Для публикации пользуйся рабочим деревом из раздела 3.

**Исправлен пробел восстановления.** Одна распаковка исходников не обеспечивала `git archive 43a09ab4…› в run-bcs0-host-tests.sh. Сейчас `host-baselines.pack› содержит исходный коммит этой проверки и `6ad37a38…› для CP35 с их деревьями. Никаких подмен старых файлов текущими. При повторе официального pipeline используй полный clone. Проверку подготовленного автономного стенда можно запустить без сборки через `prepare›.

## 2. Проверь первый патч в отдельной копии

```bash
python3 -B "$KIT/tools/check_snapshot.py" --export snapshot "$T/isc"
(
  cd "$T/isc"
  D="$PWD/experiments/run002/evidence/TL17-NEXT/isc"
  git apply --check "$D/TL17-LIVE119-ISC.patch"
  git apply "$D/TL17-LIVE119-ISC.patch"
  python3 -B tests/run002_live_closure.py -b
)
```

При необходимости воспроизведи старый отказ в третьем каталоге по `isc/README-RU.md›. После проверки примени подтверждённое решение с тестами в актуальном checkout. В архиве сохранены непосредственно изменяемые исходники, включая `boot/check-live-closure.py›. В составе самой ветки исправление пока только как патч в evidence. Успех на модели и №118 не гарантирует совпадения содержимого следующих HPKG.

## 3. Подключи актуальную ветку

```bash
REPO=Cadiocto/Haiku-GPU
BRANCH=fix/intel-extreme-n150
PIN=$(python3 -c "import json; print(json.load(open('reference/trees.json'))['snapshot']['commit'])")
git clone --branch "$BRANCH" --single-branch "https://github.com/$REPO.git" "$T/project"
git -C "$T/project" fetch origin "$BRANCH"
git -C "$T/project" merge-base --is-ancestor "$PIN" "origin/$BRANCH"
git -C "$T/project" log --oneline "$PIN..origin/$BRANCH"
git -C "$T/project" status --short --branch
git -C "$T/project" rev-parse HEAD 'HEAD^{tree}'
python3 -B tools/check_snapshot.py --clone "$T/project"
gh run list -R "$REPO" --branch "$BRANCH" --limit 15 --json databaseId,headSha,workflowName,status,conclusion,url
```

Если есть рабочий клон, сохрани незакоммиченные правки перед интеграцией. При расхождении истории сравни родителей и содержимое, не перезаписывай удалённые изменения. Проверка `--clone› предполагает доступ ко всем приведённым коммитам. Экспорт старого среза выполняй через `python3 -B tools/check_snapshot.py --export live119 "$T/live119"›. Доступны `start›, `live117›, `resume›, `live118›, `live119›, `components17›, `window8›, `agent-an›, `tl-base› и `snapshot›. Каждый экспорт создаёт отдельную папку вне комплекта и восстанавливает режимы файлов. Для анализа отчётов старых образов используй соответствующие версии анализаторов.

**Если Git CLI недоступен.** Через подключённый GitHub получи commit по имени ветки, сравни с PIN и прочитай затронутые пути. Для известного состояния используй проверенный экспорт. Работай с ним локально. Для публикации создай blobs, собери дерево на базе точного удалённого дерева, сравни с локальным индексом, создай обычный коммит с текущим родителем и обнови ref с expected_sha, force=false. При конфликте интегрируй изменения и повтори сверку. Для Actions используй запуски по commit SHA с событием push, задания, журналы и загрузку артефактов. При недоступной записи сохрани полный diff, логи и точку продолжения в REVIEW-RU.zip, продолжая другие доступные задачи. Не выдавай локальные SHA за опубликованные.

## 4. Внешние зависимости и первичная квалификация

| Ресурс | Закрепление или команда |
|---|---|
| [RenkuOS/Source](https://github.com/RenkuOS/Source/commit/1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d) | Полная история и теги для hrev. Отдельная чистая копия на каждую сборку |
| [intel/libva](https://github.com/intel/libva/commit/217da1c28336d6a7e9c0c4cb8f1c303968a675f1) и [FFmpeg](https://github.com/FFmpeg/FFmpeg/commit/a44ab44236a99ae26594fb3e14fe0c956210673d) | Нативные зависимости получает `experiments/run002/integration/build-media.sh›. Версии 2.22 и n6.1.5. FFmpeg 7.1.6 используется в Linux-тестах |
| Cross compiler | `ghcr.io/renkuos/cross-compiler@sha256:15816339daf3d6207da8e38fbce1380d382eb3c2726af31a27780e32ec1fb767› |
| Mesa | Для сверки команд приложена выборка Mesa 26.3.0 по `tests/run002-rcs-mesa/mesa.sha256›. Для полноценной сборки Iris закрепи выбранную совместимую ревизию. Исходные ориентиры порта Haiku — [Mesa](https://github.com/airos-works/mesa/tree/236dab66a36e8976c4774f49ebf828bec17f6df1) и [libdrm](https://github.com/airos-works/libdrm/tree/9f0c5d5f31e45fe6e41f219dee4e6b399b8877f6). Проверь соответствие ABI |
| Полные образы | ZIP №118 не вложен. Идентификаторы, ссылки и SHA в `reference/actions.json›. У №119 выпущена только диагностика |

В актуальном checkout из раздела 3 выполни штатные сценарии на текущем коде. Перед повтором выбирай новый временный каталог. Переменная OS должна указывать на чистый checkout закреплённой ОС.

```bash
cd "$T/project"
D=experiments/run002
W=$(mktemp -d)
mkdir "$W/cp35"
(cd "$D/review" && sha256sum -c cp35-replay-inputs.tar.xz.sha256)
tar -xJf "$D/review/cp35-replay-inputs.tar.xz" -C "$W/cp35"
CP35_REFERENCE_KIT="$W/cp35" bash "$D/review/replay-cp35.sh"
bash "$D/run-bcs0-host-tests.sh"
bash "$D/run-host-tests.sh"
bash tests/run002-m2/check.sh --all
bash tests/run002-m2-live/check.sh --tl17
bash tests/run002-m2-packed/check.sh
bash tests/run002-m2-desktop/check.sh
bash tests/run002-rcs-dma/check.sh
bash tests/run002-rcs-window/check.sh
python3 -B tests/run002_live_closure.py -b
bash "$KIT/tools/media.sh" "$PWD"
```

Для продолжительного теста 1080p в Linux с приложенными фрагментами Media Kit и заголовками FFmpeg 7 выполни команды ниже. Результаты каждого повтора записывай в отдельный каталог. На настоящем устройстве измерь показ отдельно.

```bash
H="$KIT/reference/host"
bash "$D/media/test-playback-hd.sh" "$H/renku-media" "$H/ff-sdk" "$W/hd"
python3 -B tests/run002_m7_regressions.py "$W/hd"
```

Для изолированной нативной сборки на машине с Docker, доступом к зависимостям и подходящим местом либо на GitHub Runner используй штатный процесс.

```bash
git clone https://github.com/RenkuOS/Source.git "$W/os"
git -C "$W/os" checkout --detach 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
bash "$D/integration/build-native.sh" "$W/os" "$W/native"
```

## 5. CI и сохранение прогресса

Проверь действующие фильтры перед каждым выпуском. В проверенном срезе `n150-components.yml› запускается при push изменений integration или самого workflow. `n150-window-reference.yml› реагирует на research/tl17-window. `n150-offline-pipeline.yml› вызывает `n150-live.yml› на содержательных изменениях рабочих путей. Обновления только журналов, evidence, research или integration не запускают этот Live. Встроенное ограничение `n150-build› объединяет нативную сборку и Live. Не вытесняй ожидающее задание новыми запусками. Проверяй состав SHA и фактические стартовавшие workflow. Пометку [skip ci] оставь для чисто документальных точек, когда проверки не требуются.

Для каждого запуска сохрани ID, попытку, журнал первой ошибки, состав и хеши. Дожидайся через `gh run watch RUN_ID -R Cadiocto/Haiku-GPU --exit-status› либо наблюдай задания через интеграцию. Если команда завершилась ошибкой, сразу получи лог, локализуй причину и повтори исправленную проверку. Для проверки хеша ZIP используй оригинальный архив GitHub. Обычная распаковка через gh run download исходные байты ZIP не сохраняет.

```bash
# Пример для архивного №118, только если нужна повторная проверка оригинала
cd "$KIT"
gh api "repos/$REPO/actions/artifacts/18055627691/zip" > "$T/118.zip"
echo "5153922dcbc47a4d08d2146c588c6a0147feb5619a1d6b398edf9a17422a931a  $T/118.zip" | sha256sum -c -
unzip -p "$T/118.zip" RenkuOS-N150-BCS0-Live.iso > "$T/118.iso"
echo "b5ab1fe4653cc5a080d175dd5fdac7bed9e57953abc53d79ce82b16d3547afd7  $T/118.iso" | sha256sum -c -
python3 -B tools/check_snapshot.py --export live118 "$T/tree118"
python3 -B snapshot/experiments/run002/evidence/TL17-Y/check-disks.py "$T/118.iso" "$T/118.zip" reference/CP37D-BCS0-offline-evidence-118.zip "$T/tree118" 35b4b2c7c7faf9ce64c60a6f4f47ccf2d3b82f4c 52307367994
```

После каждого блока открой первые строки всех четырёх журналов и сопоставь с деревом и текущими заданиями CI. Пример записи в `experiments/run002/evidence/TL17-NEXT/RESUME-TEMPLATE.md›. Сохраняй сведения прямо в GitHub, чтобы следующий исполнитель мог продолжить даже при потере чата. Не коммить данные доступа, частные фотографии и персональные журналы ноутбука.
