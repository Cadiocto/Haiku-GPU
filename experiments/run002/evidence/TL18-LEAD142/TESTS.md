# Проверки TL18 · Live №142

Linux x86-64, Python 3.12.16, Bash и g++ с UBSan. Образ читался как файл. Код модулей на оборудовании не запускался. Нативные сборки и две загрузки QEMU взяты из Actions. Исходные файлы получены через GitHub по точному SHA с проверкой Git blob. Исходное дерево сопоставлено через GitHub Git Data и записи runner. Полный клон и штатный verify-live.py в этой среде не использовались.

## Воспроизведение двух находок

В ZIP из корня распакованного комплекта выполнить следующие команды на Linux. Нужны Python 3, Bash, g++ с UBSan и обычные утилиты GNU. Никаких прав администратора и устройств GPU не требуется.

```bash
sha256sum -c SHA256SUMS
python3 -B replay142.py
python3 -B stop142.py
```

Команды запускают проверки именно поведения №142. Нулевой код означает, что наблюдения воспроизведены. Это не критерий готовности исправленного драйвера. Подкаталог source в ZIP содержит только неизменённые файлы, необходимые для модели и чтения ключевых условий. Его не следует накладывать поверх актуальной ветки. В репозитории вместо ZIP можно использовать команды ниже, где R — корень проверяемой ревизии, C — папка материалов приёмки, T — каталог с zip-файлами эталонов под именами trace19.zip и trace20.zip.

```bash
python3 -B "$C/replay142.py" --root "$R" --traces "$T"
python3 -B "$C/stop142.py" --root "$R"
```

- [Эталон №19](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52574405754/artifacts/18168020889) и [№20](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52576358375/artifacts/18169200489) сверяются по SHA-256 внутри replay142.py. Трассы получены в двух отдельных сборках со стендом CPU. Сценарий использует модель suite-system.py и компилирует точный предикат слотов. События профиля задаются в модели, полного исполнения ядра здесь нет. Вызовы --verify-stream относятся к семи пользовательским потокам.
- stop142.py компилирует функции raw, admissible, enter и leave из Platform46d4.cpp. Ответы дисплея, блокировка и состояния подставные. Проверяется влияние порядка событий, без физических обращений или имитации полного shutdown.

## Повторённые проверки комплекта

Для воспроизведения команд ниже использовать SHA сборки №142, соответствующие исходники RenkuOS, отдельно распакованные компоненты, архив доказательств и распакованный ISO. Команды запускались по отдельности. Все перечисленные проверки в финальных прогонах вернули 0. Для запуска тестов в новой среде также требуются git, binutils и libzstd. Переменная OS указывает на дерево RenkuOS, N на каталог native-components рядом с native-direct, native-iris и native-mesa. E содержит BCS0-BUILD.txt и VA-STAGED.json.

```bash
set -eu
S=299f56b47f4bbfd1f05661b79519e3eb1ed6eac5
P=experiments/run002
M=$P/boot/media
D=tests/run002-tl18-desktop
C=$P/research/tl18-coordination/owner-13
export TL18_PROFILE=1 N150_NATIVE_MESA=1
python3 -B "$P/boot/check-live-closure.py" "$ISO"
python3 -B "$P/boot/check-desktop-ledger.py" "$E/native/n150_offscreen_review" "$E/native/n150_platform_46d4_contract"
python3 -B "$M/private_va.py" verify "$N" "$S" "$ISO" "$E/VA-STAGED.json"
python3 -B "$M/query_elf.py" "$N" "$S" --iso "$ISO"
python3 -B "$M/test_private_va.py" "$N" "$S" "$OS"
python3 -B "$M/test_probes.py" "$N" "$S"
python3 -B "$M/test_private_mesa.py" "$N" "$S"
python3 -B "$M/test_guest_probes.py"
python3 -B "$M/test_suite_live.py" "$OS"
python3 -B "$D/suite-system.py"
python3 -B "$D/suite-archive.py"
python3 -B "$D/check-suite-pacing.py"
python3 -B "$C/test-mixed.py"
python3 -B "$C/test-review-suite.py"
```

Сохранённые результаты включают 94 сценария контроллера, 37 записей ZIP и 27 отказов, 51 отрицательный тест времени и передачи, 291 проверку смешанного протокола, семь модельных архивов и 109 искажений. Это отдельный набор тимлида. Он не дублирует полностью девять групп host.sh агента. В checks/match.log дополнительно записаны результаты побайтной сверки образов, содержимого пакетов и двух сохранённых гостевых отчётов. Проверка не предполагает одинаковых ELF у разных этапов компиляции.
