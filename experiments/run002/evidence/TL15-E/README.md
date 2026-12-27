# TL15 · результаты программной квалификации

Сборка [№114](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52169914533) из 1c27f76876d6bebe95b9ebdfbf89f17232224695. Сверка готового образа ведётся отдельно. На ноутбуке тестов не было. Цикл квалификации локально завершён на неизменённом снимке. Сырые протоколы в qualification.tar.xz. Время в run.txt указано с часовым поясом +05. Пути временной машины сохранены для трассировки. Проверки с fixture в названии использовали заглушки Linux.

Из корня полного клона для проверки сумм и повторения трёх основных серий последовательно выполнить следующие команды.

```bash
set -euo pipefail
export PYTHONDONTWRITEBYTECODE=1
d=$PWD/experiments/run002/evidence/TL15-E
t=$(mktemp -d)
(cd "$d" && sha256sum --quiet -c SHA256SUMS.txt)
tar xf "$d/qualification.tar.xz" -C "$t"
(cd "$t" && sha256sum --quiet -c "$d/RAW.sha256")
git clone -q --no-local "$PWD" "$t/source"
cd "$t/source"
git switch --detach 1c27f76876d6bebe95b9ebdfbf89f17232224695
bash experiments/run002/run-bcs0-host-tests.sh
bash experiments/run002/run-host-tests.sh
bash "$d/cp35.sh"
```

Первая попытка b-bcs0 оборвалась на cc1plus при одновременных прогонах. Лог сохранён. Полный b2-bcs0 без изменения тестов завершился с нулевым кодом. В b-host и b2-bcs0 подтверждены 812 случаев TL11, 624 случая возврата TL12 и 8+24 TL12 при захвате, 44 сеанса TL13 и отдельные 45 проверок последних разрешений, 75 TL14, 23 GT и 134 TL15. Серии могут пересекаться. Время в тестах RAM зависит от хоста. Остальные команды для воспроизведения находятся в TL15-D, TL15-COMPONENTS и TL14-GT.
