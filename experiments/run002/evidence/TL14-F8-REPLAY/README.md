# TL14 · неизменяемый снимок F8

Дерево 13a6516df22dddd41b67fc731779b8ef2272717e воспроизводится из базы 5cd9f73a9e82338bdfeec57f44d892e739aa0559 и 30 путей, зафиксированных в 1e00dbe6d15e583518b6289ac02b01205cd0f4e9. Журналы F9 имеют собственное содержимое и не относятся к восстановленным файлам. Повторять в новой копии полного Git. Индекс для вычисления дерева изолирован. Проверки хоста не запускают целевые программы.

```bash
set -eu
d="$PWD/experiments/run002/evidence/TL14-F8-REPLAY"
out=$(mktemp -d)
git clone -q --no-checkout . "$out/test"
cd "$out/test"
git switch --detach 5cd9f73a9e82338bdfeec57f44d892e739aa0559
cut -c67- "$d/FILES.sha256" > "$out/paths"
git restore --source=1e00dbe6d15e583518b6289ac02b01205cd0f4e9 --staged --worktree --pathspec-from-file="$out/paths"
sha256sum --quiet -c "$d/FILES.sha256"
test "$(git write-tree)" = "$(cat "$d/EXPECTED-TREE.txt")"
bash experiments/run002/run-bcs0-host-tests.sh
bash experiments/run002/run-host-tests.sh
bash "$d/cp35.sh"
sha256sum --quiet -c "$d/FILES.sha256"
```

Сохранены два полных журнала Linux GCC 14.2 UBSan и CP35, командные строки, время по Екатеринбургу и код возврата. Три вложенные записи host-f8 совпали побайтово между BCS0 и Full. Для дополнительного разбора старых сессий итоговым классификатором выполнить из корня F10 или более свежего checkout команду python3 -B experiments/run002/evidence/TL14-F8-REPLAY/recheck-refusals.py. Проверка 1 468 сессий использует синтетический SHA и принимает только объяснения отказов. Двадцать положительных состояний модели нельзя сертифицировать по одному syslog.

Контрольное сравнение с предыдущим поколением приведено в [TL14-GT](../TL14-GT/). F8 предназначен для воспроизведения проблемы. Для сборки №112 используется другой исходный коммит 41655ae20762d4f0bcc094f86acceb682d19b365 с дополнительными исправлениями.
