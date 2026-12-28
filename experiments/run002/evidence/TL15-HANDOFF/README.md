# RUN002 / CP37-D · TL15 · передача Live №114

28 декабря 2026 г. Текущая задача исполнителя — отдать владельцу распакованный ISO №114 и комплект на независимую приёмку. Все изменения этой записи касаются журналов и протоколов. Сборку не повторяли. Это проверка воспроизводимости при передаче. Окончательная техническая приёмка и физический запуск остаются открытыми.

## Восстановление

- [Ветка](https://github.com/Cadiocto/Haiku-GPU/tree/fix/intel-extreme-n150) · [состояние TL15-F](https://github.com/Cadiocto/Haiku-GPU/commit/f903b441334af76eeced3098966a17a3d46c262a) · [коммит образа](https://github.com/Cadiocto/Haiku-GPU/commit/1c27f76876d6bebe95b9ebdfbf89f17232224695), дерево bdda828993f3d2db3789f4728d136109eed78899.
- [Запуск №114](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52169914533), попытка 1. [Оригинал ZIP](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52169914533/artifacts/18001341759), [диагностика](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52169914533/artifacts/17999699974). Хеши ZIP и способы повтора в [TL15-114](../TL15-114/README.md). При наличии доступа скачать их через GitHub Actions. Переименовать член RenkuOS-N150-BCS0-Live.iso в RenkuOS-N150-BCS0-Live-114.iso без изменения байтов.
- ISO, 323813376 байт, SHA-256 `3345e62157603c23be6b1425f3e28e7f8b7a506bfe4d6c715e8d24c48f05878e`.
- RENKU-N150-TL15-114-REVIEW-RU.zip, 15096485 байт, SHA-256 `d4377fca0b8cccb3b87560a67f185225b171c6bcf5f03a5286e3307244ba5db7`. Архив исполнителя закреплён на TL15-F. Новую запись о передаче искать в истории ветки по TL15-HANDOFF.

## Повтор передачи

Linux x86-64, Python 3.12.16, GCC 14.2.0. В каталоге распакованного review при отдельном ISO выполнены следующие команды. Все завершились с кодом 0. [Результаты](replay114.log) содержат ожидаемое отклонение диагностики №113 по ABI.

```bash
sha256sum --quiet -c SHA256SUMS.txt
python3 -B rebuild-original.py ../RenkuOS-N150-BCS0-Live-114.iso ../originals
bash verify.sh ../originals
```

Сверены 191 запись манифеста, Git bundle и дерево сборки, SHA-256 трёх архивов, размер и CRC исходного Live ZIP, журналы и модельные проверки, статическое извлечение из ISO, два RC2, ядро и нативные модули. Повторены проверки отчётов. Две полные серии Host и CP35 взяты из TL15-E, полную перекомпиляцию Host при передаче не проводили. Образ не загружали. Загрузка автоматически запускает упражнение BCS0. №113 HOLD. Последнее физическое наблюдение — №107, capture.csb при 0x7007 до LOAD.

## Дополнительная проверка MediaPlayer

[Эксперимент очереди](../TL15-COMPONENTS/README.md) проверен на базе TL15-F и в изолированной копии с queue-horizon.patch. Внешние исходники — шесть файлов MediaPlayer из [RenkuOS/Source](https://github.com/RenkuOS/Source/tree/1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d/src/apps/mediaplayer/media_node_framework). Все шесть Git blob и входных SHA-256 сверены. Под RENKU_SRC допускается корень этого дерева с указанными файлами. Тест использует извлечённые методы и имитацию часов, без нативного запуска.

```bash
set -euo pipefail
export ASAN_OPTIONS=detect_leaks=0:halt_on_error=1
base=f903b441334af76eeced3098966a17a3d46c262a
d=$(mktemp -d)
git archive "$base" | tar xf - -C "$d"
cd "$d"
p=experiments/run002/evidence/TL15-COMPONENTS
bash "$p/check.sh"
bash experiments/run002/media/test-player.sh "$RENKU_SRC"
git apply --check "$p/queue-horizon.patch"
git apply "$p/queue-horizon.patch"
bash experiments/run002/media/test-player.sh "$RENKU_SRC"
```

Первый [запуск](media.log) остановлен LeakSanitizer под ptrace. При повторе отключена только проверка утечек. ASan и UBSan активны. [Модель](media-ok.log) завершилась с 0 и совпала с исходным host.log. Из 28 561 сочетания ошибочно приняты 1620 до исправления и 0 после. Изменения выходного параметра при отказе снизились с 3103 до 0. В обеих сериях вернулись 8 из 8 буферов.

[Базовый тест](player-base.log) и [кандидат](player.log) завершились с 0. У обоих прошли 8 программных видеопрогонов H.264, HEVC, VP9 и AV1 для NV12 и P010. Ошибки сеансов аудио относятся к проверкам отказа. После исключения длительности CPU-преобразований вывод одинаков. Патч не включён в рабочий путь и №114. Следом проверить перенос в код MediaPlayer и изолированную нативную сборку компонентов, затем реальные часы Media Kit. Декодирование на GPU и плавность на ноутбуке пока не измерены.

## Дальше

Передать владельцу точный ISO и архив. При решении о конкретном SHA-256 независимый тимлид проверяет M1, последнее слово по загрузке у владельца. В ожидании результата продвигать изолированные M2–M8 по [плану](../FULL-DRIVER-DELIVERY-ROADMAP.md). Для восстановления читать четыре журнала, свежий удалённый HEAD и активные Actions. Физических изменений, новых сборок и команд на N150 в этом шаге нет.
