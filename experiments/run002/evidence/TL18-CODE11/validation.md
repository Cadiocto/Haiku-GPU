# TL18 · контроль перед переносом

Физический N150 не запускали. Состояние кодовой базы до исправления анализатора — 8269489b1c6efe6b8dbf57166b5f54d1fda5fc84. Нативное исправление относится к анализу на хосте. Его проверяет [№131](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52511085876) для 207445979a8cfdb780d714878ea48e0efc840ba4. [№130](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52496105059) остановилась до Live. В replay130.txt сначала напечатана её исходная ошибка, в конце результат нового анализа тех же файлов.

## Как восстановить черновик из одного GitHub

На свежем клоне сверь актуальное состояние с AGENTS.md и журналами. Скопируй каталог wip из этого коммита, если пути изменились. Для независимого воспроизведения команд в полном клоне с сохранёнными Git-объектами выполни из корня

```bash
set -eu
base=8269489b1c6efe6b8dbf57166b5f54d1fda5fc84
save="$PWD/experiments/run002/evidence/TL18-CODE11/wip"
tmp=$(mktemp -d)
idx="$tmp/index"
(
 export GIT_INDEX_FILE="$idx"
 git read-tree "$base"
 git apply --cached --whitespace=error "$save/iris.patch" "$save/desktop.patch"
 git diff --cached --check "$base"
 test "$(git write-tree)" = f323764f0c09ea44341586a83baf83ab76b2499b
 mkdir "$tmp/recovered"
 git checkout-index -a --prefix="$tmp/recovered/"
)
echo "$tmp/recovered"
```

Команды работают с временным индексом, оставляют основной индекс и файлы пользователя без изменений. Это старый срез для сравнения. Интегрируй перенос в свежую ветку по разделу 3 задания. В самом ZIP для этого уже есть отдельная копия WORK и контрольная CLEAN.

## Повторяемые проверки

В Linux использованы git, C++17, GNU binutils, Python 3, FFmpeg 7.1.6 и Mesa llvmpipe. Из корня дерева с патчами выполни проверки. Переменные KIT и W обозначают абсолютный каталог распакованного ZIP и рабочую копию соответственно.

```bash
python3 -B tests/run002_native_stack_test.py
bash "$KIT/tools/test.sh" quick "$W"
bash "$KIT/tools/check-draft.sh" "$W"
bash tests/run002-tl18-desktop/check-regions.sh "$KIT/reference/host/os-parts"
bash "$KIT/media11/check.sh" "$W"
```

- №130 повторён на исходном ZIP 18136559683. SHA-256 b7b1e4794f2c7e6dbce2d2f82692b193333920f831c70908d58c3bea6ceff3e1. Нативные компоненты 18135508024, SHA-256 d306f5de5dfe81f84a4acbea4659c91dafbe2bcc3aed01f9d9cd24daf3e8cdc5. Сверено 47 записей в четырёх манифестах. Локальный повтор проверяет аудит и состав. Полная сборка проверяется отдельно.
- [Эталон Iris №7](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52498944881/artifacts/18136405836) прошёл контроль SHA256SUMS. Сверены обе записи тестового драйвера с Mesa и layout.txt. Новая серия использует compute 768 Б, прежняя контрольная серия 744 Б. Это разные тестовые данные.
- [Окна №18](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52496105067/artifacts/18134307032) прошли контроль SHA256SUMS, Xvfb и llvmpipe. Поворот и потеря подтверждения дополнительно проверены на BRegion с подменой ioctl.
- Черновики проверены совместно. В 2D прошли 12 сценариев загрузки, 58 искажений поверхностей, сравнение областей, возврат к CPU. Стенд Iris проверяет четыре контекста и заголовки команд. Остальные операнды в частях теста синтетические.
- Видео проверено на чистой базе. Сверены 2360 команд HEVC, 468 слов AV1 и VP9 вместе. Доказательства пути на VCS и экране остаются обязательными.
