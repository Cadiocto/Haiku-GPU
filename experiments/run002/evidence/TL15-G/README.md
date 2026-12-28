# TL15-G · выдача Live №114 и перенос проверки времени MediaPlayer

28 декабря 2026 г. Основание 91520a3bfbbbc1c817cd31cc2e864ec1a26c94ab. Linux x86-64, GCC 14.2.0, Python 3.12.16, FFmpeg с программными кодеками. Номера коммитов журналов и сборок различаются. Для точного коммита этой записи используйте `git log -1 --format=%H -- experiments/run002/evidence/TL15-G`.

## Live и M1

[Запуск №114](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52169914533) завершён успешно с первой попытки. Архив 18001341759 получен через API GitHub, 323826183 байта, SHA-256 `e7a827c29a98696aafdcfbec813ce4b6c2298b7cda2105c07a92b7ada8fd21ce`. Распакованный ISO передан владельцу, 323813376 байт, SHA-256 `3345e62157603c23be6b1425f3e28e7f8b7a506bfe4d6c715e8d24c48f05878e`. Комплект review 15096485 байт, SHA-256 `d4377fca0b8cccb3b87560a67f185225b171c6bcf5f03a5286e3307244ba5db7`, 191/191. BUILD 1c27f76876d6bebe95b9ebdfbf89f17232224695, HEAD review f903b441334af76eeced3098966a17a3d46c262a. Снимок 128/128, Git 115/115, актуальные журналы и инструкция сверены по Git blob. История восстановлена из bundle и коммита передачи с проверкой SHA, дерева, родителя и git fsck.

Для повтора нужны распакованный снимок, review и исходный Actions ZIP. В чистом временном каталоге задать абсолютные пути KIT, REVIEW, ZIP, ISO, REPO. Все команды завершились с 0. Протокол [replay.log](replay.log) и [результаты M1](m1/README.md). Параметры запуска в этой папке относятся только к программной проверке. Физических результатов после №107 нет. Автотест №114 начинается при загрузке, допуск по точному SHA-256 остаётся открытым. №113 HOLD.

```bash
set -euo pipefail
(cd "$KIT" && sha256sum --quiet -c SHA256SUMS.txt && python3 -B tools/check_snapshot.py "$REPO")
(cd "$REVIEW" && sha256sum --quiet -c SHA256SUMS.txt)
python3 -B "$KIT/tools/deliver114.py" --input "$ZIP" --out delivery
cmp "$ISO" delivery/RenkuOS-N150-BCS0-Live-114.iso
python3 -B "$REVIEW/rebuild-original.py" "$ISO" original
cmp "$ZIP" original/live.zip
bash "$REVIEW/verify.sh" original
```

## Изолированный плеер

В прежней версии устаревшие ключи проходили нижнюю границу, а часть отказов оставляла промежуточный результат. Применён исходный queue-horizon.patch. Реальный ключ после поправки задержек должен быть строго внутри ±8388608 мкс. В тесте потребителя проверяются обе границы, исходная метка, три очистки при перемотке, четыре отказа и освобождение в автономном режиме. Восемь буферов возвращены по одному разу. Новые проверки с прежним заголовком остановились на ожидаемых assert, оба rc=134. В журнале before-consumer удалён абсолютный префикс рабочего каталога. После исправления оба rc=0. В 28561 комбинации ошибочных приёмов было 1620, изменений результата при отказе 3103, теперь 0 и 0. Добавлены 371293 сочетания запуска с 128-битным эталоном. Восемь программных комбинаций H.264, HEVC, VP9 и AV1 с NV12/P010 и PCM прошли до и после. Сбои подключения и аудио в протоколах вызваны тестом. Реальные часы, аппаратное декодирование и показ не проверены.

Повторить из корня полного клона. RENKU_SRC содержит шесть проверяемых файлов RenkuOS/Source на 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d. Под ptrace отключена только недоступная проверка утечек. Архивный эксперимент воспроизводится со своими неизменёнными входами, новые проверки используют рабочие файлы.

```bash
set -euo pipefail
export ASAN_OPTIONS=detect_leaks=0:halt_on_error=1
d=$(mktemp -d)
p=experiments/run002/evidence/TL15-COMPONENTS
m=experiments/run002/media
git archive 91520a3bfbbbc1c817cd31cc2e864ec1a26c94ab | tar -xf - -C "$d"
(cd "$d" && git apply --check "$p/queue-horizon.patch" && bash "$p/check.sh" | diff -u "$p/host.log" -)
bash "$d/$m/test-player.sh" "$RENKU_SRC"
sha256sum -c experiments/run002/evidence/TL15-G/INPUTS.sha256
g++ -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined -fno-sanitize-recover=all tests/run002_present_window.cpp -o "$d/timing"
"$d/timing"
bash "$m/test-player.sh" "$RENKU_SRC"
```

Для отрицательного контроля в отдельной копии новой версии восстановить только старый заголовок из 91520a3, пересобрать timing и запустить test-player.sh с дополнительным аргументом --methods-only. Нативная проверка и полные серии учитываются отдельно. Выпуск №114 не менялся.
