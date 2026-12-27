# TL15 · почему №113 на HOLD

Повтор на Linux x86-64 с Python 3.12.16 и GCC 14.2.0. Сырые протоколы и вывод совпали побайтно с комплектом TL15. SHA256.host относится к файлам, которые порождает следующий фрагмент Bash. Код примеров берётся из соседнего TL14-TL113, ключ strict сохраняет все assert. Две пробные правки хранятся как данные. Каждая рассчитана на исходники №113 и непригодна для выпуска.

```bash
set -eu
d=$PWD/experiments/run002/evidence
out=$(mktemp -d)
for i in fixed13 probe1 probe2; do
  git worktree add --detach "$out/$i" 87e605b28c70a213e09511fd8c963a53cd8a0220
  (
    cd "$out/$i"
    case $i in
      probe1) base64 -d "$d/TL15-A/experiment-only.patch.b64" | git apply ;;
      probe2) base64 -d "$d/TL15-A/experiment-v2.patch.b64" | git apply ;;
    esac
    git diff --check
    for t in reset late; do
      f=$out/$i-$t
      rc=0
      python3 -B "$d/TL14-TL113/check-$t.py" strict --log "$f.log" >"$f.out" 2>&1 || rc=$?
      echo "$rc" >"$f.rc"
    done
  )
  git worktree remove --force "$out/$i"
done
(cd "$out" && sha256sum -c "$d/TL15-A/SHA256.host")
```

В отрицательных случаях состояние вносится в модель регистра. Проверены фазы at, число записей и команд, совпадение итогов с сырыми сеансами и коды возврата. В первой серии проверяются оба ACK, до первой PTE, четыре слова SQ и граница LOAD. Во второй серии после команды проверяются STOP, возврат 3 и 7 PTE, возобновление и кеш. Повторный запуск одной и той же функции теста не является аппаратным испытанием. Обе версии упускают диагностику, промежуточные выборки и последнюю проверку непосредственно перед снятием питания.
