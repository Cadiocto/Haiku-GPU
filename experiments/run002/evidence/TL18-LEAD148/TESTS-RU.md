# Повторение приёмки №148

Все команды этой проверки выполняются на Linux, без загрузки гостевой ОС или доступа к устройству. Нужны Python 3, Bash, GNU coreutils, awk, sed, g++ с C++17, GNU binutils, libzstd.so.1. Сценарии читают исходники и исполняют извлечённые из них части на стенде. Используй проверенную ревизию.

## Быстрый повтор по ZIP тимлида

Распакуй комплект и запусти `bash replay.sh` из его корня. В комплекте четыре файла исходников из №148 только для стенда, 280 строк XREQ из восьми трасс №40, копии этого каталога и манифест. Сеть не нужна. Файлы в tiny не устанавливай и не копируй поверх рабочей ветки. Для теста команд, буферов и пикселей используй полные исходники и трассы.

## Повтор по GitHub

Задай абсолютные пути в переменных. `TL` — этот каталог приёмки, `SRC` — отдельная чистая копия [Haiku-GPU b76af168](https://github.com/Cadiocto/Haiku-GPU/tree/b76af168dd48ec9fbed5582053f9ed7c1940cc90), `OS` — [RenkuOS/Source 1bc93cc8](https://github.com/RenkuOS/Source/tree/1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d). Каждый артефакт распакуй в собственную папку, путь указывает на корень содержимого. Объёмные файлы в Git не добавлены.

| Переменная | Артефакт | SHA-256 архива |
|---|---|---|
| I40 | [Iris №40](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52812280969/artifacts/18266451843) | `6518c932990b7a16e1da0eb49a8bf52e5029223dce541b5d7fc391f369c9a3a2` |
| LIVE | [ISO №148](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52821723678/artifacts/18274595994) | `17a95c5e57284012744b5938de9493e90f2fb83003fe311cfe2f96e456b4d3b0` |
| EV | [Offline №148](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52821723678/artifacts/18275165000) | `15c3ead2875ccb8754d5df9e82233ed5f6d628e883304f22379e2e3f9d24f8df` |
| NATIVE | [Компоненты №148](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52821723678/artifacts/18272806467) | `33630c1002bb7e59b5db0748c11f28d80ea152e3b96e7348c583ef789de205e2` |
| WIN | [Окна №34](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52821723743/artifacts/18269792173) | `6fc0ec2edfec5752087ed4809d59006b96bbbe4c213cf562c2408009faefe863` |
| RC2 | [Исходный эталон](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50750119798/artifacts/17415249807) | `5eebbb8b80e9e412b4afe69cc3fba49cc92d4d9110c3f96ef483dee87f2be526` |

### Iris и учёт возврата

```bash
set -euo pipefail
(cd "$I40" && sha256sum --quiet -c SHA256SUMS)
python3 -B "$TL/check-iris-transitions.py" "$SRC/experiments/run002" "$I40"
bash "$TL/check-clean-return.sh" "$SRC/experiments/run002" "$I40"
```

Получено rc=0 для обоих сценариев. В [iris-guard.log](iris-guard.log) код 0 означает **воспроизведение известного ограничения №148**. В тесте компилируются участки из RcsContext.h, NativeRcsIrisSession.h и NativeRcsIrisBacking.h, используются context и slot из XREQ. Успешные предыдущие завершения, VM и ресурсы подставлены для изоляции одного условия. Другие проверки могут отказать раньше. Для новой реализации нужен отдельный положительный тест всей цепочки. В [return.log](return.log) на синтетических входах проверяется только классификатор отказа из N150-Run.sh.

### Содержимое Live и стек

```bash
set -euo pipefail
python3 -B "$TL/verify-148.py" "$SRC" "$LIVE" "$EV" "$NATIVE" "$WIN"
(
  cd "$SRC"
  python3 -B tests/run002_native_stack.py "$EV/native"
  python3 -B tests/run002_native_stack_test.py
  SANITIZE=undefined python3 -B tests/run002-tl18/check-shutdown.py "$OS"
)
```

Получено rc=0. [ISO](iso.log), [стек](native-stack-lead.log), [тесты анализатора](stack-test.log), [модель shutdown](shutdown.log). Проверка ISO привязана к точным байтам №148. Она читает журналы CI обеих загрузок. В модель остановки переданы файлы RenkuOS/Source из указанной ревизии. Для нового образа заново получи манифесты и сверь их с соответствующим run.

### Эталоны и история

Отдельно проверены манифест RC2 и побайтовые сравнения по [rc2-lead.log](rc2-lead.log). Для повторения используй три эталонных файла intel_extreme, intel_extreme.accelerant, intel_extreme_n150.accelerant, соответствующие файлы *.baseline в EV/package-static и два accelerant в EV/native. Для внешнего REVIEW проверь SHA256SUMS, затем в отдельной копии на f88bcffc выполни `git apply --check` и `git apply` для SOURCE.patch. Сравни содержимое через `git hash-object` с деревом b76af168. Сравни журналы и отчёт с 4cb9b62c. Эти действия уже выполнены в приёмке, для разработки повторять наложение патча не требуется.
