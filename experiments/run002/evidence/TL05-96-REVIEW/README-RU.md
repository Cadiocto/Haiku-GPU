# RenkuOS · N150 · RUN002 / CP37-D · TL05 · №96

Для независимой приёмки Technical Team Lead. В корне ZIP GitHub находятся проект, тесты и журналы. В этом каталоге — комплект приёмки. Исходный локальный пакет был проверен до отключения среды, загрузить его не удалось. Эта редакция собрана из зафиксированных файлов GitHub, данных Actions и результатов уже выполненных проверок. Весь локальный каталог временных проверок здесь не воспроизводится. Два оригинальных артефакта Actions доступны отдельно.

[GitHub Actions №96](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51925663563), запуск 51925663563, попытка 1, прошли 16/16 шагов. Сборка `e428e7bd85db639e1ae90601aee507802553a08b` на дереве `c8ca61e291b6e76e63fc15d0dd22bda0f7df44ea`. ISO 323813376 байт, SHA-256 `97efe2319a6b684cd7614e022d782a9fd9e81410048fb8c7c7537030f4e4fa7a`. Собран и проверен статически. Ожидается независимое ревью TL. Физический запуск, установка и повтор №93–95 не выполнялись. Аппаратный статус HOLD до решения TL и владельца.

[Live ZIP](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51925663563/artifacts/17903838073) · [Диагностика, ELF и полные протоколы CI](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51925663563/artifacts/17903813028) · [Job 160542950649](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51925663563/job/160542950649). По данным GitHub срок хранения до 26 марта 2027 г., 09:04 UTC.

| Этап | Коммит | Git tree |
|---|---|---|
| База TL | [fe16819ac79df19863afa441c32427e9bbce7ff5](https://github.com/Cadiocto/Haiku-GPU/commit/fe16819ac79df19863afa441c32427e9bbce7ff5) | d75914dd19b3f739cf9589cbc5947e6d9524e236 |
| Интеграция тестов TL | [b0ac84c2c264927405e57c3b72e6a59cd17d443c](https://github.com/Cadiocto/Haiku-GPU/commit/b0ac84c2c264927405e57c3b72e6a59cd17d443c) | 659d00dfcd4a299aba0b8f349edb1d67c893ad2b |
| Сборка | [e428e7bd85db639e1ae90601aee507802553a08b](https://github.com/Cadiocto/Haiku-GPU/commit/e428e7bd85db639e1ae90601aee507802553a08b) | c8ca61e291b6e76e63fc15d0dd22bda0f7df44ea |
| Отчёт №96 | [72e49eddbad484477c6b735e946174b0bc09dc40](https://github.com/Cadiocto/Haiku-GPU/commit/72e49eddbad484477c6b735e946174b0bc09dc40) | ce4f26786eb4c002e940774a2b93623fd4076a66 |

## Доказательства и границы результата

1. Входной TL05 SHA-256 `00a5552ba23a5f54694dbaa8ea0f98b20f535e31e41fb23db210023cd744478b`, 18/18. replay.sh, git apply --index и дерево TL совпали. Воспроизведены агрегаты №95 по одному окну. Свободных PTE 0/512. У 281 из 512 ненулевых слов P=0. Точно совпали n150_prepare и 86 полей из 91 с учётом дублей. Отличались две пары engine_mask, native_status и виртуальное время. Индекс и порядок слов №95 неизвестны. Причина №93 отдельно не установлена. См. [сведения об испытании №95](../TL05-OWNER95.md).
2. После SCREEN_CONFIRM владелец подтверждает BAR, GGMS, границы экрана, историю физических отображений и отдельное право на страницу таблицы. Не более восьми разрешённых областей по 2 МиБ. Сначала проверяются верхние окна, затем разнесённые. Пропускаются первые 16 МиБ, экран с защитой по 2 МиБ, слот 511 и неизвестные области. На поиск до 8192 чтений, по одной странице таблицы одновременно. Лимит подготовки 400000 мкс кооперативный. Прежний бюджет submit/poll 90000 мкс сохранён. Лимит не прерывает зависший вызов. Сравнение принципов резервирования — [i915 ggtt_init_hw](https://code.googlesource.com/linux/torvalds/linux/%2B/c14adcbd1a9648dc9d16dfd12c1e9bc0c14ef6aa/drivers/gpu/drm/i915/gt/intel_ggtt.c).
3. Реальный planGgtt выбирает четыре соседние и три отдельные страницы в одном окне. Изменение любого из семи исходных нулей перед activate оставляет DMA NOT_STARTED и LOAD=0. Ненулевые записи P=0 заняты. Для выбранного плана сохраняются поколение и контроль владельца до очистки. Удержание ресурса исключает успешный исход. При отсутствии прав, места или стабильности сохраняется защитный отказ.
4. На Linux с GCC 14.2, C++17 и UBSan прошли BCS0, Full Host, 13 тестов TL, 18 новых MMIO, 26 сквозных сценариев TL05, 39 общих и 8 TL04, 168 проверок PTE и 8 дедлайнов. VT-d 233/233, CP35 221/221 файлов и 7 ожидаемых отказов. Проверки ссылок 248 + 20 + 6. Отклонены 15 искажённых протоколов. Автономный повтор из восстановленной копии прошёл. Извлечение CI-96-extract.txt содержит отобранные строки журнала job без временных префиксов.
5. В сценарии second стенд с восемью разрешёнными окнами сначала получает заполненное окно №95 по агрегатам. Во втором окне доступны ровно семь мест. Зарегистрированы allowed=8 tried=2 first=127 selected=126 skip=no_context reserve=released и maps=2 words=4 loads=1 installs=7 restores=7 released=1. Пара Copy + Fill отправлена одним LOAD. Маска 3, при повреждении Copy остаётся 2, при повреждении Fill — 1. Экран picture=equal. Это драйвер с эмуляцией платформы. На устройстве не проверено.
6. В обоих ZIP пересчитаны 105 внутренних сумм. Из BFS и HPKG повторно извлечены ядро, обработчик запуска и девять нативных файлов. Ядро совпало с native/KERNEL-SHA256. Установлены связи post_vm, GGTT, устройство, упражнение, выбор и возврат. Протокол static-96.txt содержит выборку результатов. Скрипт boot-edges.py проверен с ядром из этого образа. Максимальный фиксированный кадр 2824 байта, как в №95. В display_owner и platform он вырос с 1288 до 1304 байт. Стек 16384, резерв 4096. Полная глубина с косвенными вызовами и прерываниями не измерялась.
7. Подтверждены EFI/ESP, BOOTX64, автосбор, два неизменённых акселеранта RC2 и один псевдоним графического кандидата. Из тестового Live исключён Intel GART backend, менеджер AGP сохранён. Участие backend в отказе №95 не доказано. Сохранены GOP, поворот 1200×1920 → 1920×1200, stride 4800, SMAP, VT-d и MOCS/PAT. Открыты фактическая доступность альтернатив, вмешательство вне контракта ОС, в том числе SMM, аппаратные задержки и оба результата GPU. [Записи о разработке](../TL05-AFTER95.md).

## Повторная проверка

Работать в новом каталоге с распакованным ZIP GitHub на Linux. Проверить этот каталог, раскрыть три патча во временный каталог и восстановить точные байты 530 файлов сборки в отдельной копии. Нужны bash, Git, Python 3, coreutils и инструменты компиляции проекта. Запускать из корня проекта. Для проверки прежнего probe потребуется probe-base.pack из base/ распакованного входного TL05. Задать TL05_INPUT полным путём к этому каталогу задания, содержащему SHA256SUMS.txt и base/. В передаваемом отдельно архиве для TL входной TL05.zip уже есть.

```bash
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
unset PYTHONOPTIMIZE
r="$PWD/experiments/run002/evidence/TL05-96-REVIEW"
w=$(mktemp -d)
(cd "$r" && sha256sum --quiet -c SHA256SUMS.txt)
python3 -B - "$r" "$w" <<'PY'
import hashlib, json, pathlib, sys
r,w=map(pathlib.Path,sys.argv[1:])
diffs=json.loads((r/'changes.json').read_bytes())
for name in ['tl.patch','build.patch','docs.patch']:
    (w/name).write_bytes(diffs[name].encode())
prefix=(r/'journal-prefix.txt').read_bytes()+b'\n'
rows=(r/'source-96.tsv').read_text().splitlines()
assert len(rows)==530
for row in rows:
    mode,blob,size,name=row.split('\t')
    assert not pathlib.Path(name).is_absolute() and '..' not in pathlib.Path(name).parts
    data=pathlib.Path(name).read_bytes()
    if name in ('RUN-STATE.md','RUN-LOG.md','PROJECT-STATE.md'):
        assert data.startswith(prefix)
        data=data[len(prefix):]
    dest=w/'tree'/name
    dest.parent.mkdir(exist_ok=True,parents=True)
    dest.write_bytes(data)
    dest.chmod(int(mode,8)&0o777)
PY
(cd "$w" && sha256sum -c "$r/checksums-patches.txt")
cd "$w/tree"
git init -q
kit=${TL05_INPUT:?Укажите абсолютный путь к распакованному заданию TL05}
(cd "$kit" && sha256sum --quiet -c SHA256SUMS.txt)
git index-pack --stdin < "$kit/base/probe-base.pack"
probe=43a09ab4df7f9adf9d76eacb4461dc249a09bc44
printf '%s\n' "$probe" > .git/shallow
test "$(git rev-parse "$probe^{tree}")" = 918512caa51016fd56c57797c8037d7ec4ae1e59
git -c core.autocrlf=false add -f .
test "$(git write-tree)" = "ce4f26786eb4c002e940774a2b93623fd4076a66"
git apply --index -R ../docs.patch
test "$(git write-tree)" = "c8ca61e291b6e76e63fc15d0dd22bda0f7df44ea"
git apply --index -R ../build.patch
test "$(git write-tree)" = "659d00dfcd4a299aba0b8f349edb1d67c893ad2b"
git apply --index -R ../tl.patch
test "$(git write-tree)" = "d75914dd19b3f739cf9589cbc5947e6d9524e236"
git apply --index ../tl.patch
git apply --index ../build.patch
test "$(git write-tree)" = "c8ca61e291b6e76e63fc15d0dd22bda0f7df44ea"
N150_TL05_LOG="$w/windows.log" bash experiments/run002/run-bcs0-host-tests.sh
python3 -B tests/run002-vtd-native/check-windows.py "$w/windows.log"
bash experiments/run002/run-host-tests.sh
bash tests/run002-vtd-native/check.sh --with-joined
```

Команды выше объединены для раскладки GitHub после потери связи. Каждый из трёх патчей проверен по всем исходным и целевым файлам GitHub. При первой проверке варианта GitHub обнаружилось отсутствие объекта probe в архиве исходников. Команда импорта выше устраняет эту зависимость от истории или сети. Исходные хост-тесты и проверка восстановления из локального архива уже выполнялись. Для CP35 нужны закреплённые входы из исходного задания TL или действия Stage 2 в .github/workflows/n150-offline-pipeline.yml.

Для проверки оригинальных артефактов использовать SHA256SUMS-delivery.txt в каталоге с двумя ZIP и извлечённым RenkuOS-N150-BCS0-Live.iso. Список native-96.sha256 проверять внутри native/ из ZIP диагностики. Функция verify из boot-edges.py ожидает объект pathlib.Path каталога с извлечёнными из образа kernel_x86_64, intel_extreme_n150_candidate, n150_offscreen_review и n150_display_owner. Проверка статическая, нужны GNU binutils.

**Аппаратный статус HOLD.** Ожидается отдельное решение TL и владельца по точному SHA-256. При последующем допуске предусмотрен один Live USB без установки. Упражнение автоматическое. Вручную не повторять. Сохранить RENKU-N150-EARLY.txt, RENKU-N150-RUN002.txt, при наличии RENKU-N150-ROUTE.txt и закрытый системный журнал. Отметить целостность картинки, поворот и реакцию интерфейса. Не публиковать личный syslog.
