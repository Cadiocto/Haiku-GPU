# RUN002 · CP37-D · Проверка №145

[Сборка](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52765088618) на 1f4418c958c20c06a1b70911fc4fdd68ac2040db, попытка 1. SHA дерева 691833130039956205f4675e725240bd4852ea01. Входом был HEAD тимлида 8ecfb613. Новый код после 1f4418c в этот образ не входит.

| Объект | SHA-256 |
| --- | --- |
| [Компоненты](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52765088618/artifacts/18249297196) | 7cedeb16af0cd5dc6ed4003f38337be2c9fdaace8b57d587d5ea9ad95069fe44 |
| [Доказательства](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52765088618/artifacts/18252080814) | a21328dd06611c4fc4ba60f5bbb309a8ef385d1183adadd99d756ceab231c3d7 |
| [ZIP образа](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52765088618/artifacts/18250833079) | 589feb49aee8a916a386902ac30fa05ef7f6bcf3859cb2a7ba8ccea2fc51c37b |
| ISO, 323813376 байт | 12d5951e40832360b766e3e3833d75837c7e26e58d8b22a9f542920257a250f3 |
| [Iris №35, 960ffcd](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52773483936/artifacts/18251206404) | fef96a3c8eb9430e687c743c60be5c4d9fc65ea02100a3e6c805da66602dfbbc |

## Независимое повторение

Все три ZIP №145 скачаны и их контрольные суммы проверены. Из корня репозитория после распаковки в соседние каталоги выполнены команды с кодом 0.

```bash
d=experiments/run002
sha=1f4418c958c20c06a1b70911fc4fdd68ac2040db
cmp ../img145/BCS0-BUILD.txt ../ev145/BCS0-BUILD.txt
bash "$d/evidence/TL18-16/check-components.sh" ../native145 "$sha" 52765088618
python3 -B tests/run002_native_stack.py ../ev145/native
python3 -B "$d/boot/check-live-evidence.py" ../img145/*.iso ../ev145 --source "$sha" --sha256 12d5951e40832360b766e3e3833d75837c7e26e58d8b22a9f542920257a250f3
(cd ../i35 && sha256sum --quiet -c SHA256SUMS)
python3 -B "$d/research/tl18-iris/rolling-verify.py" ../i35
```

Контрольный сбой №144 на старом ELF сохранён. Теперь пройден тот же анализ стека. Сверены фактические файлы ядра, активного системного пакета, 11 нативных файлов, 36 файлов VA и 17 файлов комплекта. Два запуска QEMU с чужим GPU подтверждают загрузку и запуск проверок пользователя. Физических результатов нет.

## Изменения после №145

Восстановлены две локальные разработки после замены среды. FrameClient запоминает геометрию проверенных проекций и очищает только участки за пределами новой проекции. Для скролла 1280×760 затраты на повторную очистку снизились с 10657756 до 8156 байт, для заливки с 14540800 до нуля. Передачи ioctl сохранились. Сравнение пикселей и инверсии осталось. Время подготовки на занятом хосте нестабильно. Оценивать FPS нужно на экране.

Iris №35 дал восемь серий по 35 запросов и четыре по 13. Сохранены три упорядоченных ожидания, оба вычислительных сигнала и принадлежность контекстов одной VM. Удаление, сброс, сигнал от клиента или смена VM прерывают цепочку. Проверка зависимостей файлового слоя сама по себе не разрешает этапы 6–35 в RCS. Сохранена проверка приватного образа. Агент по видео завершился после сборки стенда FFmpeg. Изменений исходников от него не было.

```bash
export ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined
bash tests/run002-iris/check-file.sh
bash tests/run002-iris/check-measurements.sh
bash tests/run002-desktop-load/check-dense.sh
bash tests/run002-desktop-load/dense-stress.sh
bash tests/run002-desktop-load/check-rows.sh
bash tests/run002-desktop-load/check-window.sh ../os
TL18_PROFILE=1 N150_NATIVE_MESA=1 N150_CHECK_DESKTOP=1 N150_PINNED_KERNEL="$PWD/../os" python3 -B tests/run002-tl17/live-inputs.py ../os
```

Для сравнения старого и нового клиента check-dense.sh принимает путь к дереву 960ffcd. ASan и UBSan применены к check-file, check-measurements, check-dense и check-window. LSan не запустился в песочнице, автоматическую проверку утечек не засчитываем.
