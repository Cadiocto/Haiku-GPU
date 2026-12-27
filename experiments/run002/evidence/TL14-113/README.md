# TL14 · №113 · Live для независимой приёмки

[Сборка](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52160273884), попытка 1, [исходники](https://github.com/Cadiocto/Haiku-GPU/commit/87e605b28c70a213e09511fd8c963a53cd8a0220). Дерево dd466d4993305d5c5f09ab280edc3ac771fa6011. RenkuOS 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d. Образ содержит автоматическое упражнение BCS0. Допуска на физический запуск нет.

| Получено | Байт | SHA-256 |
|---|---:|---|
| [Live ZIP](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52160273884/artifacts/17997440410) | 323826183 | 9c9cd30ef066532d748163fc853060a3bbcf2410b9402b9effe27c8f407e6398 |
| RenkuOS-N150-BCS0-Live.iso | 323813376 | 84c04493202a714cc9add8dfff1a363f8d0b64f630c6a8447a772b863a5e692f |
| [Диагностика](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52160273884/artifacts/17996388271) | 1366923 | 0970e37671f3d59efa821f9f22bb0d9769ec22a7f58cd10428ade08d2efb9900 |

Сверены 105 контрольных сумм ведомости. Файлы из ZIP диагностики сопоставлены с извлечением из BFS и HPKG. Проверены EFI, передача GOP, зависимости, совпадение двух accelerant RC2, регистрационные таблицы и исполняемые ветви. Ядро и 9 файлов в extracted.sha256, там же контрольный файл ядра. Изменения по отношению к исключённому №111 отражены в compare111.log. На девяти ELF №112 и №113 все отличия ограничены идентификатором сборки в двух файлах, сравнение в compare112.log не охватывает ядро. Проверки инструкций выполняются на декодированной копии в памяти анализатора.

## Воспроизведение

Выполнять из этой папки в доверенном полном клоне с Linux x86-64, GNU binutils, Python 3.12+, GCC, Bash, Git и libzstd. Подробности и вариант с сохранёнными архивами в [инструкции](../TL14-F13/offline/README.md). Для скачивания требуется доступ к GitHub Actions через gh. Запуска целевых программ нет.

```bash
set -euo pipefail
sha256sum --quiet -c SHA256SUMS.txt
repo=$(git rev-parse --show-toplevel)
off=$(realpath ../TL14-F13/offline)
tmp=$(mktemp -d)
tar xJf static.tar.xz -C "$tmp"
bash "$off/fetch.sh" "$tmp/input" 52160273884 52137622452
git clone -q --no-local "$repo" "$tmp/clean"
git -C "$tmp/clean" switch --detach 87e605b28c70a213e09511fd8c963a53cd8a0220
bash "$off/replay.sh" "$repo" "$tmp/input" "$tmp/a"
bash "$off/replay.sh" "$tmp/clean" "$tmp/input" "$tmp/b"
cmp ISO.sha256 "$tmp/a/ISO.sha256"
cmp "$tmp/a/ISO.sha256" "$tmp/b/ISO.sha256"
diff -qr "$tmp/a/extracted" "$tmp/b/extracted"
manifest=$PWD/extracted.sha256
(cd "$tmp/a/extracted" && sha256sum --quiet -c "$manifest")
for k in route stores csb14 gt14 pixels; do cmp "$tmp/a/$k.log" "$tmp/b/$k.log"; done
```

Запуски подтверждают статические свойства одного и того же образа. Две независимые пересборки ОС не заявлены. Поведение reset, CSB, GT, LOAD и обеих операций на 46D4 остаётся неизвестным. Проверка автономных компонентов №10 относится к их отдельной сборке. Она не включает их в образ.
