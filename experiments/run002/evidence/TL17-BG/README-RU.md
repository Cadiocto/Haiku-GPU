# TL17-BG · Невозвращаемый вызов защиты стека

[Live №121](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52333700363) · attempt 1 · BUILD a983ff879a1ba32b473c983e5f48787da7524d53 · tree 4d92d6b1ebe035f5e6ec76d5259072f1880671f3. [Диагностика](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52333700363/artifacts/18065624694), 46722 байта, SHA-256 5144bd861d20c4b983fb12a8b0b50cba13082a7385f71e396aedc09082911ca9. BCS0 и joined прошли. Следующий анализ на Linux прервался в MediaSession::dispatch по адресу 5fec, rc=1. Нативная стадия Live не запускалась, ISO отсутствует.

Воспроизведение из корня проекта с деревом RenkuOS в os, по умолчанию локальный GCC 14.2 ошибку не даёт.

```bash
printf '%s\n' '#!/bin/sh' 'exec g++ -fcf-protection=full -fstack-protector-strong -fstack-clash-protection "$@"' > /tmp/renku-host-cxx
chmod 700 /tmp/renku-host-cxx
CXX=/tmp/renku-host-cxx python3 -B tests/run002-tl17/live-inputs.py os
python3 -B tests/run002_native_stack_test.py
```

Локально использованы две части дерева из комплекта, os-parts и renku-media. При тех же флагах сбой на 70fa, см. local-elf.txt. Анализ продолжался после вызова, который завершает процесс. Теперь конец конкретного пути требует внешнюю релокацию точного символа __stack_chk_fail@GLIBC_2.4 с нулевым локальным адресом. Расход стека и адрес возврата этого вызова учитываются. Подмена подписи в дизассемблере, другой символ, локальное определение и независимый переход на выравнивание по-прежнему дают отказ. Проверены PLT и GOT. Правила 4096/12288 байт сохранены. Данные Linux не определяют расход стека ядра RenkuOS. В приложенном архиве CI нет самого Linux ELF, окончательная проверка исправления для GitHub требует нового прогона.
